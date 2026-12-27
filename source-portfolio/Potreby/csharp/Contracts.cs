namespace Potreby.Presentation;

public enum ImpactKind : byte
{
    LightHit,
    HeavyHit,
    SpecialHit,
    Block,
    CounterHit,
    Trade,
    Throw,
    GuardCrush,
    WallBounce,
    FloorBreak,
    Knockout,
    Environmental,
    AirToAir,
    GrappleClash,
    ArmoredHit,
    JuggleImpact
}

public enum HitZone : byte
{
    Head,
    UpperBody,
    Abdomen,
    Arm,
    Leg,
    Guard,
    Weapon,
    Ground,
    Environment
}

public enum SurfaceMaterial : byte
{
    Flesh,
    Fabric,
    Armor,
    Metal,
    Wood,
    Stone,
    Energy,
    Guard,
    Ground
}

[Flags]
public enum AnimationCueFlags : uint
{
    None = 0,
    ContactIk = 1U << 0,
    FootPlant = 1U << 1,
    SoftBodyDeform = 1U << 2,
    Recoil = 1U << 3,
    BlockStun = 1U << 4,
    Pushback = 1U << 5,
    WeightTransfer = 1U << 6,
    ActiveRagdollBlend = 1U << 7,
    PrecisionGrapple = 1U << 8,
    AirCollision = 1U << 9,
    ClothWind = 1U << 10,
    Anticipation = 1U << 11,
    EyeTracking = 1U << 12,
    Flinch = 1U << 13,
    FingerCurl = 1U << 14,
    AsymmetricFall = 1U << 15,
    CounterHitExtension = 1U << 16,
    SurfaceDrag = 1U << 17,
    MuscleFlex = 1U << 18,
    VeinPulse = 1U << 19,
    GuardReaction = 1U << 20,
    JuggleWeightDecay = 1U << 21,
    ArmorImpact = 1U << 22
}

public enum VfxKind : byte
{
    HitSparks,
    ShockwaveRing,
    ImpactFrame,
    EnvironmentDebris,
    SweatSpray,
    BloodSplatter,
    GroundScuff,
    EmissiveFlash,
    HeatHaze,
    MotionRibbon,
    DustVortex,
    BlockEnergy,
    ArmorFragments,
    ChromaticAberration,
    CriticalVignette,
    LensSplatter,
    RimLightFlash,
    HotMetalGlow,
    FrozenParticles,
    PersistentDecal,
    ArenaDamage,
    PerObjectMotionBlur,
    VolumetricDust,
    RefractionParticles,
    AmbientOcclusionPulse,
    FluidImpact
}

public enum CameraEffectKind : byte
{
    Shake,
    DirectionalPush,
    ImpactZoom,
    DutchTilt,
    RackFocus,
    KnockoutSlowMotion,
    ShutterChange,
    CinematicCutaway,
    GroundLevelAngle,
    HandheldShake,
    OrbitSweep,
    MacroImpact,
    InertiaPan,
    DepthOfFieldJitter,
    LimbTracking
}

public enum AudioLayerKind : byte
{
    BodyBass,
    BoneCrack,
    SkinTransient,
    AirWhoosh,
    PunchTransient,
    CrowdDuck,
    SubBassDrop,
    MaterialImpact,
    FighterGrunt,
    GroundFriction,
    SpatialEcho,
    SonicPop,
    Tinnitus,
    WeaponMaterial,
    FluidImpact,
    SlowMotionPitch
}

public readonly record struct PotrebyConfirmedImpact(
    ulong MatchId,
    ulong MatchSeed,
    ulong EventSequence,
    ulong SimulationTick,
    byte AttackerSlot,
    byte DefenderSlot,
    ImpactKind Kind,
    HitZone Zone,
    SurfaceMaterial Material,
    int ContactXpx,
    int ContactYpx,
    short ContactNormalXQ15,
    short ContactNormalYQ15,
    ushort RelativeSpeedQ8,
    ushort ImpulseQ8,
    byte ComboIndex,
    byte NativeHitStopFrames,
    bool DefenderHasController);

public readonly record struct VfxCue(
    VfxKind Kind,
    ushort IntensityPermille,
    ushort DurationFrames,
    int Xpx,
    int Ypx,
    ulong Seed);

public readonly record struct CameraCue(
    CameraEffectKind Kind,
    ushort IntensityPermille,
    ushort DurationFrames,
    int ParameterQ8);

public readonly record struct AudioCue(
    AudioLayerKind Layer,
    ushort GainPermille,
    ushort DurationFrames,
    short PitchCents,
    byte MaterialVariant);

public readonly record struct HapticCue(
    ushort LeftIntensityPermille,
    ushort RightIntensityPermille,
    ushort DurationMilliseconds,
    ushort TriggerResistancePermille);

public readonly record struct FighterVisualState(
    byte Bruise,
    byte Cuts,
    byte ClothDamage,
    byte ArmorDamage,
    byte Sweat,
    HitZone LastHitZone,
    ulong LastImpactTick);

public sealed record PotrebyPresentationCue(
    ulong EventSequence,
    ulong SimulationTick,
    byte AttackerSlot,
    byte DefenderSlot,
    byte ImpactFrames,
    byte NativeHitStopFrames,
    bool FreezePresentationDuringNativeHitStop,
    AnimationCueFlags Animation,
    IReadOnlyList<VfxCue> Vfx,
    IReadOnlyList<CameraCue> Camera,
    IReadOnlyList<AudioCue> Audio,
    HapticCue? Haptics,
    FighterVisualState DefenderVisualState);

public sealed record PotrebyVisualProfile
{
    public const int MaxSourceTextureEdge = 8192;
    public const int SimulationRateHz = 60;

    public int SourceTextureMaxEdge { get; init; } = MaxSourceTextureEdge;
    public bool PreservePixelGrid { get; init; } = true;
    public bool UseNearestSamplingForPixelArt { get; init; } = true;
    public bool AllowHdrWhenHostSupportsIt { get; init; } = true;
    public bool RequestRayTracing { get; init; }
    public bool RequestPathTracing { get; init; }
    public bool RequestNanite { get; init; }
    public bool EnableBloodAndSweat { get; init; } = true;
    public bool EnableCameraLensSplatter { get; init; }
    public bool EnableHaptics { get; init; } = true;

    public void Validate()
    {
        if (SourceTextureMaxEdge is < 64 or > MaxSourceTextureEdge)
            throw new ArgumentOutOfRangeException(nameof(SourceTextureMaxEdge));

        if (!PreservePixelGrid || !UseNearestSamplingForPixelArt)
            throw new InvalidOperationException(
                "Potreby pixel-art assets require a stable pixel grid and nearest sampling.");

        // These are optional renderer capabilities, not promises of the current HYR backend.
        if (RequestNanite || RequestPathTracing || RequestRayTracing)
            throw new InvalidOperationException(
                "The current Potreby 2D renderer does not advertise Nanite or ray/path tracing.");
    }
}
