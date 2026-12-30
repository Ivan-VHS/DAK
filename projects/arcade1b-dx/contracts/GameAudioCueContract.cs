namespace Arcade1B.Contracts;

/// <summary>
/// Shared Reaper game-audio cue envelope. This contract carries intent only;
/// the native game host validates and routes every cue to its own output backend.
/// </summary>
public readonly record struct ReaperGameAudioCueV1(
    string Schema,
    ulong Sequence,
    ulong TickIndex,
    uint AssetId,
    uint EntityIndex,
    uint EntityGeneration,
    ushort VolumePermille,
    short PanPermille,
    byte Priority,
    byte BusId,
    bool Loop);

public static class GameAudioCueContract
{
    public const string Schema = "reaper.game-audio-cue/v1";
    public const uint NoEntity = uint.MaxValue;
    public const byte MusicBus = 0;
    public const byte AmbienceBus = 1;
    public const byte CombatBus = 2;
    public const byte UiBus = 3;
    public const ulong MaxSafeTick = 9_007_199_254_740_991UL;

    public static bool IsValid(
        in ReaperGameAudioCueV1 cue,
        uint maxEntitySlots,
        uint maxAssetId)
    {
        if (cue.Schema != Schema || cue.Sequence == 0UL ||
            cue.TickIndex > MaxSafeTick || cue.AssetId == 0U ||
            cue.AssetId > maxAssetId || cue.VolumePermille > 1000 ||
            cue.PanPermille < -1000 || cue.PanPermille > 1000 ||
            cue.BusId > UiBus)
            return false;

        if (cue.EntityIndex == NoEntity)
            return cue.EntityGeneration == 0U;

        return cue.EntityIndex < maxEntitySlots && cue.EntityGeneration != 0U;
    }

    public static bool IsOrderedBatch(
        IReadOnlyList<ReaperGameAudioCueV1> cues,
        uint maximumCount,
        uint maxEntitySlots,
        uint maxAssetId)
    {
        if (cues is null || maximumCount == 0U || cues.Count > maximumCount)
            return false;

        ulong lastSequence = 0UL;
        ulong lastTick = 0UL;
        for (int index = 0; index < cues.Count; index++)
        {
            ReaperGameAudioCueV1 cue = cues[index];
            if (!IsValid(cue, maxEntitySlots, maxAssetId) ||
                cue.Sequence <= lastSequence ||
                (index > 0 && cue.TickIndex < lastTick))
                return false;

            lastSequence = cue.Sequence;
            lastTick = cue.TickIndex;
        }

        return true;
    }
}
