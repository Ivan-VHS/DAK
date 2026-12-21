using System.Security.Cryptography;
using System.Text.Json;

namespace EntropyRelay.Core;

public enum GamePhase
{
    PulseTravel,
    OrbitNavigation,
    GardenTend,
    SignalTransmit,
    MemoryScan
}

public readonly record struct Impulse(double HoldDurationSeconds, double TimingAccuracy, long ReleasedAt);

public sealed class GameState
{
    public ulong WorldSeed { get; set; }
    public GamePhase Phase { get; set; }
    public int Cycle { get; set; }
    public double PhaseTime { get; set; }
    public float Energy { get; set; }
    public float Integrity { get; set; } = 1f;
    public float SignalClarity { get; set; } = 0.5f;
    public float GardenQuality { get; set; } = 0.5f;
    public string Message { get; set; } = "A weak signal is waiting in the dark.";
}

public sealed class MetaProgression
{
    private const int SaveVersion = 1;
    private static readonly JsonSerializerOptions JsonOptions = new() { WriteIndented = true };

    public int Version { get; set; } = SaveVersion;
    public int CompletedCycles { get; set; }
    public int TotalScans { get; set; }
    public float BestSignalClarity { get; set; }
    public List<string> UnlockedFragments { get; set; } = [];

    public static string SavePath
    {
        get
        {
            var root = OperatingSystem.IsWindows()
                ? Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData)
                : Environment.GetEnvironmentVariable("XDG_DATA_HOME")
                    ?? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), ".local", "share");
            return Path.Combine(root, "IvanVHS", "EntropyRelay", "save.json");
        }
    }

    public static MetaProgression Load()
    {
        try
        {
            if (!File.Exists(SavePath)) return new MetaProgression();
            var loaded = JsonSerializer.Deserialize<MetaProgression>(File.ReadAllText(SavePath), JsonOptions);
            return loaded is { Version: SaveVersion } ? loaded : new MetaProgression();
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or JsonException)
        {
            return new MetaProgression();
        }
    }

    public void Unlock(string fragment)
    {
        if (string.IsNullOrWhiteSpace(fragment)) return;
        if (!UnlockedFragments.Contains(fragment, StringComparer.Ordinal))
        {
            UnlockedFragments.Add(fragment);
        }
    }

    public void Save()
    {
        try
        {
            var directory = Path.GetDirectoryName(SavePath);
            if (string.IsNullOrEmpty(directory)) return;
            Directory.CreateDirectory(directory);
            var temporaryPath = SavePath + ".tmp";
            File.WriteAllText(temporaryPath, JsonSerializer.Serialize(this, JsonOptions));
            File.Move(temporaryPath, SavePath, overwrite: true);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            // A full disk or a read-only profile must not terminate an active run.
        }
    }
}

public sealed class SeededRandom
{
    private ulong _state;

    public SeededRandom(ulong seed) => _state = seed;

    public ulong NextUInt64()
    {
        _state += 0x9E3779B97F4A7C15UL;
        var value = _state;
        value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9UL;
        value = (value ^ (value >> 27)) * 0x94D049BB133111EBUL;
        return value ^ (value >> 31);
    }

    public double NextDouble() => (NextUInt64() >> 11) * (1.0 / (1UL << 53));

    public int NextInt(int exclusiveMaximum)
    {
        if (exclusiveMaximum <= 0) throw new ArgumentOutOfRangeException(nameof(exclusiveMaximum));
        return (int)(NextUInt64() % (uint)exclusiveMaximum);
    }

    public static ulong CreateSeed()
    {
        Span<byte> bytes = stackalloc byte[sizeof(ulong)];
        RandomNumberGenerator.Fill(bytes);
        return BitConverter.ToUInt64(bytes);
    }

    public static ulong Mix(ulong value)
    {
        var random = new SeededRandom(value);
        return random.NextUInt64();
    }
}
