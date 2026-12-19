using System.Numerics;

namespace OrbitalBreach.Core;

public enum SlotKind : byte
{
    A = 0,
    K = 1,
    G = 2
}

public enum RunPhase : byte
{
    InFlight = 0,
    Extracted = 1,
    Destroyed = 2
}

[Flags]
public enum AudioCue : ushort
{
    None = 0,
    Beat = 1 << 0,
    Pulse = 1 << 1,
    Tether = 1 << 2,
    Shield = 1 << 3,
    Parry = 1 << 4,
    Hit = 1 << 5,
    Extract = 1 << 6,
    GravityDrag = 1 << 7,
    Overload = 1 << 8
}

/// <summary>
/// Eight two-bit action cells packed into one value. Construction and editing
/// allocate nothing, and the value is safe to store in a replay header.
/// </summary>
public readonly struct SlotPlan : IEquatable<SlotPlan>
{
    public const int Length = 8;
    private readonly ulong _packed;

    public SlotPlan(ReadOnlySpan<SlotKind> slots)
    {
        if (slots.Length != Length)
            throw new ArgumentException($"A sector plan must contain exactly {Length} cells.", nameof(slots));

        ulong packed = 0;
        for (int i = 0; i < Length; i++)
        {
            if ((byte)slots[i] > (byte)SlotKind.G)
                throw new ArgumentOutOfRangeException(nameof(slots), "Unknown slot action.");
            packed |= (ulong)slots[i] << (i * 2);
        }

        _packed = packed;
    }

    private SlotPlan(ulong packed) => _packed = packed;

    public ulong Packed => _packed;

    public static SlotPlan Default => new(
    [
        SlotKind.K, SlotKind.A, SlotKind.G, SlotKind.K,
        SlotKind.A, SlotKind.G, SlotKind.K, SlotKind.G
    ]);

    public SlotKind At(int index)
    {
        int cell = ((index % Length) + Length) % Length;
        return (SlotKind)((_packed >> (cell * 2)) & 0x3UL);
    }

    public SlotPlan With(int index, SlotKind action)
    {
        if ((uint)index >= Length)
            throw new ArgumentOutOfRangeException(nameof(index));
        if ((byte)action > (byte)SlotKind.G)
            throw new ArgumentOutOfRangeException(nameof(action));

        int shift = index * 2;
        ulong mask = 0x3UL << shift;
        return new SlotPlan((_packed & ~mask) | ((ulong)action << shift));
    }

    public static SlotPlan FromPacked(ulong packed)
    {
        for (int i = 0; i < Length; i++)
        {
            if (((packed >> (i * 2)) & 0x3UL) == 3UL)
                throw new InvalidDataException("Replay contains an invalid slot kind.");
        }
        return new SlotPlan(packed);
    }

    public bool Equals(SlotPlan other) => _packed == other._packed;
    public override bool Equals(object? obj) => obj is SlotPlan other && Equals(other);
    public override int GetHashCode() => _packed.GetHashCode();
    public static bool operator ==(SlotPlan left, SlotPlan right) => left.Equals(right);
    public static bool operator !=(SlotPlan left, SlotPlan right) => !left.Equals(right);
}

public struct SeedRng
{
    private ulong _state;

    public SeedRng(ulong seed) => _state = seed == 0 ? 0x9E3779B97F4A7C15UL : seed;

    public ulong State => _state;

    public ulong NextUInt64()
    {
        ulong x = _state;
        x ^= x >> 12;
        x ^= x << 25;
        x ^= x >> 27;
        _state = x;
        return x * 0x2545F4914F6CDD1DUL;
    }

    public float NextFloat() => (NextUInt64() >> 40) / 16777216f;

    public int NextInt(int exclusiveMax)
    {
        if (exclusiveMax <= 0)
            throw new ArgumentOutOfRangeException(nameof(exclusiveMax));
        return (int)(NextUInt64() % (uint)exclusiveMax);
    }
}

public struct ShipState
{
    public Vector2 Position;
    public Vector2 Velocity;
    public float Angle;
    public float AngularVelocity;
    public float Radius;
    public float StallTime;
    public float Heat;
    public float Hull;
    public float LootMultiplier;
    public float ShieldTimer;
    public float ParryTimer;
    public float PulseCooldown;
    public float HoldTime;
    public int Combo;
    public int Score;
    public int CarriedCargo;
    public int DeliveredCargo;
    public int HitStopFrames;
    public int OverloadLockTicks;
}

public struct Projectile
{
    public bool Active;
    public bool Hostile;
    public bool Reflected;
    public Vector2 Position;
    public Vector2 Velocity;
    public float Damage;
    public float Lifetime;
}

public struct EnemyState
{
    public bool Active;
    public Vector2 Position;
    public float Angle;
    public float Radius;
    public float AngularVelocity;
    public float FireCooldown;
    public float Hull;
}

public struct CargoState
{
    public bool Active;
    public bool Tethered;
    public Vector2 Position;
    public float Lifetime;
}

public struct ExtractionGate
{
    public float Angle;
    public float Radius;
    public bool Open;
    public float WindowProgress;
}

public readonly record struct ReplayFrame(int HostTick, bool Pressed, bool Held);
