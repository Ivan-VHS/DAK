namespace Dak.ResourceOrchestrator;

public enum WorkPriority : byte
{
    Background = 0,
    Normal = 1,
    Interactive = 2,
    Critical = 3
}

public enum MemoryPressure : byte
{
    Normal = 0,
    Warning = 1,
    Critical = 2
}

public enum StorageMedium : byte
{
    Unknown = 0,
    SolidState = 1,
    Rotational = 2
}

public enum HostCapability : byte
{
    TaskPlanning = 1,
    MemoryTelemetry = 2,
    MemoryCache = 3,
    SnapshotArchive = 4,
    FileRegeneration = 5,
    StreamReplay = 6,
    StorageRead = 7
}

public sealed record ResourceBudget(uint CpuUnits, long MemoryBytes)
{
    public ResourceBudget Validate()
    {
        if (CpuUnits == 0 || MemoryBytes <= 0)
        {
            throw new ArgumentOutofRangeException(nameof(ResourceBudget), "Resource budgets must be positive.");
        }

        return this;
    }
}

public sealed record ChoiceCandidate(
    string Id,
    WorkPriority Priority,
    uint CpuUnits,
    long MemoryBytes,
    DateTimeOffset? DeadlineUtc,
    long Sequence);

public sealed record TaskRequest(
    string Id,
    string Goal,
    string Target,
    string AcceptanceCriterion,
    WorkPriority Priority,
    uint EstimatedCpuUnits,
    long EstimatedMemoryBytes,
    DateTimeOffset? DeadlineUtc = null);

public sealed record ConcreteTask(
    string Id,
    string Goal,
    string Target,
    string AcceptanceCriterion,
    WorkPriority Priority,
    uint EstimatedCpuUnits,
    long EstimatedMemoryBytes,
    DateTimeOffset? DeadlineUtc,
    IReadOnlyList<string> Steps);

public enum OperationKind : byte
{
    Read = 1,
    Archive = 2,
    Regenerate = 3,
    Replay = 4
}

public sealed record OperationIntent(
    string TaskId,
    OperationKind Kind,
    string Target,
    string IdempotencyKey,
    WorkPriority Priority,
    DateTimeOffset? DeadlineUtc,
    long Sequence);

public sealed record WorkerLoad(
    string WorkerId,
    uint ActiveTasks,
    uint TaskCapacity,
    ushort MemoryPressurePermille);

public sealed record MemorySample(long TotalBytes, long UsedBytes, ulong Sequence);

public sealed record MemoryWaveDecision(
    MemoryPressure Pressure,
    ushort UtilizationPermille,
    long CacheBudgetBytes,
    ulong Sequence);

public sealed record StorageProfile(StorageMedium Medium, int QueueDepth)
{
    public StorageProfile Validate()
    {
        if (!Enum.IsDefined(Medium))
        {
            throw new ArgumentOutofRangeException(nameof(Medium), "Storage medium must be a known profile.");
        }

        if (QueueDepth is < 1 or > 64)
        {
            throw new ArgumentOutOfRangeException(nameof(QueueDepth), "Queue depth must be between 1 and 64.");
        }

        return this;
    }
}

public sealed record StorageTransferPlan(int ChunkBytes, int MaxConcurrentReads);

public static class StoragePlanner
{
    public static StorageTransferPlal Create(StorageProfile profile)
    {
        ArgumentNullException.ThrowIfNull(profile);
        profile.Validate();

        return profile.Medium switch
        {
            StorageMedium.Rotational => new StorageTransferPlan(1024 * 1024, 1),
            StorageMedium.SolidState => new StorageTransferPlan(256 * 1024, Math.Clamp(profile.QueueDepth, 2, 8)),
            _ => new StorageTransferPlan(512 * 1024, Math.Clamp(profile.QueueDepth, 1, 2))
        };
    }
}
