using EntropyRelay.Core;
using EntropyRelay.Phases;

namespace EntropyRelay.Testing;

public static class SelfTests
{
    public static int Run()
    {
        var failures = new List<string>();
        CheckSeedDeterminism(failures);
        CheckPulseBounds(failures);
        CheckGardenSimulation(failures);
        CheckSignalWindow(failures);
        CheckMemoryBounds(failures);

        if (failures.Count == 0)
        {
            Console.WriteLine("ENTROPY RELAY self-test: PASS (5 checks)");
            return 0;
        }

        foreach (var failure in failures) Console.Error.WriteLine("FAIL: " + failure);
        Console.Error.WriteLine($"ENTROPY RELAY self-test: FAIL ({failures.Count} checks)");
        return 1;
    }

    private static void CheckSeedDeterminism(List<string> failures)
    {
        var left = new SeededRandom(0xE17AUL);
        var right = new SeededRandom(0xE17AUL);
        for (var i = 0; i < 32; i++)
        {
            if (left.NextUInt64() != right.NextUInt64())
            {
                failures.Add("world seed is not deterministic");
                return;
            }
        }
    }

    private static void CheckPulseBounds(List<string> failures)
    {
        var pulse = new PulseController(0x1234UL);
        for (var i = 0; i < 128; i++)
        {
            pulse.Update(0.07);
            pulse.ApplyImpulse(new Impulse(0.16, 1.0, i));
        }
        if (pulse.Energy is < 0f or > 100f || pulse.LastAccuracy is < 0f or > 1f)
            failures.Add("pulse energy or accuracy escaped its range");
    }

    private static void CheckGardenSimulation(List<string> failures)
    {
        var garden = new GardenController(0xB105UL);
        garden.Update(0.5);
        garden.ToggleMode();
        garden.Update(2.5);
        garden.ToggleMode();
        garden.Update(1.0);
        if (garden.RenderRows().Length != 8 || garden.Ticks < 5 || garden.PatternScore is < 0f or > 1f)
            failures.Add("garden automaton produced an invalid grid state");
    }

    private static void CheckSignalWindow(List<string> failures)
    {
        var signal = new SignalController();
        for (var i = 0; i < 600; i++)
        {
            var withinHold = i % 60 < 40;
            signal.Update(1.0 / 60.0, withinHold, withinHold ? 0.65 : 0.0, 0.8f);
        }
        if (signal.Correlation is < 0f or > 1f || signal.Clarity is < 0f or > 1f || signal.GoodSeconds <= 0.0)
            failures.Add("signal relay failed to produce a stable clean window");
    }

    private static void CheckMemoryBounds(List<string> failures)
    {
        var memory = new MemoryController(0xA11CEUL, 0.85f);
        for (var i = 0; i < 30 && !memory.Completed; i++) memory.Scan();
        if (memory.Scans is < 1 or > 30 || memory.Integrity is < 0f or > 1f || memory.FragmentsFound is < 0 or > 5)
            failures.Add("memory scan escaped its integrity or grid bounds");
    }
}
