using EntropyRelay.Core;
using EntropyRelay.Rendering;
using EntropyRelay.Systems;
using EntropyRelay.Testing;

return await GameHost.RunAsync(args);

internal static class GameHost
{
    public static async Task<int> RunAsync(string[] args)
    {
        if (args.Contains("--self-test", StringComparer.OrdinalIgnoreCase))
        {
            return SelfTests.Run();
        }

        var seed = ReadSeed(args) ?? SeededRandom.CreateSeed();
        var audioEnabled = !args.Contains("--silent", StringComparer.OrdinalIgnoreCase);
        var meta = MetaProgression.Load();
        using var input = new InputSystem();
        using var host = new ConsoleInputHost(input);
        using var audio = new AudioSynthesizer(audioEnabled);
        var engine = new GameEngine(seed, meta, audio);
        input.OnPress += engine.HandlePress;
        input.OnRelease += engine.HandleInput;
        host.OnExit += engine.RequestExit;
        var renderer = new ConsoleRenderer();

        try
        {
            Console.Title = "ENTROPY RELAY | Conduct the entropy";
            Console.CursorVisible = false;
        }
        catch (IOException)
        {
            // The simulation can still run when hosted without a terminal surface.
        }
        Console.CancelKeyPress += (_, eventArgs) =>
        {
            eventArgs.Cancel = true;
            engine.RequestExit();
        };

        host.Start();
        var clock = System.Diagnostics.Stopwatch.StartNew();
        var previous = clock.Elapsed;

        try
        {
            while (!engine.ExitRequested)
            {
                var now = clock.Elapsed;
                var delta = Math.Clamp((now - previous).TotalSeconds, 0.0, 0.05);
                previous = now;

                input.DrainEvents();
                engine.Update(delta, input.IsPressed, input.HoldDurationSeconds);
                renderer.Render(engine, input, host.SupportsKeyRelease);

                await Task.Delay(16).ConfigureAwait(false);
            }
        }
        finally
        {
            meta.Save();
            Console.ResetColor();
            try { Console.CursorVisible = true; } catch (IOException) { }
            Console.WriteLine();
            Console.WriteLine("Signal parked. Progress saved.");
        }

        return 0;
    }

    private static ulong? ReadSeed(string[] args)
    {
        for (var i = 0; i < args.Length - 1; i++)
        {
            if (args[i].Equals("--seed", StringComparison.OrdinalIgnoreCase)
                && ulong.TryParse(args[i + 1], out var seed))
            {
                return seed;
            }
        }

        return null;
    }
}
