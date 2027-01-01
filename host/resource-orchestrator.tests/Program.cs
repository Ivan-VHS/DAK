using System.Text;
using Dak.ResourceOrchestrator;

var checks = new List<string>();
var root = Path.Combine(Path.GetTempPath(), $"dak-resource-orchestrator-{Guid.NewGuid():N}");
Directory.CreateDirectory(root);

void Check(bool condition, string name)
{
    if (!condition) throw new InvalidOperationException($"FAILED: {name}");
    checks.Add(name);
}

try
{
    var candidates = new[]
    {
        new ChoiceCandidate("background", WorkPriority.Background, 1, 1024, null, 1),
        new ChoiceCandidate("critical", WorkPriority.Critical, 2, 2048, null, 2),
        new ChoiceCandidate("too-large", WorkPriority.Interactive, 99, 2048, null, 3),
        new ChoiceCandidate("interactive", WorkPriority.Interactive, 1, 1024, null, 4)
    };
    var ordered = LadderChoicePreprocessor.Prepare(candidates, new ResourceBudget(4, 4096));
    Check(ordered.Select(x => x.Id).SequenceEqual(new[] { "critical", "interactive", "background" }),
        "staircase choice filters and ranks candidates");

    var task = TaskConcretizer.Concretize(new TaskRequest("snapshot-home", "Create a recoverable snapshot",
        "/home/profile", "restored bytes match source", WorkPriority.Normal, 1, 4096));
    Check(task.Steps.SequenceEqual(new[] { "prepare", "execute", "verify" }),
        "task concretizer emits explicit acceptance steps");

    var operation = new OperationIntent("snapshot-home", OperationKind.Archive, "profile",
        "idem-1", WorkPriority.Normal, null, 1);
    Check(MoveUnifier.Unify(new[] { operation, operation }).Count == 1,
        "move unifier removes identical idempotent duplicates");
    var conflictRejected = false;
    try { MoveUnifier.Unify(new[] { operation, operation with { Target = "other" } }); }
    catch (InvalidOperationException) { conflictRejected = true; }
    Check(conflictRejected, "move unifier rejects idempotency-key conflicts");

    var selectedWorker = EnhancedWorkBalancer.Choose(new[]
    {
        new WorkerLoad("worker-a", 7, 8, 900),
        new WorkerLoad("worker-b", 1, 8, 100)
    });
    Check(selectedWorker.WorkerId == "worker-b", "native weighted balancer selects lower-pressure worker");

    var memory = new MemoryWaveController(10 * 1024 * 1024);
    var warning = memory.Evaluate(new MemorySample(1000, 750, 1));
    var normal = memory.Evaluate(new MemorySample(1000, 640, 2));
    var critical = memory.Evaluate(new MemorySample(1000, 950, 3));
    Check(warning.Pressure == MemoryPressure.Warning && warning.CacheBudgetBytes < 10 * 1024 * 1024,
        "memory wave enters warning and reduces cache budget");
    Check(normal.Pressure == MemoryPressure.Normal, "memory wave exits warning with hysteresis");
    Check(critical.Pressure == MemoryPressure.Critical, "memory wave enters critical state");

    var cache = new RamRevolver(10);
    Check(cache.Store("a", new byte[6]) && cache.Store("b", new byte[4]), "RAM revolver accepts bounded entries");
    Check(cache.TryRead("a", out _), "RAM revolver promotes a read entry");
    Check(cache.Store("c", new byte[5]), "RAM revolver admits entry after rotating oldest");
    Check(cache.TryRead("a", out _) && !cache.TryRead("b", out _) && cache.TryRead("c", out _),
        "RAM revolver evicts least-recently-used data");

    using var host = new ResourceOrchestratorHost(root, 4 * 1024 * 1024,
        Enum.GetValues<HostCapability>(), new StorageProfile(StorageMedium.SolidState, QueueDepth: 4));
    var state = Encoding.UTF8.GetBytes("DAK resource-orchestrator checkpoint v1");
    var receipt = await host.ArchiveSubstateAsync("memory", "sample-state", state);
    var restored = await host.RestoreSubstateAsync(receipt);
    Check(restored.State.SequenceEqual(state), "substate archivist restores hash-verified bytes");

    using var secondStorage = new FileSystemStorageBackend(root, new StorageProfile(StorageMedium.Unknown, 1));
    var secondArchivist = new SubsystemSnapshotArchivist(secondStorage);
    var secondState = Encoding.UTF8.GetBytes("second archive generation");
    var secondReceipt = await secondArchivist.ArchiveAsync("memory", "sample-state", secondState);
    var firstStillValid = await host.RestoreSubstateAsync(receipt);
    var secondRestored = await secondArchivist.RestoreAsync(secondReceipt);
    Check(firstStillValid.State.SequenceEqual(state) && secondRestored.State.SequenceEqual(secondState),
        "archive tokens prevent snapshot collisions across archivist restarts");

    await host.RegenerateFileAsync(receipt, "recovered/state.bin");
    var regenerated = await File.ReadAllBytesAsync(Path.Combine(root, "recovered", "state.bin"));
    Check(regenerated.SequenceEqual(state), "file regenerator writes an atomic recovered file");

    var stream = new List<byte>();
    await foreach (var chunk in host.ReplayStreamAsync(receipt, 7)) stream.AddRange(chunk.ToArray());
    Check(stream.SequenceEqual(state), "stream regenerator replays bounded chunks in order");

    Check(host.StoragePlan.MaxConcurrentReads == 4, "unified storage facade applies SSD queue profile");
    Check(StoragePlanner.Create(new StorageProfile(StorageMedium.Rotational, 8)).MaxConcurrentReads == 1,
        "unified storage facade applies HDD-safe queue profile");

    var traversalRejected = false;
    try { await host.RegenerateFileAsync(receipt, "../outside.bin"); }
    catch (UnauthorizedAccessException) { traversalRejected = true; }
    Check(traversalRejected, "storage root rejects path traversal");

    var archiveOverwriteRejected = false;
    try { await host.RegenerateFileAsync(receipt, "Archive/v1/memory/overwrite.json"); }
    catch (UnauthorizedAccessException) { archiveOverwriteRejected = true; }
    Check(archiveOverwriteRejected, "file regeneration cannot overwrite the snapshot archive namespace");

    using var limitedHost = new ResourceOrchestratorHost(root, 1024, new[] { HostCapability.TaskPlanning });
    var capabilityRejected = false;
    try { await limitedHost.ArchiveSubstateAsync("memory", "denied", state); }
    catch (UnauthorizedAccessException) { capabilityRejected = true; }
    Check(capabilityRejected, "capability gate denies ungranted archive operation");
    Check(!limitedHost.GrantedCapabilities.Contains(HostCapability.FileRegeneration) &&
        !limitedHost.GrantedCapabilities.Contains(HostCapability.StreamReplay),
        "capability gate exposes only explicit grants");

    var tamperReceipt = await host.ArchiveSubstateAsync("memory", "tamper-check", state);
    await File.WriteAllTextAsync(Path.Combine(root, tamperReceipt.RelativePath), "not-json");
    var tamperRejected = false;
    try { await host.RestoreSubstateAsync(tamperReceipt); }
    catch (InvalidDataException) { tamperRejected = true; }
    Check(tamperRejected, "snapshot archive rejects malformed or tampered envelopes");

    Console.WriteLine($"DAK resource-orchestrator conformance: PASS ({checks.Count} checks)");
    foreach (var check in checks) Console.WriteLine($"  PASS {check}");
}
finally
{
    if (Directory.Exists(root)) Directory.Delete(root, recursive: true);
}
