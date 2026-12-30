using Potreby.Presentation;

static void Require(bool condition, string message)
{
    if (!condition)
        throw new InvalidOperationException(message);
}

static PotrebyConfirmedImpact SampleImpact(ulong sequence = 1, ImpactKind kind = ImpactKind.CounterHit)
{
    return new PotrebyConfirmedImpact(
        MatchId: 17,
        MatchSeed: 0xA51CEUL,
        EventSequence: sequence,
        SimulationTick: 120,
        AttackerSlot: 0,
        DefenderSlot: 1,
        Kind: kind,
        Zone: HitZone.UpperBody,
        Material: SurfaceMaterial.Flesh,
        ContactXpx: 318,
        ContactYpx: 76,
        ContactNormalXQ15: -32767,
        ContactNormalYQ15: 0,
        RelativeSpeedQ8: 740,
        ImpulseQ8: 1024,
        ComboIndex: 3,
        NativeHitStopFrames: 8,
        DefenderHasController: true);
}

var runtime = new PotrebyPresentationRuntime();
runtime.BeginMatch(17, 0xA51CEUL);
PotrebyPresentationCue cue = runtime.Consume(SampleImpact());

Require(cue.ImpactFrames == 3, "Counter-hit must use three impact frames.");
Require(cue.NativeHitStopFrames == 8 && cue.FreezePresentationDuringNativeHitStop,
    "Presentation must mirror native hit-stop without replacing it.");
Require(cue.Vfx.Any(item => item.Kind == VfxKind.HitSparks), "Hit sparks were not emitted.");
Require(cue.Camera.Any(item => item.Kind == CameraEffectKind.Shake), "Camera shake cue was not emitted.");
Require(cue.Audio.Any(item => item.Layer == AudioLayerKind.SubBassDrop), "Heavy-impact sub-bass cue was not emitted.");
Require(cue.Haptics is { LeftIntensityPermille: > 0 }, "Directional left-side haptic cue was not emitted.");
Require(cue.DefenderVisualState.Bruise > 0 && cue.DefenderVisualState.Sweat > 0,
    "Persistent fighter visual state was not updated.");

bool rejectedDuplicate = false;
try
{
    runtime.Consume(SampleImpact());
}
catch (InvalidOperationException)
{
    rejectedDuplicate = true;
}
Require(rejectedDuplicate, "Duplicate event sequence must be rejected.");

bool rejectedWrongMatch = false;
try
{
    runtime.Consume(SampleImpact(sequence: 2) with { MatchId = 99 });
}
catch (InvalidOperationException)
{
    rejectedWrongMatch = true;
}
Require(rejectedWrongMatch, "Events from another match must be rejected.");

bool rejectedBadStop = false;
try
{
    runtime.Consume(SampleImpact(sequence: 2) with { NativeHitStopFrames = 31 });
}
catch (ArgumentOutOfRangeException)
{
    rejectedBadStop = true;
}
Require(rejectedBadStop, "Native hit-stop must respect the C17 ABI limit.");

var blockRuntime = new PotrebyPresentationRuntime(new PotrebyVisualProfile { EnableHaptics = false });
blockRuntime.BeginMatch(17, 0xA51CEUL);
PotrebyPresentationCue blockCue = blockRuntime.Consume(SampleImpact(kind: ImpactKind.Block));
Require(blockCue.Haptics is null, "Disabled haptics must stay silent.");
Require(blockCue.Vfx.Any(item => item.Kind == VfxKind.BlockEnergy), "Block energy cue was not emitted.");
Require(!blockCue.Vfx.Any(item => item.Kind == VfxKind.BloodSplatter), "Block must not emit blood splatter.");

var profile = new PotrebyVisualProfile();
profile.Validate();
Require(profile.SourceTextureMaxEdge == 8192, "The source-asset profile must keep the 8K ceiling.");
Require(profile.PreservePixelGrid && profile.UseNearestSamplingForPixelArt,
    "The project pixel-art sampling contract must remain intact.");

Console.WriteLine("POTREBY_CSHARP_PRESENTATION_V1:PASS");
