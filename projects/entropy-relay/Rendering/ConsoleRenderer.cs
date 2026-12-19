using System.Numerics;
using System.Text;
using EntropyRelay.Core;

namespace EntropyRelay.Rendering;

public sealed class ConsoleRenderer
{
    private const int MapWidth = 37;
    private const int MapHeight = 11;
    private const int RenderHeight = 25;
    private readonly StringBuilder _frame = new(4096);
    private int _lineCount;

    public void Render(GameEngine engine, InputSystem input, bool hasKeyRelease)
    {
        _frame.Clear();
        _lineCount = 0;
        AddLine("ENTROPY RELAY  /  STAGE OMEGA", ConsoleColor.Cyan);
        AddLine($"CYCLE {engine.State.Cycle:000}    SEED {engine.State.WorldSeed:X16}    PHASE {PhaseIndex(engine.State.Phase)}/5");
        AddLine($"ENERGY {Meter(engine.State.Energy / 100f, 22)} {engine.State.Energy,5:0}%    INTEGRITY {Meter(engine.State.Integrity, 16)} {engine.State.Integrity * 100f,4:0}%");
        AddLine(new string('-', 63), ConsoleColor.DarkGray);

        switch (engine.State.Phase)
        {
            case GamePhase.PulseTravel: RenderPulse(engine); break;
            case GamePhase.OrbitNavigation: RenderOrbit(engine, input); break;
            case GamePhase.GardenTend: RenderGarden(engine); break;
            case GamePhase.SignalTransmit: RenderSignal(engine, input); break;
            case GamePhase.MemoryScan: RenderMemory(engine); break;
        }

        AddLine(new string('-', 63), ConsoleColor.DarkGray);
        AddLine(engine.State.Message, ConsoleColor.Yellow);
        AddLine(hasKeyRelease
            ? (input.IsPressed ? $"SPACE HELD  {input.HoldDurationSeconds:0.00}s  | release to send impulse" : "SPACE: press / hold / release     ESC: exit")
            : "SPACE: impulse tap     ESC: exit  | this terminal sends taps, not key-up events");
        AddLine($"MEMORY LOG {engine.Meta.UnlockedFragments.Count}/5    CYCLES SAVED {engine.Meta.CompletedCycles}    BEST CLARITY {engine.Meta.BestSignalClarity * 100f:0}%");
        while (_lineCount < RenderHeight) AddLine(string.Empty);

        try
        {
            Console.SetCursorPosition(0, 0);
            Console.Write(_frame.ToString());
        }
        catch (IOException)
        {
            Console.WriteLine(_frame.ToString());
        }
    }

    private void RenderPulse(GameEngine engine)
    {
        var pulse = engine.Pulse;
        AddLine("I. PULSE / synchronize with the fog", ConsoleColor.Cyan);
        AddLine("Press SPACE when the moving crest crosses the center.");
        AddLine("The trough is a safe brake; a miss creates dissonance.");
        var wave = new StringBuilder("[");
        for (var i = 0; i < 51; i++)
        {
            var value = Math.Sin(pulse.PhaseAngle + (i - 25) * 0.21);
            wave.Append(value > 0.72 ? '^' : value < -0.72 ? '_' : '-');
        }
        wave.Append(']');
        AddLine(wave.ToString(), ConsoleColor.Green);
        AddLine($"SYNC {Meter(pulse.LastAccuracy, 24)} {pulse.LastAccuracy * 100f:0}%    PERFECT PULSES {pulse.PerfectPulses}");
        AddLine($"ENERGY TO ORBIT {Meter(pulse.Energy / 72f, 24)} {pulse.Energy:0}/72");
        AddLine("Hint: the next crest is one quarter-turn ahead of the wave trough.");
    }

    private void RenderOrbit(GameEngine engine, InputSystem input)
    {
        var orbit = engine.Orbit;
        AddLine("II. ORBIT / bend the trajectory", ConsoleColor.Cyan);
        AddLine("Hold SPACE to raise a gravity anchor; release to slingshot.");
        AddLine($"GATEWAY RANGE {orbit.DistanceToGateway:0.0}    ROUTE {Meter(orbit.RouteProgress, 20)} {orbit.RouteProgress * 100f:0}%");

        var grid = new char[MapHeight, MapWidth];
        for (var y = 0; y < MapHeight; y++)
        for (var x = 0; x < MapWidth; x++) grid[y, x] = ' ';

        foreach (var point in orbit.PredictTrajectory(32, 0.12f))
        {
            var (x, y) = MapPoint(point);
            if (Inside(x, y)) grid[y, x] = '.';
        }
        foreach (var planet in orbit.Planets)
        {
            var (x, y) = MapPoint(planet);
            if (Inside(x, y)) grid[y, x] = 'o';
        }
        var (gatewayX, gatewayY) = MapPoint(orbit.Gateway);
        if (Inside(gatewayX, gatewayY)) grid[gatewayY, gatewayX] = 'G';
        var (shipX, shipY) = MapPoint(orbit.Position);
        if (Inside(shipX, shipY)) grid[shipY, shipX] = 'S';

        for (var y = 0; y < MapHeight; y++)
        {
            var row = new char[MapWidth];
            for (var x = 0; x < MapWidth; x++) row[x] = grid[y, x];
            AddLine(new string(row), ConsoleColor.DarkCyan);
        }
        AddLine($"VELOCITY {orbit.Velocity.Length():0.00}    ANCHOR {(input.IsPressed ? "ACTIVE" : "IDLE")}    HAZARD {orbit.HazardDamage * 100f:0}%");
    }

    private void RenderGarden(GameEngine engine)
    {
        var garden = engine.Garden;
        AddLine("III. ENTROPY GARDEN / cultivate the key pattern", ConsoleColor.Cyan);
        AddLine("Each impulse toggles GROWTH <-> DECAY. Watch the cross emerge.");
        AddLine($"MODE {garden.ModeName}    TICKS {garden.Ticks}    BALANCE {garden.ModeBalance * 100f:0}%    DENSITY {garden.Density * 100f:0}%");
        foreach (var row in garden.RenderRows()) AddLine("  " + row, ConsoleColor.Green);
        AddLine($"PATTERN MATCH {Meter(garden.PatternScore, 24)} {garden.PatternScore * 100f:0}%    TARGET: CROSS");
        AddLine("# bloom   + sprout   : soil   . dead   x target cell awaiting growth");
    }

    private void RenderSignal(GameEngine engine, InputSystem input)
    {
        var signal = engine.Signal;
        AddLine("IV. SIGNAL / transmit the living pattern", ConsoleColor.Cyan);
        AddLine("Hold SPACE to boost amplitude. Release to clear accumulated noise.");
        AddLine($"CORRELATION {Meter(signal.Correlation, 24)} {signal.Correlation * 100f:0}%");
        AddLine($"AMPLITUDE   {Meter(signal.Amplitude, 24)} {signal.Amplitude * 100f:0}%");
        AddLine($"NOISE FLOOR {Meter(signal.Noise, 24)} {signal.Noise * 100f:0}%");
        AddLine($"CLEAN WINDOW {signal.GoodSeconds:0.0}/3.2 sec   BOOST {(input.IsPressed ? "ON" : "OFF")}");
        var scope = new StringBuilder();
        for (var i = 0; i < 49; i++)
        {
            var sent = Math.Sin(i * 0.31);
            var received = sent * signal.Amplitude + Math.Sin(i * 1.71) * signal.Noise * 0.6;
            scope.Append(Math.Abs(received - sent * 0.48) > 0.55 ? '!' : received > 0.35 ? '/' : received < -0.35 ? '\\' : '.');
        }
        AddLine("[" + scope + "]", signal.Correlation >= 0.70f ? ConsoleColor.Green : ConsoleColor.Red);
    }

    private void RenderMemory(GameEngine engine)
    {
        var memory = engine.Memory;
        AddLine("V. MEMORY / scan before the archive decays", ConsoleColor.Cyan);
        AddLine("Each tap reveals nearby fragments and damages nearby memory cells.");
        AddLine($"FRAGMENTS {memory.FragmentsFound}/5    SCANS {memory.Scans}/30    INTEGRITY {memory.Integrity * 100f:0}%");
        foreach (var row in memory.RenderRows()) AddLine("  " + row, ConsoleColor.Magenta);
        foreach (var fragment in memory.FoundFragments) AddLine("  + " + fragment, ConsoleColor.Yellow);
        AddLine("? unknown   * readable   ~ corrupted");
    }

    private void AddLine(string value, ConsoleColor? color = null)
    {
        if (color is { } selected)
        {
            _frame.Append("\u001b[").Append(ColorCode(selected)).Append('m');
            _frame.Append(value);
            _frame.Append("\u001b[0m");
        }
        else
        {
            _frame.Append(value);
        }
        _frame.AppendLine("\u001b[K");
        _lineCount++;
    }

    private static string Meter(float value, int width)
    {
        var filled = Math.Clamp((int)Math.Round(Math.Clamp(value, 0f, 1f) * width), 0, width);
        return "[" + new string('#', filled) + new string('.', width - filled) + "]";
    }

    private static int PhaseIndex(GamePhase phase) => (int)phase + 1;

    private static (int X, int Y) MapPoint(Vector2 point)
    {
        var x = (int)Math.Round((point.X + 13f) / 26f * (MapWidth - 1));
        var y = (int)Math.Round((point.Y + 9f) / 18f * (MapHeight - 1));
        return (x, y);
    }

    private static bool Inside(int x, int y) => x >= 0 && x < MapWidth && y >= 0 && y < MapHeight;

    private static int ColorCode(ConsoleColor color) => color switch
    {
        ConsoleColor.Red => 31,
        ConsoleColor.Green => 32,
        ConsoleColor.Yellow => 33,
        ConsoleColor.Blue => 34,
        ConsoleColor.Magenta => 35,
        ConsoleColor.Cyan => 36,
        ConsoleColor.DarkGray => 90,
        ConsoleColor.DarkCyan => 36,
        _ => 37
    };
}
