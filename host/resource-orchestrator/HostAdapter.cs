using System.Collections.Frozen;
using System.Runtime.CompilerServices;

namespace Dak.ResourceOrchestrator;

public sealed class CapabilitySandbox
{
    private readonly FrozenSet<HostCapability> _grants;

    public CapabilitySandbox(string storageRoot, IEnumerable<HostCapability> grants)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(storageRoot);
        ArgumentNullException.ThrowIfNull(grants);
        StorageRoot = Path.GetFullPath(storageRoot);
        _grants = grants.ToFrozenSet();
    }

    public string StorageRoot { get; }
    public bool NetworkAccessAllowed => false;
    public bool ProcessLaunchAllowed => false;

    public void Demand(HostCapability capability)
    {
        if (!_grants.Contains(capability))
            throw new UnauthorizedAccessException($"DAK resource-orchestrator capability denied: {capability}.");
    }

    public IReadOnlySet<HostCapability> GrantedCapabilities => _grants;
}

public sealed record HostDiagnostic(
    string Schema, string AdapterId, string Operation, string Code, string Severity,
    string SourceLanguage, string SourcePath, int SourceLine, string Message);

public static class DiagnosticBridge
{
    public const string AdapterId = "org.ivanvhs.dak.resource-orchestrator";

    public static HostDiagnostic FromException(Exception exception, string operation, string repositoryRoot,
        [CallerFilePath] string sourceFile = "", [CallerLineNumber] int sourceLine = 0)
    {
        ArgumentNullException.ThrowIfNull(exception);
        ArgumentException.ThrowIfNullOrWhiteSpace(operation);
        ArgumentException.ThrowIfNullOrWhiteSpace(repositoryRoot);
        var code = exception switch
        {
            UnauthorizedAccessException => "DAK-RO-E0002",
            InvalidDataException => "DAK-RO-E0003",
            ArgumentException => "DAK-RO-E0001",
            OperationCanceledException => "DAK-RO-I0001",
            _ => "DAK-RO-E0099"
        };
        var root = Path.GetFullPath(repositoryRoot);
        var fullSource = Path.GetFullPath(sourceFile);
        var relative = Path.GetRelativePath(root, fullSource).Replace(Path.DirectorySeparatorChar, '/');
        if (relative == ".." || relative.StartsWith("../", StringComparison.Ordinal))
            relative = Path.GetFileName(fullSource);

        return new HostDiagnostic("dak.host-diagnostic.v1", AdapterId, operation, code,
            exception is OperationCanceledException ? "info" : "error", "csharp", relative,
            Math.Max(0, sourceLine), exception.Message);
    }
}

public sealed class ResourceOrchestratorHost : IDisposable
{
    private readonly IStorageBackend _storage;
    private readonly CapabilitySandbox _sandbox;
    private readonly RamRevolver _cache;
    private readonly MemoryWaveController _memoryWaves;
    private readonly SubsystemSnapshotArchivist _archivist;
    private readonly FileRegenerator _fileRegenerator;
    private readonly StreamRegenerator _streamRegenerator;

    public ResourceOrchestratorHost(string storageRoot, long maximumCacheBytes,
        IEnumerable<HostCapability> grants, StorageProfile? storageProfile = null)
    {
        _sandbox = new CapabilitySandbox(storageRoot, grants);
        _storage = new FileSystemStorageBackend(_sandbox.StorageRoot,
            storageProfile ?? new StorageProfile(StorageMedium.Unknown, QueueDepth: 1));
        _cache = new RamRevolver(maximumCacheBytes);
        _memoryWaves = new MemoryWaveController(maximumCacheBytes);
        _archivist = new SubsystemSnapshotArchivist(_storage);
        _fileRegenerator = new FileRegenerator(_archivist, _storage);
        _streamRegenerator = new StreamRegenerator(_archivist);
    }

    public StorageProfile StorageProfile => _storage.Profile;
    public StorageTransferPlan StoragePlan => StoragePlanner.Create(_storage.Profile);
    public long CachedBytes => _cache.UsedBytes;
    public IReadOnlySet<HostCapability> GrantedCapabilities => _sandbox.GrantedCapabilities;

    public ConcreteTask PlanTask(TaskRequest request)
    {
        _sandbox.Demand(HostCapability.TaskPlanning);
        return TaskConcretizer.Concretize(request);
    }

    public IReadOnlyList<ChoiceCandidate> PrepareChoices(IEnumerable<ChoiceCandidate> candidates, ResourceBudget budget)
    {
        _sandbox.Demand(HostCapability.TaskPlanning);
        return LadderChoicePreprocessor.Prepare(candidates, budget);
    }

    public IReadOnlyList<OperationIntent> UnifyMoves(IEnumerable<OperationIntent> intents)
    {
        _sandbox.Demand(HostCapability.TaskPlanning);
        return MoveUnifier.Unify(intents);
    }

    public WorkerLoad ChooseWorker(IEnumerable<WorkerLoad> workers)
    {
        _sandbox.Demand(HostCapability.TaskPlanning);
        return EnhancedWorkBalancer.Choose(workers);
    }

    public MemoryWaveDecision ObserveMemory(MemorySample sample)
    {
        _sandbox.Demand(HostCapability.MemoryTelemetry);
        var decision = _memoryWaves.Evaluate(sample);
        _cache.SetCapacity(decision.CacheBudgetBytes);
        return decision;
    }

    public bool CacheSubstate(string key, ReadOnlySpan<byte> state)
    {
        _sandbox.Demand(HostCapability.MemoryCache);
        return _cache.Store(key, state);
    }

    public bool TryReadCachedSubstate(string key, out ReadOnlyMemory<byte> state)
    {
        _sandbox.Demand(HostCapability.MemoryCache);
        return _cache.TryRead(key, out state);
    }

    public async ValueTask<SnapshotReceipt> ArchiveSubstateAsync(string subsystem, string snapshotId,
        ReadOnlyMemory<byte> state, CancellationToken cancellationToken = default)
    {
        _sandbox.Demand(HostCapability.SnapshotArchive);
        return await _archivist.ArchiveAsync(subsystem, snapshotId, state, cancellationToken).ConfigureAwait(false);
    }

    public async ValueTask<SnapshotData> RestoreSubstateAsync(SnapshotReceipt receipt, CancellationToken cancellationToken = default)
    {
        _sandbox.Demand(HostCapability.StorageRead);
        return await _archivist.RestoreAsync(receipt, cancellationToken).ConfigureAwait(false);
    }

    public async ValueTask RegenerateFileAsync(SnapshotReceipt receipt, string destinationRelativePath,
        CancellationToken cancellationToken = default)
    {
        _sandbox.Demand(HostCapability.FileRegeneration);
        await _fileRegenerator.RegenerateAsync(receipt, destinationRelativePath, cancellationToken).ConfigureAwait(false);
    }

    public IAsyncEnumerable<ReadOnlyMemory<byte>> ReplayStreamAsync(SnapshotReceipt receipt, int chunkBytes,
        CancellationToken cancellationToken = default)
    {
        _sandbox.Demand(HostCapability.StreamReplay);
        return _streamRegenerator.ReplayAsync(receipt, chunkBytes, cancellationToken);
    }

    public void Dispose() => _storage.Dispose();
}
