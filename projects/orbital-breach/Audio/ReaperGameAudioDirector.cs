using OrbitalBreach.Core;

namespace OrbitalBreach.Audio;

internal enum GameAudioBus : byte
{
    Music = 0,
    Ambience = 1,
    Combat = 2,
    Ui = 3
}

internal readonly record struct ReaperGameAudioCueV1(
    string Schema,
    ulong Sequence,
    ulong TickIndex,
    uint AssetId,
    uint EntityIndex,
    uint EntityGeneration,
    ushort VolumePermille,
    short PanPermille,
    byte Priority,
    GameAudioBus Bus,
    bool Loop);

/// <summary>
/// Orbital Breach host adapter for the Reaper game-audio cue contract.
/// The simulation only emits semantic flags; this class resolves and plays them
/// after the fixed-step update, outside deterministic state mutation.
/// </summary>
internal sealed class ReaperGameAudioDirector
{
    private const string CueSchema = "reaper.game-audio-cue/v1";
    private const uint NoEntity = uint.MaxValue;

    private ulong _sequence;

    public void Play(SynthPulse output, Simulation simulation, AudioCue events)
    {
        if (events == AudioCue.None || output is null || simulation is null)
            return;

        if (!TryBuildHighestPriority(events, simulation, out ReaperGameAudioCueV1 cue,
                out float frequency, out float duration, out float gain))
            return;

        // The cue tuple is the same normalized event envelope consumed by the
        // native DAK backend. SynthPulse is this project's lightweight Raylib host.
        if (Validate(cue))
            output.Trigger(frequency, duration, gain);
    }

    private bool TryBuildHighestPriority(
        AudioCue events,
        Simulation simulation,
        out ReaperGameAudioCueV1 cue,
        out float frequency,
        out float duration,
        out float gain)
    {
        cue = default;
        frequency = 0f;
        duration = 0f;
        gain = 0f;

        uint assetId;
        byte priority;
        GameAudioBus bus;
        ushort volume;
        (frequency, duration, gain) = (0f, 0f, 0f);

        // Priority mirrors Reaper's game_audio_event_profile: KO > damage >
        // block > UI > attack > ambience. The current synth has one active voice,
        // so the highest-priority cue wins if several flags share a simulation tick.
        if ((events & AudioCue.Overload) != 0)
        {
            (assetId, priority, bus, volume) = (3009U, 240, GameAudioBus.Combat, 1000);
            (frequency, duration, gain) = (72f, 0.32f, 0.23f);
        }
        else if ((events & AudioCue.Hit) != 0)
        {
            (assetId, priority, bus, volume) = (3008U, 180, GameAudioBus.Combat, 1000);
            (frequency, duration, gain) = (92f, 0.20f, 0.22f);
        }
        else if ((events & AudioCue.Parry) != 0)
        {
            (assetId, priority, bus, volume) = (3007U, 130, GameAudioBus.Combat, 900);
            (frequency, duration, gain) = (940f, 0.11f, 0.18f);
        }
        else if ((events & AudioCue.Extract) != 0)
        {
            (assetId, priority, bus, volume) = (3006U, 120, GameAudioBus.Ui, 850);
            (frequency, duration, gain) = (1160f, 0.24f, 0.17f);
        }
        else if ((events & AudioCue.Shield) != 0)
        {
            (assetId, priority, bus, volume) = (3005U, 120, GameAudioBus.Ui, 850);
            (frequency, duration, gain) = (570f, 0.16f, 0.13f);
        }
        else if ((events & AudioCue.Pulse) != 0)
        {
            (assetId, priority, bus, volume) = (3004U, 70, GameAudioBus.Combat, 820);
            (frequency, duration, gain) = (330f, 0.075f, 0.13f);
        }
        else if ((events & AudioCue.Tether) != 0)
        {
            (assetId, priority, bus, volume) = (3003U, 70, GameAudioBus.Combat, 820);
            (frequency, duration, gain) = (185f + MathF.Abs(simulation.Ship.AngularVelocity) * 30f, 0.13f, 0.14f);
        }
        else if ((events & AudioCue.GravityDrag) != 0)
        {
            (assetId, priority, bus, volume) = (3002U, 20, GameAudioBus.Ambience, 850);
            (frequency, duration, gain) = (58f, 0.42f, 0.20f);
        }
        else if ((events & AudioCue.Beat) != 0)
        {
            (assetId, priority, bus, volume) = (3001U, 20, GameAudioBus.Ambience, 850);
            (frequency, duration, gain) = (110f + simulation.CurrentSlot * 9f, 0.055f, 0.08f);
        }
        else
        {
            return false;
        }

        if (_sequence == ulong.MaxValue)
            return false;

        _sequence++;
        long pan = Math.Clamp((long)(simulation.Ship.Position.X / 620f * 1000f), -1000L, 1000L);
        cue = new ReaperGameAudioCueV1(
            CueSchema, _sequence, (ulong)Math.Max(0, simulation.StepCount),
            assetId, NoEntity, 0U, volume, (short)pan, priority, bus, false);
        return true;
    }

    private static bool Validate(ReaperGameAudioCueV1 cue)
    {
        if (cue.Schema != CueSchema || cue.Sequence == 0 ||
            cue.TickIndex > 9_007_199_254_740_991UL || cue.AssetId == 0 ||
            cue.VolumePermille > 1000 || cue.PanPermille < -1000 || cue.PanPermille > 1000 ||
            (byte)cue.Bus > (byte)GameAudioBus.Ui)
            return false;

        return cue.EntityIndex == NoEntity
            ? cue.EntityGeneration == 0
            : cue.EntityGeneration != 0;
    }
}
