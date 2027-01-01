using System.Numerics;
using OrbitalBreach.Audio;
using OrbitalBreach.Core;
using OrbitalBreach.Render;
using Raylib_cs;

namespace OrbitalBreach;

internal static class Program
{
    private enum Screen : byte { Draft, Flight, Results }

    private static int Main()
    {
        const int width = 1280;
        const int height = 800;
        Raylib.SetConfigFlags(ConfigFlags.ResizableWindow | ConfigFlags.Msaa4xHint);
        Raylib.InitWindow(width, height, "ORBITAL BREACH // one-button extraction");
        Raylib.SetWindowMinSize(1024, 720);
        Raylib.SetTargetFPS(120);

        ulong seed = NewSeed();
        SlotPlan plan = SlotPlan.Default;
        var renderer = new ArenaRenderer(seed);
        using var audio = new SynthPulse();
        Simulation? simulation = null;
        Screen screen = Screen.Draft;
        bool replaySaved = false;

        while (!Raylib.WindowShouldClose())
        {
            float frameDt = Raylib.GetFrameTime();
            bool clicked = Raylib.IsMouseButtonPressed(MouseButton.Left);
            bool enter = Raylib.IsKeyPressed(KeyboardKey.Enter);

            if (screen == Screen.Draft)
            {
                if (Raylib.IsKeyPressed(KeyboardKey.R))
                {
                    seed = NewSeed();
                    renderer = new ArenaRenderer(seed);
                }

                if (clicked)
                {
                    renderer.HandleDraftClick(plan, Raylib.GetMousePosition(), out SlotPlan changed, out bool launch);
                    plan = changed;
                    if (launch)
                    {
                        simulation = new Simulation(seed, plan);
                        replaySaved = false;
                        screen = Screen.Flight;
                    }
                }

                if (enter)
                {
                    simulation = new Simulation(seed, plan);
                    replaySaved = false;
                    screen = Screen.Flight;
                }

                Raylib.BeginDrawing();
                renderer.DrawDraft(plan, seed);
                Raylib.EndDrawing();
                continue;
            }

            if (screen == Screen.Flight && simulation is not null)
            {
                bool pressed = Raylib.IsKeyPressed(KeyboardKey.Space) || clicked;
                bool held = Raylib.IsKeyDown(KeyboardKey.Space) || Raylib.IsMouseButtonDown(MouseButton.Left);
                simulation.Update(frameDt, pressed, held);
                PlayAudio(audio, simulation, simulation.ConsumeAudioCues());

                if (simulation.Phase != RunPhase.InFlight)
                {
                    screen = Screen.Results;
                    if (!replaySaved)
                    {
                        SaveReplay(simulation.Replay);
                        replaySaved = true;
                    }
                }

                Raylib.BeginDrawing();
                renderer.DrawFlight(simulation, frameDt, held);
                Raylib.EndDrawing();
                continue;
            }

            if (screen == Screen.Results && simulation is not null)
            {
                if (enter || clicked)
                {
                    seed = NewSeed();
                    renderer = new ArenaRenderer(seed);
                    screen = Screen.Draft;
                }

                Raylib.BeginDrawing();
                renderer.DrawResult(simulation);
                Raylib.EndDrawing();
            }
        }

        Raylib.CloseWindow();
        return 0;
    }

    private static void PlayAudio(SynthPulse audio, Simulation simulation, AudioCue cues)
    {
        if ((cues & AudioCue.Overload) != 0)
            audio.Trigger(72f, 0.32f, 0.23f);
        else if ((cues & AudioCue.Hit) != 0)
            audio.Trigger(92f, 0.20f, 0.22f);
        else if ((cues & AudioCue.Parry) != 0)
            audio.Trigger(940f, 0.11f, 0.18f);
        else if ((cues & AudioCue.Extract) != 0)
            audio.Trigger(1160f, 0.24f, 0.17f);
        else if ((cues & AudioCue.Pulse) != 0)
            audio.Trigger(330f, 0.075f, 0.13f);
        else if ((cues & AudioCue.Tether) != 0)
            audio.Trigger(185f + MathF.Abs(simulation.Ship.AngularVelocity) * 30f, 0.13f, 0.14f);
        else if ((cues & AudioCue.Shield) != 0)
            audio.Trigger(570f, 0.16f, 0.13f);
        else if ((cues & AudioCue.GravityDrag) != 0)
            audio.Trigger(58f, 0.42f, 0.20f);
        else if ((cues & AudioCue.Beat) != 0)
            audio.Trigger(110f + simulation.CurrentSlot * 9f, 0.055f, 0.08f);
    }

    private static void SaveReplay(ReplayBuffer replay)
    {
        try
        {
            string folder = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "OrbitalBreach",
                "replays");
            Directory.CreateDirectory(folder);
            string path = Path.Combine(folder, $"sector-{replay.Seed:X16}.obr");
            using var stream = File.Create(path);
            replay.WriteTo(stream);
        }
        catch (IOException)
        {
            // The game remains playable when the host profile is read-only.
        }
        catch (UnauthorizedAccessException)
        {
            // Replay persistence is best-effort; the in-memory replay remains available.
        }
    }

    private static ulong NewSeed()
    {
        ulong value = (ulong)DateTime.UtcNow.Ticks;
        value ^= (ulong)Environment.TickCount64 << 17;
        value ^= 0x9E3779B97F4A7C15UL;
        return value == 0 ? 1UL : value;
    }
}
