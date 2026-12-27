namespace Potreby.Presentation;

/// <summary>
/// Converts already-confirmed combat events into deterministic presentation cues.
/// It never confirms collisions, applies damage, changes frame data or advances combat.
/// </summary>
public sealed class PotrebyPresentationRuntime
{
    public const byte MaximumNativeHitStopFrames = 30;

    private readonly PotrebyVisualProfile _profile;
    private readonly FighterVisualState[] _fighterVisuals = new FighterVisualState[2];
    private ulong _matchId;
    private ulong _matchSeed;
    private ulong _lastEventSequence;
    private ulong _lastSimulationTick;
    private bool _matchStarted;

    public PotrebyPresentationRuntime(PotrebyVisualProfile? profile = null)
    {
        _profile = profile ?? new PotrebyVisualProfile();
        _profile.Validate();
    }

    public void BeginMatch(ulong matchId, ulong matchSeed)
    {
        if (matchId == 0)
            throw new ArgumentOutOfRangeException(nameof(matchId));

        _matchId = matchId;
        _matchSeed = matchSeed;
        _lastEventSequence = 0;
        _lastSimulationTick = 0;
        Array.Clear(_fighterVisuals);
        _matchStarted = true;
    }

    public FighterVisualState GetFighterVisualState(byte fighterSlot)
    {
        ValidateFighterSlot(fighterSlot, nameof(fighterSlot));
        return _fighterVisuals[fighterSlot];
    }

    public PotrebyPresentationCue Consume(in PotrebyConfirmedImpact impact)
    {
        EnsureMatchStarted();
        ValidateImpact(impact);

        if (impact.MatchId != _matchId || impact.MatchSeed != _matchSeed)
            throw new InvalidOperationException("Impact belongs to a different Potreby match.");
        if (impact.EventSequence <= _lastEventSequence)
            throw new InvalidOperationException("Impact event sequence is stale or duplicated.");
        if (impact.SimulationTick < _lastSimulationTick)
            throw new InvalidOperationException("Impact simulation tick moved backwards.");

        _lastEventSequence = impact.EventSequence;
        _lastSimulationTick = impact.SimulationTick;

        int severity = CalculateSeverity(impact);
        AnimationCueFlags animation = BuildAnimationCues(impact);
        IReadOnlyList<VfxCue> vfx = BuildVfxCues(impact, severity);
        IReadOnlyList<CameraCue> camera = BuildCameraCues(impact, severity);
        IReadOnlyList<AudioCue> audio = BuildAudioCues(impact, severity);
        HapticCue? haptics = BuildHapticCue(impact, severity);
        FighterVisualState visualState = UpdatePersistentDamage(impact, severity);

        return new PotrebyPresentationCue(
            impact.EventSequence,
            impact.SimulationTick,
            impact.AttackerSlot,
            impact.DefenderSlot,
            CalculateImpactFrames(impact),
            impact.NativeHitStopFrames,
            impact.NativeHitStopFrames > 0,
            animation,
            vfx,
            camera,
            audio,
            haptics,
            visualState);
    }

    private void EnsureMatchStarted()
    {
        if (!_matchStarted)
            throw new InvalidOperationException("BeginMatch must be called before consuming impacts.");
    }

    private static void ValidateFighterSlot(byte slot, string parameterName)
    {
        if (slot > 1)
            throw new ArgumentOutOfRangeException(parameterName, "Potreby matches contain two fighters.");
    }

    private static void ValidateImpact(in PotrebyConfirmedImpact impact)
    {
        if (impact.MatchId == 0 || impact.EventSequence == 0)
            throw new ArgumentOutOfRangeException(nameof(impact), "Match and event identifiers must be non-zero.");
        ValidateFighterSlot(impact.AttackerSlot, nameof(impact.AttackerSlot));
        ValidateFighterSlot(impact.DefenderSlot, nameof(impact.DefenderSlot));
        if (impact.AttackerSlot == impact.DefenderSlot)
            throw new ArgumentException("Attacker and defender slots must differ.", nameof(impact));
        if (impact.NativeHitStopFrames > MaximumNativeHitStopFrames)
            throw new ArgumentOutOfRangeException(nameof(impact), "Native hit-stop exceeds the C17 combat ABI limit.");
        if (impact.ContactNormalXQ15 == 0 && impact.ContactNormalYQ15 == 0)
            throw new ArgumentException("Contact normal cannot be a zero vector.", nameof(impact));
        if (!Enum.IsDefined(impact.Kind) || !Enum.IsDefined(impact.Zone) || !Enum.IsDefined(impact.Material))
            throw new ArgumentOutOfRangeException(nameof(impact), "Unknown impact enum value.");
    }

    private static int CalculateSeverity(in PotrebyConfirmedImpact impact)
    {
        long raw = impact.ImpulseQ8 * 1000L / 1024L;
        int comboBonus = Math.Min(impact.ComboIndex, (byte)10) * 18;
        int kindBonus = impact.Kind switch
        {
            ImpactKind.CounterHit => 150,
            ImpactKind.SpecialHit => 110,
            ImpactKind.HeavyHit => 75,
            ImpactKind.Trade => 90,
            ImpactKind.GuardCrush => 100,
            ImpactKind.Knockout => 180,
            ImpactKind.WallBounce or ImpactKind.FloorBreak => 120,
            ImpactKind.GrappleClash or ImpactKind.AirToAir => 95,
            ImpactKind.ArmoredHit => 80,
            ImpactKind.JuggleImpact => 45,
            _ => 0
        };

        return (int)Math.Clamp(raw + comboBonus + kindBonus, 100L, 1000L);
    }

    private static byte CalculateImpactFrames(in PotrebyConfirmedImpact impact)
    {
        return impact.Kind switch
        {
            ImpactKind.CounterHit or ImpactKind.Knockout or ImpactKind.FloorBreak
                or ImpactKind.GrappleClash or ImpactKind.AirToAir => 3,
            ImpactKind.HeavyHit or ImpactKind.SpecialHit or ImpactKind.Trade or ImpactKind.GuardCrush
                or ImpactKind.ArmoredHit or ImpactKind.JuggleImpact => 2,
            _ => 1
        };
    }

    private static AnimationCueFlags BuildAnimationCues(in PotrebyConfirmedImpact impact)
    {
        AnimationCueFlags cues = AnimationCueFlags.ContactIk
            | AnimationCueFlags.Recoil
            | AnimationCueFlags.EyeTracking
            | AnimationCueFlags.FingerCurl;

        if (impact.Kind is ImpactKind.Block or ImpactKind.GuardCrush)
            cues |= AnimationCueFlags.BlockStun | AnimationCueFlags.Pushback | AnimationCueFlags.GuardReaction;
        else
            cues |= AnimationCueFlags.SoftBodyDeform | AnimationCueFlags.Flinch
                | AnimationCueFlags.WeightTransfer | AnimationCueFlags.MuscleFlex;

        if (impact.Kind is ImpactKind.CounterHit or ImpactKind.Trade)
            cues |= AnimationCueFlags.CounterHitExtension;
        if (impact.Kind == ImpactKind.AirToAir)
            cues |= AnimationCueFlags.AirCollision;
        if (impact.Kind == ImpactKind.JuggleImpact)
            cues |= AnimationCueFlags.JuggleWeightDecay;
        if (impact.Kind == ImpactKind.ArmoredHit)
            cues |= AnimationCueFlags.ArmorImpact;
        if (impact.Kind is ImpactKind.HeavyHit or ImpactKind.SpecialHit or ImpactKind.CounterHit)
            cues |= AnimationCueFlags.VeinPulse;
        if (impact.Kind is ImpactKind.Throw or ImpactKind.WallBounce or ImpactKind.FloorBreak or ImpactKind.Knockout)
            cues |= AnimationCueFlags.ActiveRagdollBlend | AnimationCueFlags.AsymmetricFall
                | AnimationCueFlags.FootPlant | AnimationCueFlags.SurfaceDrag;
        if (impact.Kind is ImpactKind.Throw or ImpactKind.GrappleClash)
            cues |= AnimationCueFlags.PrecisionGrapple;
        if (impact.Kind == ImpactKind.GrappleClash)
            cues |= AnimationCueFlags.ActiveRagdollBlend | AnimationCueFlags.WeightTransfer;
        if (impact.Kind is ImpactKind.WallBounce or ImpactKind.FloorBreak)
            cues |= AnimationCueFlags.ArmorImpact;
        if (impact.Zone == HitZone.Leg || impact.Zone == HitZone.Ground)
            cues |= AnimationCueFlags.FootPlant;
        if (impact.Material is SurfaceMaterial.Fabric or SurfaceMaterial.Armor)
            cues |= AnimationCueFlags.ClothWind;
        if (impact.RelativeSpeedQ8 >= 900)
            cues |= AnimationCueFlags.Anticipation;

        return cues;
    }

    private IReadOnlyList<VfxCue> BuildVfxCues(PotrebyConfirmedImpact impact, int severity)
    {
        var cues = new List<VfxCue>(8);
        Add(VfxKind.ImpactFrame, severity, CalculateImpactFrames(impact) + 1);
        Add(impact.Kind is ImpactKind.Block or ImpactKind.GuardCrush
            ? VfxKind.BlockEnergy : VfxKind.HitSparks, severity, 8);
        Add(VfxKind.EmissiveFlash, severity, 3);

        if (_profile.EnableBloodAndSweat && impact.Kind is not ImpactKind.Block)
        {
            Add(VfxKind.SweatSpray, Math.Max(120, severity / 2), 12);
            if (impact.Kind is ImpactKind.HeavyHit or ImpactKind.SpecialHit or ImpactKind.CounterHit
                or ImpactKind.Knockout or ImpactKind.Throw)
                Add(VfxKind.BloodSplatter, Math.Max(100, severity * 3 / 4), 20);
        }

        Add(VfxKind.VolumetricDust, severity / 3, 18);
        Add(VfxKind.AmbientOcclusionPulse, severity / 2, 3);
        if (impact.Kind is not ImpactKind.Block)
            Add(VfxKind.RefractionParticles, severity / 4, 8);
        if (impact.NativeHitStopFrames > 0)
            Add(VfxKind.FrozenParticles, severity / 2, impact.NativeHitStopFrames);
        if (_profile.EnableCameraLensSplatter && severity >= 700)
            Add(VfxKind.LensSplatter, severity / 3, 24);
        if (impact.Kind is ImpactKind.SpecialHit or ImpactKind.CounterHit or ImpactKind.ArmoredHit)
            Add(VfxKind.RimLightFlash, severity, 4);
        if (severity >= 600)
        {
            Add(VfxKind.ShockwaveRing, severity, 16);
            Add(VfxKind.HeatHaze, severity / 2, 10);
        }
        if (impact.Material is SurfaceMaterial.Armor or SurfaceMaterial.Metal)
        {
            Add(VfxKind.ArmorFragments, severity, 14);
            Add(VfxKind.HotMetalGlow, severity, 10);
        }
        if (impact.Kind is ImpactKind.WallBounce or ImpactKind.FloorBreak)
        {
            Add(VfxKind.EnvironmentDebris, severity, 24);
            Add(VfxKind.ArenaDamage, severity, 0);
        }
        if (impact.Kind != ImpactKind.Block)
        {
            Add(VfxKind.PersistentDecal, Math.Max(100, severity / 2), 0);
            Add(VfxKind.GroundScuff, Math.Max(100, severity / 3), 0);
        }
        if (severity >= 750)
            Add(VfxKind.ChromaticAberration, severity / 3, 4);
        if (impact.Kind == ImpactKind.Knockout)
            Add(VfxKind.CriticalVignette, severity, 20);
        if (impact.Kind is ImpactKind.HeavyHit or ImpactKind.SpecialHit or ImpactKind.CounterHit)
            Add(VfxKind.MotionRibbon, severity, 8);
        if (impact.Kind is ImpactKind.Throw or ImpactKind.FloorBreak)
            Add(VfxKind.DustVortex, severity, 18);
        if (_profile.EnableBloodAndSweat
            && impact.Kind is (ImpactKind.HeavyHit or ImpactKind.SpecialHit or ImpactKind.CounterHit or ImpactKind.Knockout))
            Add(VfxKind.FluidImpact, severity / 3, 8);
        if (impact.Kind is ImpactKind.HeavyHit or ImpactKind.SpecialHit or ImpactKind.CounterHit)
            Add(VfxKind.PerObjectMotionBlur, severity / 2, 3);

        return cues;

        void Add(VfxKind kind, int intensity, int duration)
        {
            cues.Add(new VfxCue(
                kind,
                (ushort)Math.Clamp(intensity, 0, 1000),
                (ushort)Math.Clamp(duration, 0, ushort.MaxValue),
                impact.ContactXpx,
                impact.ContactYpx,
                DeriveSeed(_matchSeed, impact.EventSequence, (ulong)kind)));
        }
    }

    private static IReadOnlyList<CameraCue> BuildCameraCues(in PotrebyConfirmedImpact impact, int severity)
    {
        var cues = new List<CameraCue>(6)
        {
            new(CameraEffectKind.Shake, (ushort)(severity * 3 / 4), 5, 0),
            new(CameraEffectKind.DirectionalPush, (ushort)severity, 4,
                impact.ContactNormalXQ15 < 0 ? -severity : severity),
            new(CameraEffectKind.ShutterChange, (ushort)severity, 3, 180)
        };

        if (severity >= 550)
        {
            cues.Add(new CameraCue(CameraEffectKind.ImpactZoom, (ushort)(severity / 2), 5, 108));
            cues.Add(new CameraCue(CameraEffectKind.RackFocus, (ushort)severity, 7, impact.ContactYpx));
        }
        if (impact.Kind is ImpactKind.CounterHit or ImpactKind.Knockout or ImpactKind.FloorBreak)
            cues.Add(new CameraCue(CameraEffectKind.DutchTilt, (ushort)(severity / 3), 6, 250));
        if (impact.Kind == ImpactKind.Knockout)
        {
            cues.Add(new CameraCue(CameraEffectKind.KnockoutSlowMotion, (ushort)severity, 30, 250));
            cues.Add(new CameraCue(CameraEffectKind.GroundLevelAngle, (ushort)severity, 18, 0));
            cues.Add(new CameraCue(CameraEffectKind.MacroImpact, (ushort)severity, 8, (int)impact.Zone));
        }
        if (impact.Kind == ImpactKind.Throw)
            cues.Add(new CameraCue(CameraEffectKind.OrbitSweep, (ushort)(severity / 2), 12, 360));
        if (impact.Kind is ImpactKind.HeavyHit or ImpactKind.SpecialHit)
            cues.Add(new CameraCue(CameraEffectKind.LimbTracking, (ushort)severity, 6, (int)impact.Zone));
        if (severity >= 700)
        {
            cues.Add(new CameraCue(CameraEffectKind.HandheldShake, (ushort)(severity / 4), 8, 0));
            cues.Add(new CameraCue(CameraEffectKind.DepthOfFieldJitter, (ushort)(severity / 2), 4, 0));
        }
        if (impact.Kind is ImpactKind.WallBounce or ImpactKind.FloorBreak)
            cues.Add(new CameraCue(CameraEffectKind.InertiaPan, (ushort)severity, 10, impact.ContactNormalXQ15));
        if (impact.Kind is ImpactKind.SpecialHit or ImpactKind.Knockout)
            cues.Add(new CameraCue(CameraEffectKind.CinematicCutaway, (ushort)(severity / 2), 14, (int)impact.Zone));

        return cues;
    }

    private IReadOnlyList<AudioCue> BuildAudioCues(in PotrebyConfirmedImpact impact, int severity)
    {
        var cues = new List<AudioCue>(6)
        {
            new(AudioLayerKind.PunchTransient, (ushort)severity, 3, 0, (byte)impact.Material),
            new(AudioLayerKind.BodyBass, (ushort)(severity * 3 / 4), 8, -120, (byte)impact.Material),
            new(AudioLayerKind.MaterialImpact, (ushort)severity, 6, 0, (byte)impact.Material)
        };

        if (impact.RelativeSpeedQ8 >= 220)
            cues.Add(new AudioCue(AudioLayerKind.AirWhoosh, (ushort)Math.Min(1000, impact.RelativeSpeedQ8), 7, -40, 0));
        if (impact.Kind is ImpactKind.HeavyHit or ImpactKind.SpecialHit or ImpactKind.CounterHit or ImpactKind.Knockout)
            cues.Add(new AudioCue(AudioLayerKind.FighterGrunt, (ushort)(severity * 2 / 3), 10, -80, 0));
        if (severity >= 600)
        {
            cues.Add(new AudioCue(AudioLayerKind.CrowdDuck, (ushort)(severity * 3 / 4), 5, 0, 0));
            cues.Add(new AudioCue(AudioLayerKind.SubBassDrop, (ushort)severity, 12, -240, 0));
        }
        if (impact.Kind is ImpactKind.Throw or ImpactKind.WallBounce or ImpactKind.FloorBreak)
            cues.Add(new AudioCue(AudioLayerKind.GroundFriction, (ushort)severity, 12, -60, (byte)impact.Material));
        if (impact.Kind is ImpactKind.CounterHit or ImpactKind.Knockout)
            cues.Add(new AudioCue(AudioLayerKind.BoneCrack, (ushort)(severity / 2), 4, 80, 0));
        if (impact.Kind == ImpactKind.Knockout)
        {
            cues.Add(new AudioCue(AudioLayerKind.Tinnitus, (ushort)(severity / 2), 28, -300, 0));
            cues.Add(new AudioCue(AudioLayerKind.SlowMotionPitch, (ushort)severity, 24, -180, 0));
        }
        if (severity >= 700)
            cues.Add(new AudioCue(AudioLayerKind.SpatialEcho, (ushort)(severity / 2), 18, -40, (byte)impact.Material));
        if (_profile.EnableBloodAndSweat
            && impact.Kind is (ImpactKind.SpecialHit or ImpactKind.CounterHit))
            cues.Add(new AudioCue(AudioLayerKind.FluidImpact, (ushort)(severity / 3), 5, 0, (byte)impact.Material));
        if (impact.Kind == ImpactKind.SpecialHit)
            cues.Add(new AudioCue(AudioLayerKind.SonicPop, (ushort)(severity / 2), 5, 120, (byte)impact.Material));
        if (impact.Material is SurfaceMaterial.Metal or SurfaceMaterial.Armor)
            cues.Add(new AudioCue(AudioLayerKind.WeaponMaterial, (ushort)severity, 9, 40, (byte)impact.Material));

        return cues;
    }

    private HapticCue? BuildHapticCue(in PotrebyConfirmedImpact impact, int severity)
    {
        if (!_profile.EnableHaptics || !impact.DefenderHasController)
            return null;

        ushort left = impact.ContactNormalXQ15 < 0 ? (ushort)severity : (ushort)(severity / 5);
        ushort right = impact.ContactNormalXQ15 > 0 ? (ushort)severity : (ushort)(severity / 5);
        ushort resistance = impact.Kind is ImpactKind.Block or ImpactKind.GuardCrush or ImpactKind.Throw
            ? (ushort)Math.Clamp(severity * 4 / 5, 0, 1000)
            : (ushort)0;

        return new HapticCue(left, right, 35, resistance);
    }

    private FighterVisualState UpdatePersistentDamage(in PotrebyConfirmedImpact impact, int severity)
    {
        FighterVisualState previous = _fighterVisuals[impact.DefenderSlot];
        byte bruise = previous.Bruise;
        byte cuts = previous.Cuts;
        byte cloth = previous.ClothDamage;
        byte armor = previous.ArmorDamage;
        byte sweat = previous.Sweat;

        if (impact.Kind is not ImpactKind.Block)
            bruise = AddPercent(bruise, severity / 16);
        if (impact.Kind is ImpactKind.SpecialHit or ImpactKind.CounterHit or ImpactKind.Knockout)
            cuts = AddPercent(cuts, severity / 20);
        if (impact.Material == SurfaceMaterial.Fabric)
            cloth = AddPercent(cloth, severity / 18);
        if (impact.Material is SurfaceMaterial.Armor or SurfaceMaterial.Metal)
            armor = AddPercent(armor, severity / 14);
        if (impact.Kind is not ImpactKind.Block)
            sweat = AddPercent(sweat, Math.Max(2, severity / 25));

        var updated = new FighterVisualState(
            bruise, cuts, cloth, armor, sweat, impact.Zone, impact.SimulationTick);
        _fighterVisuals[impact.DefenderSlot] = updated;
        return updated;
    }

    private static byte AddPercent(byte current, int amount)
    {
        return (byte)Math.Clamp(current + amount, 0, 100);
    }

    private static ulong DeriveSeed(ulong matchSeed, ulong sequence, ulong effectKind)
    {
        ulong value = matchSeed ^ (sequence * 0x9E3779B97F4A7C15UL) ^ (effectKind * 0xD6E8FEB86659FD93UL);
        value ^= value >> 30;
        value *= 0xBF58476D1CE4E5B9UL;
        value ^= value >> 27;
        value *= 0x94D049BB133111EBUL;
        return value ^ (value >> 31);
    }
}
