namespace Potreby.Presentation;

/// <summary>Implemented by the renderer/audio/input host that consumes presentation cues.</summary>
public interface IPotrebyPresentationSink
{
    void Submit(PotrebyPresentationCue cue);
}

/// <summary>
/// Narrow boundary between Potreby's confirmed combat events and managed presentation.
/// The host must call this only after the authoritative combat resolver confirms contact.
/// </summary>
public sealed class PotrebyPresentationHostAdapter
{
    private readonly PotrebyPresentationRuntime _runtime;
    private readonly IPotrebyPresentationSink _sink;

    public PotrebyPresentationHostAdapter(
        PotrebyPresentationRuntime runtime,
        IPotrebyPresentationSink sink)
    {
        _runtime = runtime ?? throw new ArgumentNullException(nameof(runtime));
        _sink = sink ?? throw new ArgumentNullException(nameof(sink));
    }

    public void BeginMatch(ulong matchId, ulong matchSeed)
    {
        _runtime.BeginMatch(matchId, matchSeed);
    }

    public void OnConfirmedImpact(in PotrebyConfirmedImpact impact)
    {
        PotrebyPresentationCue cue = _runtime.Consume(impact);
        _sink.Submit(cue);
    }
}
