using EntropyRelay.Phases;
using EntropyRelay.Systems;

namespace EntropyRelay.Core;

public sealed class GameEngine
{
    private readonly MetaProgression _meta;
    private readonly AudioSynthesizer _audio;
    private PulseController _pulse = null!;
    private OrbitController _orbit = null!;
    private GardenController _garden = null!;
    private SignalController _signal = null!;
    private MemoryController _memory = null!;
    private float _lastHazardDamage;

    public GameEngine(ulong seed, MetaProgression meta, AudioSynthesizer audio)
    {
        _meta = meta;
        _audio = audio;
        State = new GameState();
        StartCycle(seed, "The relay has awakened. Find the pulse.");
    }

    public GameState State { get; }
    public MetaProgression Meta => _meta;
    public PulseController Pulse => _pulse;
    public OrbitController Orbit => _orbit;
    public GardenController Garden => _garden;
    public SignalController Signal => _signal;
    public MemoryController Memory => _memory;
    public bool ExitRequested { get; private set; }

    public void RequestExit() => ExitRequested = true;

    public void HandlePress(long timestamp)
    {
        if (State.Phase == GamePhase.OrbitNavigation) _orbit.Press();
    }

    public void HandleInput(Impulse impulse)
    {
        switch (State.Phase)
        {
            case GamePhase.PulseTravel:
                var accuracy = _pulse.ApplyImpulse(impulse);
                State.Energy = _pulse.Energy;
                if (accuracy < 0.22f) State.Integrity = Math.Max(0f, State.Integrity - 0.055f);
                else if (accuracy > 0.88f) State.Integrity = Math.Min(1f, State.Integrity + 0.025f);
                State.Message = accuracy >= 0.82f
                    ? "Perfect pulse. The fog remembers your rhythm."
                    : accuracy >= 0.55f
                        ? "The signal holds. Keep the cadence."
                        : "Dissonance. Wait for the crest.";
                _audio.PlayPulse(accuracy);
                break;
            case GamePhase.OrbitNavigation:
                _orbit.Release(impulse);
                State.Message = impulse.HoldDurationSeconds > 0.9
                    ? "Long sling: wide arc, low snap."
                    : impulse.HoldDurationSeconds > 0.22
                        ? "Anchor released. Slingshot engaged."
                        : "Short anchor: sharp correction.";
                _audio.PlayTransition(640);
                break;
            case GamePhase.GardenTend:
                _garden.ToggleMode();
                State.Message = $"Garden vector switched to {_garden.ModeName}.";
                _audio.PlayTransition(_garden.GrowthMode ? 520 : 250);
                break;
            case GamePhase.SignalTransmit:
                State.Message = "Signal released. Noise is bleeding away.";
                break;
            case GamePhase.MemoryScan:
                var fragment = _memory.Scan();
                _meta.TotalScans++;
                if (fragment is not null)
                {
                    _meta.Unlock(fragment);
                    State.Message = $"Fragment recovered: {fragment}";
                    _audio.PlayTransition(880);
                }
                else
                {
                    State.Message = "Scan pulse sent. The archive is fragmenting.";
                    _audio.PlayTransition(360);
                }
                break;
        }
    }

    public void Update(double deltaSeconds, bool isPressed, double holdDurationSeconds)
    {
        if (ExitRequested || deltaSeconds <= 0.0) return;
        State.PhaseTime += deltaSeconds;

        switch (State.Phase)
        {
            case GamePhase.PulseTravel:
                _pulse.Update(deltaSeconds);
                if (_pulse.Energy >= 72f)
                {
                    EnterPhase(GamePhase.OrbitNavigation, "The fog opens. Find a stable orbit around the gateway.");
                }
                else if (State.Integrity <= 0f || State.PhaseTime >= 42.0)
                {
                    RestartCycle("The pulse dissolved. A new world seed is forming.");
                }
                break;

            case GamePhase.OrbitNavigation:
                _orbit.Update(deltaSeconds, isPressed ? holdDurationSeconds : 0.0);
                var hazardDelta = Math.Max(0f, _orbit.HazardDamage - _lastHazardDamage);
                _lastHazardDamage = _orbit.HazardDamage;
                State.Integrity = Math.Max(0f, State.Integrity - hazardDelta);
                if (_orbit.ReachedGateway)
                {
                    EnterPhase(GamePhase.GardenTend, "Gateway locked. Balance the archive's growth and decay.");
                }
                else if (State.Integrity <= 0f || State.PhaseTime >= 38.0)
                {
                    RestartCycle("The trajectory collapsed. The relay starts again.");
                }
                break;

            case GamePhase.GardenTend:
                _garden.Update(deltaSeconds);
                if (_garden.Completed)
                {
                    State.GardenQuality = _garden.PatternScore;
                    EnterPhase(GamePhase.SignalTransmit, "The key pattern is alive. Tune the transmission.");
                }
                else if (State.PhaseTime >= 38.0)
                {
                    State.GardenQuality = Math.Max(0.18f, _garden.PatternScore);
                    EnterPhase(GamePhase.SignalTransmit, "The archive is unstable. Transmit what survived.");
                }
                break;

            case GamePhase.SignalTransmit:
                _signal.Update(deltaSeconds, isPressed, holdDurationSeconds, State.GardenQuality);
                if (_signal.Completed)
                {
                    CompleteSignalPhase();
                }
                else if (State.PhaseTime >= 26.0)
                {
                    State.SignalClarity = Math.Clamp(_signal.AverageClarity * 0.82f, 0.15f, 1f);
                    _meta.BestSignalClarity = Math.Max(_meta.BestSignalClarity, State.SignalClarity);
                    EnterPhase(GamePhase.MemoryScan, "The carrier fades. Scan quickly; the signal was imperfect.");
                }
                break;

            case GamePhase.MemoryScan:
                if (_memory.Completed)
                {
                    FinishCycle();
                }
                break;
        }
    }

    private void CompleteSignalPhase()
    {
        State.SignalClarity = Math.Clamp(_signal.AverageClarity, 0.15f, 1f);
        _meta.BestSignalClarity = Math.Max(_meta.BestSignalClarity, State.SignalClarity);
        EnterPhase(GamePhase.MemoryScan, "Transmission stable. Recover the memory before it decays.");
    }

    private void EnterPhase(GamePhase phase, string message)
    {
        State.Phase = phase;
        State.PhaseTime = 0.0;
        if (phase == GamePhase.MemoryScan)
        {
            _memory = new MemoryController(SeededRandom.Mix(State.WorldSeed ^ 0x4D454D4F5259UL), State.SignalClarity);
        }
        State.Message = message;
        _audio.PlayTransition(phase switch
        {
            GamePhase.OrbitNavigation => 310,
            GamePhase.GardenTend => 460,
            GamePhase.SignalTransmit => 720,
            GamePhase.MemoryScan => 540,
            _ => 220
        });
    }

    private void FinishCycle()
    {
        _meta.CompletedCycles++;
        _meta.Save();
        var found = _memory.FragmentsFound;
        var message = found == 5
            ? "Five memories recovered. The universe keeps a trace of you."
            : $"Cycle closed. {found}/5 memories recovered; the log survives.";
        RestartCycle(message);
    }

    private void RestartCycle(string message)
    {
        var nextSeed = SeededRandom.Mix(State.WorldSeed + (ulong)(State.Cycle * 0x9E3779B9L));
        StartCycle(nextSeed, message);
    }

    private void StartCycle(ulong seed, string message)
    {
        State.WorldSeed = seed;
        State.Cycle = Math.Max(1, State.Cycle + 1);
        State.Phase = GamePhase.PulseTravel;
        State.PhaseTime = 0.0;
        State.Energy = 0f;
        State.Integrity = 1f;
        State.SignalClarity = 0.5f;
        State.GardenQuality = 0.5f;
        State.Message = message;

        _pulse = new PulseController(SeededRandom.Mix(seed ^ 0x50554C5345UL));
        _orbit = new OrbitController(SeededRandom.Mix(seed ^ 0x4F52424954UL));
        _garden = new GardenController(SeededRandom.Mix(seed ^ 0x47415244454EUL));
        _signal = new SignalController();
        _memory = new MemoryController(SeededRandom.Mix(seed ^ 0x4D454D4F5259UL), State.SignalClarity);
        _lastHazardDamage = 0f;
    }
}
