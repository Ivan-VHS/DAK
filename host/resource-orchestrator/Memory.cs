namespace Dak.ResourceOrchestrator;

public sealed class MemoryWaveController
{
    private readonly object _gate = new();
    private readonly long _maximumCacheBytes;
    private MemoryPressure _pressure = MemoryPressure.Normal;
    private ulong _lastSequence;

    public MemoryWaveController(long maximumCacheBytes)
    {
        if (maximumCacheBytes <= 0)
            throw new ArgumentOutOfRangeException(nameof(maximumCacheBytes));
        _maximumCacheBytes = maximumCacheBytes;
    }

    public MemoryWaveDecision Evaluate(MemorySample sample)
    {
        ArgumentNullException.ThrowIfNull(sample);
        if (sample.TotalBytes <= 0 || sample.UsedBytes < 0 || sample.UsedBytes > sample.TotalBytes)
            throw new ArgumentOutOfRangeException(nameof(sample), "Memory sample must satisfy 0 <= used <= total.");

        lock (_gate)
        {
            if (sample.Sequence == 0 || sample.Sequence <= _lastSequence)
                throw new InvalidOperationException("Memory sample sequence must increase monotonically.");

            var utilization = (ushort)(((decimal)sample.UsedBytes * 1000m) / sample.TotalBytes);
            _pressure = NativeResourcePolicy.NextPressure(utilization, _pressure);
            _lastSequence = sample.Sequence;

            var cacheBudget = _pressure switch
            {
                MemoryPressure.Normal => _maximumCacheBytes - (_maximumCacheBytes / 4),
                MemoryPressure.Warning => _maximumCacheBytes / 3,
                MemoryPressure.Critical => _maximumCacheBytes / 10,
                _ => 0
            };
            return new MemoryWaveDecision(_pressure, utilization, cacheBudget, sample.Sequence);
        }
    }
}

public sealed class RamRevolver
{
    private sealed record CacheEntry(string Key, byte[] Data);

    private readonly object _gate = new();
    private readonly Dictionary<string, LinkedListNode<CacheEntry>> _entries = new(StringComparer.Ordinal);
    private readonly LinkedList<CacheEntry> _recency = new();
    private long _capacityBytes;
    private long _usedBytes;

    public RamRevolver(long capacityBytes) => SetCapacity(capacityBytes);

    public long CapacityBytes { get { lock (_gate) return _capacityBytes; } }
    public long UsedBytes { get { lock (_gate) return _usedBytes; } }

    public bool Store(string key, ReadOnlySpan<byte> data)
    {
        if (string.IsNullOrWhiteSpace(key) || key.Length > 256)
            throw new ArgumentException("Cache keys must contain 1..256 characters.", nameof(key));
        if (data.Length == 0)
            return false;

        lock (_gate)
        {
            if (data.Length > _capacityBytes)
                return false;
            RemoveUnsafe(key);
            while (_usedBytes > _capacityBytes - data.Length)
            {
                var oldest = _recency.Last;
                if (oldest is null) return false;
                RemoveUnsafe(oldest.Value.Key);
            }

            var entry = new CacheEntry(key, data.ToArray());
            var node = _recency.AddFirst(entry);
            _entries.Add(key, node);
            _usedBytes += entry.Data.Length;
            return true;
        }
    }

    public bool TryRead(string key, out ReadOnlyMemory<byte> data)
    {
        lock (_gate)
        {
            if (!_entries.TryGetValue(key, out var node))
            {
                data = ReadOnlyMemory<byte>.Empty;
                return false;
            }
            _recency.Remove(node);
            _recency.AddFirst(node);
            data = new ReadOnlyMemory<byte>(node.Value.Data.ToArray());
            return true;
        }
    }

    public void SetCapacity(long capacityBytes)
    {
        if (capacityBytes < 0)
            throw new ArgumentOutOfRangeException(nameof(capacityBytes));
        lock (_gate)
        {
            _capacityBytes = capacityBytes;
            while (_usedBytes > _capacityBytes && _recency.Last is not null)
                RemoveUnsafe(_recency.Last.Value.Key);
        }
    }

    private void RemoveUnsafe(string key)
    {
        if (!_entries.Remove(key, out var node)) return;
        _recency.Remove(node);
        _usedBytes -= node.Value.Data.Length;
    }
}
