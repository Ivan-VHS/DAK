namespace Ventu.MusicEngine.Core;

/// <summary>A small, stable PRNG so a seed produces the same musical decisions across platforms.</summary>
public sealed class SeededRandom
{
    private ulong _state;

    public SeededRandom(int seed)
    {
        _state = Mix(unchecked((uint)seed) + 0x9E3779B97F4A7C15UL);
        if (_state == 0) _state = 0xA0761D6478BD642FUL;
    }

    public ulong NextUInt64()
    {
        _state += 0x9E3779B97F4A7C15UL;
        return Mix(_state);
    }

    public double NextDouble() => (NextUInt64() >> 11) * (1.0 / 9007199254740992.0);

    public int NextInt(int exclusiveMaximum)
    {
        if (exclusiveMaximum <= 0) throw new ArgumentOutOfRangeException(nameof(exclusiveMaximum));
        return (int)(NextUInt64() % (uint)exclusiveMaximum);
    }

    public bool Chance(double probability) =>
        NextDouble() < Math.Clamp(probability, 0.0, 1.0);

    private static ulong Mix(ulong value)
    {
        value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9UL;
        value = (value ^ (value >> 27)) * 0x94D049BB133111EBUL;
        return value ^ (value >> 31);
    }
}
