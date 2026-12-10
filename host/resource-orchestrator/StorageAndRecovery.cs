using System.Security.Cryptography;
using System.Text.Json;

namespace Dak.ResourceOrchestrator;

public interface IStorageBackend : IDisposable
{
    StorageProfile Profile { get; }
    ValueTask<ReadOnlyMemory<byte>?> ReadAsync(string relativePath, CancellationToken cancellationToken = default);
    ValueTask WriteAtomicAsync(string relativePath, ReadOnlyMemory<byte> content, CancellationToken cancellationToken = default);
}

public sealed class FileSystemStorageBackend : IStorageBackend
{
    public const int MaximumFileBytes = 64 * 1024 * 1024;
    private readonly string _root;
    private readonly StringComparison _pathComparison;
    private readonly StorageTransferPlan _transferPlan;
    private readonly SemaphoreSlim _readSlots;

    public FileSystemStorageBackend(string rootPath, StorageProfile profile)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(rootPath);
        Profile = profile?.Validate() ?? throw new ArgumentNullException(nameof(profile));
        _transferPlan = StoragePlanner.Create(Profile);
        _readSlots = new SemaphoreSlim(_transferPlan.MaxConcurrentReads, _transferPlan.MaxConcurrentReads);
        _root = Path.GetFullPath(rootPath);
        Directory.CreateDirectory(_root);
        _pathComparison = OperatingSystem.IsWindows() ? StringComparison.OrdinalIgnoreCase : StringComparison.Ordinal;
        if ((File.GetAttributes(_root) & FileAttributes.ReparsePoint) != 0)
            throw new UnauthorizedAccessException("The configured storage root cannot be a symbolic link or reparse point.");
    }

    public StorageProfile Profile { get; }
    public void Dispose() => _readSlots.Dispose();

    public async ValueTask<ReadOnlyMemory<byte>?> ReadAsync(string relativePath, CancellationToken cancellationToken = default)
    {
        await _readSlots.WaitAsync(cancellationToken).ConfigureAwait(false);
        try
        {
            var path = ResolvePath(relativePath, createParents: false);
            if (!File.Exists(path)) return null;
            RejectReparsePoint(path);
            await using var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read,
                bufferSize: Math.Min(_transferPlan.ChunkBytes, 81920),
                FileOptions.Asynchronous | FileOptions.SequentialScan);
            if (stream.Length > MaximumFileBytes)
                throw new InvalidDataException("Stored object exceeds the configured file-size limit.");
            var bytes = new byte[checked((int)stream.Length)];
            var offset = 0;
            while (offset < bytes.Length)
            {
                var count = Math.Min(_transferPlan.ChunkBytes, bytes.Length - offset);
                var read = await stream.ReadAsync(bytes.AsMemory(offset, count), cancellationToken).ConfigureAwait(false);
                if (read == 0) throw new EndOfStreamException("Stored object ended before its declared length.");
                offset += read;
            }
            return new ReadOnlyMemory<byte>(bytes);
        }
        finally { _readSlots.Release(); }
    }

    public async ValueTask WriteAtomicAsync(string relativePath, ReadOnlyMemory<byte> content, CancellationToken cancellationToken = default)
    {
        if (content.Length > MaximumFileBytes)
            throw new ArgumentOutOfRangeException(nameof(content), "Stored object exceeds the configured file-size limit.");
        var path = ResolvePath(relativePath, createParents: true);
        if (File.Exists(path)) RejectReparsePoint(path);
        var directory = Path.GetDirectoryName(path) ?? _root;
        var temporaryPath = Path.Combine(directory, $".dak-{Guid.NewGuid():N}.tmp");
        try
        {
            await using (var stream = new FileStream(temporaryPath, FileMode.CreateNew, FileAccess.Write, FileShare.None,
                bufferSize: 81920, FileOptions.Asynchronous | FileOptions.WriteThrough))
            {
                var offset = 0;
                while (offset < content.Length)
                {
                    var count = Math.Min(_transferPlan.ChunkBytes, content.Length - offset);
                    await stream.WriteAsync(content.Slice(offset, count), cancellationToken).ConfigureAwait(false);
                    offset += count;
                }
                await stream.FlushAsync(cancellationToken).ConfigureAwait(false);
                stream.Flush(flushToDisk: true);
            }
            File.Move(temporaryPath, path, overwrite: true);
        }
        finally { if (File.Exists(temporaryPath)) File.Delete(temporaryPath); }
    }

    private string ResolvePath(string relativePath, bool createParents)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(relativePath);
        if (Path.IsPathRooted(relativePath))
            throw new UnauthorizedAccessException("Absolute storage paths are not accepted.");
        var normalized = relativePath.Replace('\\', '/');
        var segments = normalized.Split('/', StringSplitOptions.None);
        if (segments.Length == 0 || segments.Any(segment => segment.Length == 0 ||
            segment is "." or ".." || segment.Contains(':') || segment.EndsWith(' ') || segment.EndsWith('.')))
            throw new UnauthorizedAccessException("Storage path contains an invalid or traversing component.");
        foreach (var segment in segments)
            if (segment.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0 || segment.Any(char.IsControl))
                throw new UnauthorizedAccessException("Storage path contains an invalid filename character.");

        var path = Path.GetFullPath(Path.Combine(_root, Path.Combine(segments)));
        var rootPrefix = _root.EndsWith(Path.DirectorySeparatorChar) ? _root : _root + Path.DirectorySeparatorChar;
        if (!path.StartsWith(rootPrefix, _pathComparison))
            throw new UnauthorizedAccessException("Storage path escapes the configured root.");

        var current = _root;
        for (var index = 0; index < segments.Length - 1; index++)
        {
            current = Path.Combine(current, segments[index]);
            if (Directory.Exists(current)) RejectReparsePoint(current);
            else if (createParents) Directory.CreateDirectory(current);
        }
        return path;
    }

    private static void RejectReparsePoint(string path)
    {
        if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0)
            throw new UnauthorizedAccessException("Storage operations through symbolic links or reparse points are denied.");
    }
}

public sealed record SnapshotReceipt(string RelativePath, string Subsystem, string SnapshotId,
    long Sequence, string ArchiveToken, string Sha256);
public sealed record SnapshotData(string Subsystem, string SnapshotId, long Sequence, byte[] State);
internal sealed record SnapshotEnvelope(int Version, string Subsystem, string SnapshotId, long Sequence,
    string ArchiveToken, DateTimeOffset CreatedUtc, string Sha256, string StateBase64);

public sealed class SubsystemSnapshotArchivist
{
    public const int MaximumStateBytes = 8 * 1024 * 1024;
    private static readonly JsonSerializerOptions JsonOptions = new(JsonSerializerDefaults.Web);
    private readonly IStorageBackend _storage;
    private long _sequence;

    public SubsystemSnapshotArchivist(IStorageBackend storage) =>
        _storage = storage ?? throw new ArgumentNullException(nameof(storage));

    public async ValueTask<SnapshotReceipt> ArchiveAsync(string subsystem, string snapshotId,
        ReadOnlyMemory<byte> state, CancellationToken cancellationToken = default)
    {
        ValidateLabel(subsystem, nameof(subsystem));
        ValidateLabel(snapshotId, nameof(snapshotId));
        if (state.Length > MaximumStateBytes)
            throw new ArgumentOutOfRangeException(nameof(state), "A substate snapshot cannot exceed 8 MiB.");

        var sequence = Interlocked.Increment(ref _sequence);
        var bytes = state.ToArray();
        var digest = Convert.ToHexString(SHA256.HashData(bytes));
        var token = Guid.NewGuid().ToString("N");
        var envelope = new SnapshotEnvelope(1, subsystem, snapshotId, sequence, token,
            DateTimeOffset.UtcNow, digest, Convert.ToBase64String(bytes));
        var serialized = JsonSerializer.SerializeToUtf8Bytes(envelope, JsonOptions);
        var idHash = Convert.ToHexString(SHA256.HashData(System.Text.Encoding.UTF8.GetBytes(snapshotId))).ToLowerInvariant();
        var relativePath = $"archive/v1/{subsystem}/{idHash}-{token}-{sequence:D12}.json";
        await _storage.WriteAtomicAsync(relativePath, serialized, cancellationToken).ConfigureAwait(false);
        return new SnapshotReceipt(relativePath, subsystem, snapshotId, sequence, token, digest);
    }

    public async ValueTask<SnapshotData> RestoreAsync(SnapshotReceipt receipt, CancellationToken cancellationToken = default)
    {
        ArgumentNullException.ThrowIfNull(receipt);
        ValidateLabel(receipt.Subsystem, nameof(receipt.Subsystem));
        ValidateLabel(receipt.SnapshotId, nameof(receipt.SnapshotId));
        if (receipt.Sequence <= 0 || string.IsNullOrEmpty(receipt.ArchiveToken) ||
            receipt.ArchiveToken.Length != 32 || !receipt.ArchiveToken.All(Uri.IsHexDigit))
            throw new UnauthorizedAccessException("Snapshot receipt has an invalid sequence or archive token.");

        var idHash = Convert.ToHexString(SHA256.HashData(System.Text.Encoding.UTF8.GetBytes(receipt.SnapshotId))).ToLowerInvariant();
        var expectedPath = $"archive/v1/{receipt.Subsystem}/{idHash}-{receipt.ArchiveToken}-{receipt.Sequence:D12}.json";
        if (!string.Equals(receipt.RelativePath, expectedPath, StringComparison.Ordinal))
            throw new UnauthorizedAccessException("Snapshot receipt does not resolve to its declared archive identity.");

        var stored = await _storage.ReadAsync(receipt.RelativePath, cancellationToken).ConfigureAwait(false)
            ?? throw new FileNotFoundException("Snapshot archive entry was not found.");
        SnapshotEnvelope envelope;
        try
        {
            envelope = JsonSerializer.Deserialize<SnapshotEnvelope>(stored.Value.Span, JsonOptions)
                ?? throw new InvalidDataException("Snapshot envelope is empty or malformed.");
        }
        catch (JsonException exception) { throw new InvalidDataException("Snapshot envelope is not valid JSON.", exception); }

        if (envelope.Version != 1 || envelope.Sequence != receipt.Sequence || envelope.ArchiveToken != receipt.ArchiveToken ||
            envelope.Subsystem != receipt.Subsystem || envelope.SnapshotId != receipt.SnapshotId)
            throw new InvalidDataException("Snapshot envelope does not match its receipt.");

        byte[] state;
        try { state = Convert.FromBase64String(envelope.StateBase64); }
        catch (Exception exception) when (exception is FormatException or ArgumentNullException)
        { throw new InvalidDataException("Snapshot payload is not valid base64.", exception); }
        if (state.Length > MaximumStateBytes)
            throw new InvalidDataException("Snapshot payload exceeds the configured state limit.");

        var digest = Convert.ToHexString(SHA256.HashData(state));
        byte[] archivedDigest;
        try { archivedDigest = Convert.FromHexString(envelope.Sha256); }
        catch (FormatException exception)
        { throw new InvalidDataException("Snapshot digest is not a valid hexadecimal SHA-256 value.", exception); }
        if (archivedDigest.Length != 32 ||
            !CryptographicOperations.FixedTimeEquals(Convert.FromHexString(digest), archivedDigest) ||
            !string.Equals(digest, receipt.Sha256, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("Snapshot SHA-256 integrity check failed.");

        return new SnapshotData(envelope.Subsystem, envelope.SnapshotId, envelope.Sequence, state);
    }

    private static void ValidateLabel(string value, string fieldName)
    {
        if (string.IsNullOrWhiteSpace(value) || value.Length > 64 ||
            value.Any(character => !(char.IsAsciiLetterOrDigit(character) || character is '-' or '_' or '.')))
            throw new ArgumentException("Archive labels may use only ASCII letters, digits, dot, underscore and hyphen.", fieldName);
    }
}

public sealed class FileRegenerator
{
    private readonly SubsystemSnapshotArchivist _archivist;
    private readonly IStorageBackend _storage;

    public FileRegenerator(SubsystemSnapshotArchivist archivist, IStorageBackend storage)
    {
        _archivist = archivist ?? throw new ArgumentNullException(nameof(archivist));
        _storage = storage ?? throw new ArgumentNullException(nameof(storage));
    }

    public async ValueTask RegenerateAsync(SnapshotReceipt receipt, string destinationRelativePath,
        CancellationToken cancellationToken = default)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(destinationRelativePath);
        var firstSegment = destinationRelativePath.Replace('\\', '/').Split('/', 2)[0];
        if (string.Equals(firstSegment, "archive", StringComparison.OrdinalIgnoreCase))
            throw new UnauthorizedAccessException("Regeneration cannot overwrite the snapshot archive namespace.");
        var snapshot = await _archivist.RestoreAsync(receipt, cancellationToken).ConfigureAwait(false);
        await _storage.WriteAtomicAsync(destinationRelativePath, snapshot.State, cancellationToken).ConfigureAwait(false);
    }
}

public sealed class StreamRegenerator
{
    private readonly SubsystemSnapshotArchivist _archivist;
    public StreamRegenerator(SubsystemSnapshotArchivist archivist) =>
        _archivist = archivist ?? throw new ArgumentNullException(nameof(archivist));

    public async IAsyncEnumerable<ReadOnlyMemory<byte>> ReplayAsync(SnapshotReceipt receipt, int chunkBytes,
        [System.Runtime.CompilerServices.EnumeratorCancellation] CancellationToken cancellationToken = default)
    {
        if (chunkBytes is < 1 or > 1024 * 1024)
            throw new ArgumentOutOfRangeException(nameof(chunkBytes), "Stream replay chunks must be between 1 byte and 1 MiB.");
        var snapshot = await _archivist.RestoreAsync(receipt, cancellationToken).ConfigureAwait(false);
        for (var offset = 0; offset < snapshot.State.Length; offset += chunkBytes)
        {
            cancellationToken.ThrowIfCancellationRequested();
            var count = Math.Min(chunkBytes, snapshot.State.Length - offset);
            yield return new ReadOnlyMemory<byte>(snapshot.State, offset, count);
            await Task.Yield();
        }
    }
}
