using OrbitalBreach.Core;

static void Check(bool condition, string message)
{
    if (!condition)
        throw new InvalidOperationException(message);
}

SlotPlan plan = SlotPlan.Default;
Check(plan.At(0) == SlotKind.K, "Default plan cell 0 must be K.");
Check(plan.At(7) == SlotKind.G, "Default plan cell 7 must be G.");
Check(plan.With(1, SlotKind.G).At(1) == SlotKind.G, "Plan editing failed.");
Check(plan.With(1, SlotKind.G).At(0) == plan.At(0), "Editing one cell changed another.");

const ulong seed = 0xBADC0FFEE0DDF00DUL;
var first = new Simulation(seed, plan);
var second = new Simulation(seed, plan);

for (int tick = 0; tick < 1800; tick++)
{
    bool pressed = tick % 53 == 0;
    bool held = tick % 53 is >= 0 and < 12;
    first.Update(1f / 60f, pressed, held);
    second.Update(1f / 60f, pressed, held);
}

Check(first.DeterministicHash() == second.DeterministicHash(),
    "Same seed + plan + input stream must produce identical state.");
Check(first.Replay.Count > 0, "Input recording must be populated.");
Check(first.Replay.Seed == seed && first.Replay.Plan == plan,
    "Replay metadata does not match the original sector.");

using var replayStream = new MemoryStream();
first.Replay.WriteTo(replayStream);
replayStream.Position = 0;
ReplayBuffer decoded = ReplayBuffer.ReadFrom(replayStream);
Check(decoded.Count == first.Replay.Count, "Replay frame count changed during serialization.");
Check(decoded.Seed == seed && decoded.Plan == plan, "Replay header changed during serialization.");

var replayed = new Simulation(decoded.Seed, decoded.Plan);
for (int i = 0; i < decoded.Count; i++)
{
    Check(decoded.TryGetFrame(i, out ReplayFrame frame), "Replay frame lookup failed.");
    replayed.Update(1f / 60f, frame.Pressed, frame.Held);
}
Check(replayed.DeterministicHash() == first.DeterministicHash(),
    "Serialized replay did not reproduce the final deterministic state.");

SlotPlan noTetherPlan = new(
[
    SlotKind.A, SlotKind.A, SlotKind.A, SlotKind.A,
    SlotKind.A, SlotKind.A, SlotKind.A, SlotKind.A
]);
var stallRun = new Simulation(0x123456789ABCDEF0UL, noTetherPlan);
for (int tick = 0; tick < SlotTables.SectorDurationTicks + 60; tick++)
    stallRun.Update(1f / 60f, buttonPressed: false, buttonHeld: false);

Check(stallRun.StallEntries > 0, "A stalled orbit must activate Gravity Drag.");
Check(stallRun.Ship.Radius < 218f, "Gravity Drag must pull the ship inward.");
Check(stallRun.Ship.Hull < 100f, "Gravity Drag must damage the hull.");

var allocationRun = new Simulation(0xA110CA7EUL, plan);
for (int tick = 0; tick < 120; tick++)
    allocationRun.Update(1f / 60f, buttonPressed: false, buttonHeld: false);

long allocatedBefore = GC.GetAllocatedBytesForCurrentThread();
for (int tick = 0; tick < 240; tick++)
    allocationRun.Update(1f / 60f, buttonPressed: false, buttonHeld: false);
long hotLoopBytes = GC.GetAllocatedBytesForCurrentThread() - allocatedBefore;
Check(hotLoopBytes == 0, $"Core fixed-tick loop allocated {hotLoopBytes} bytes after warm-up.");

var rngA = new SeedRng(seed);
var rngB = new SeedRng(seed);
for (int i = 0; i < 128; i++)
    Check(rngA.NextUInt64() == rngB.NextUInt64(), "SeedRng must be reproducible.");

Console.WriteLine("ORBITAL_BREACH_CORE_TESTS:PASS");
Console.WriteLine($"seed={seed:X16} replayFrames={decoded.Count} hash={first.DeterministicHash():X16}");
