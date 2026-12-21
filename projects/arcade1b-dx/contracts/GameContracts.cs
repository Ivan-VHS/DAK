using System.Runtime.InteropServices;
using System.Text;
using System.Text.Json;

namespace Arcade1B.Contracts;

public enum GamePhase : uint
{
    LoopA = 0,
    Fever = 1,
    LoopB = 2
}

public enum GameKind : uint
{
    PendulumLatch = 1,
    PhaseShift = 2,
    PulseVault = 3
}

[StructLayout(LayoutKind.Sequential, Pack = 4)]
public struct FrameInput
{
    public uint PressedThisFrame;
    public uint Held;
    public uint DtTicks;
    public uint HoldDurationTicks;
}

[StructLayout(LayoutKind.Sequential, Pack = 4)]
public struct LoopModifiers
{
    public int SpeedScaleQ16;
    public int WindowScaleQ16;
    public uint Flags;
    public uint Reserved;
}

[StructLayout(LayoutKind.Sequential, Pack = 4)]
public struct GameStatus
{
    public ulong Score;
    public uint Combo;
    public uint FuelOrTimer;
    public uint LockoutRemaining;
    public uint LoopIndex;
    public int PlayerHp;
    public int OpponentHp;
    public byte Phase;
    public byte HasJustShield;
    public byte CompletedLoop;
    public byte GameOver;
}

[StructLayout(LayoutKind.Sequential, Pack = 4)]
public struct GameProfile
{
    public uint BaseHp;
    public uint OpponentHp;
    public uint MultiplierQ16;
    public uint RegenPerLoop;
    public uint LifestealPermille;
    public uint FuelRefillUnits;
    public uint GhostBurnoutTicks;
    public uint PulseAntiSpamTicks;
    public uint PulseLockoutTicks;
    public uint LightDamageMin;
    public uint LightDamageMax;
    public uint HeavyDamageMin;
    public uint HeavyDamageMax;
}

[StructLayout(LayoutKind.Sequential, Pack = 4)]
public struct Arcade1BState
{
    public uint StructSize;
    public ushort AbiMajor;
    public ushort AbiMinor;
    public uint GameKind;
    public uint Phase;
    public ulong Seed;
    public ulong TickIndex;
    public GameStatus Status;
    public int PendulumSpeedQ16;
    public int PendulumDirection;
    public uint PendulumHeldTicks;
    public uint PhaseLayer;
    public uint GhostActive;
    public uint GhostMeter;
    public uint PulseLatches;
    public uint PulseMasterLock;
    public ulong PulseLastActionTick;
    public uint PulseSeenAction;
    public uint Queue0;
    public uint Queue1;
    public uint Queue2;
    public uint Queue3;
    public uint Queue4;
    public uint Queue5;
    public uint Queue6;
    public uint Queue7;
    public uint Queue8;
    public uint Queue9;
    public uint QueueCount;
    public uint QueueCursor;
    public uint RngState;
    public uint GuardActive;
    public uint Reserved;
    public int MultiplierQ16;
    public GameProfile Profile;
}

[StructLayout(LayoutKind.Sequential, Pack = 4)]
public struct Arcade1BSnapshot
{
    public uint Magic;
    public uint Version;
    public uint StructSize;
    public uint Crc32;
    public Arcade1BState State;
}

public sealed record RunReport(
    string Author,
    string TaskId,
    string Status,
    uint FinalStateCrc32,
    ulong FinalStateXxHash64,
    ulong FinalTick);

public static class Arcade1BAbi
{
    public static void ValidateLayout()
    {
        RequireSize<FrameInput>(16);
        RequireSize<LoopModifiers>(16);
        RequireSize<GameStatus>(36);
        RequireSize<GameProfile>(52);
        RequireSize<Arcade1BState>(228);
        RequireSize<Arcade1BSnapshot>(244);

        RequireOffset<Arcade1BState>(nameof(Arcade1BState.Status), 32);
        RequireOffset<Arcade1BState>(nameof(Arcade1BState.Queue0), 112);
        RequireOffset<Arcade1BState>(nameof(Arcade1BState.Profile), 176);
        RequireOffset<Arcade1BSnapshot>(nameof(Arcade1BSnapshot.State), 16);
        RequireOffset<GameStatus>(nameof(GameStatus.PlayerHp), 24);
    }

    private static void RequireSize<T>(int expected) where T : struct
    {
        var actual = Marshal.SizeOf<T>();
        if (actual != expected)
            throw new InvalidOperationException(
                $"{typeof(T).Name} ABI size mismatch: expected {expected}, got {actual}");
    }

    private static void RequireOffset<T>(string field, int expected) where T : struct
    {
        var actual = Marshal.OffsetOf<T>(field).ToInt32();
        if (actual != expected)
            throw new InvalidOperationException(
                $"{typeof(T).Name}.{field} ABI offset mismatch: expected {expected}, got {actual}");
    }
}

public static class NativeArcade1B
{
    private const string LibraryName = "dak_arcade1b_dx";

    [DllImport(LibraryName, EntryPoint = "dak_arcade1b_step",
        CallingConvention = CallingConvention.Cdecl)]
    public static extern int Step(
        ref Arcade1BState state,
        in FrameInput input,
        in LoopModifiers modifiers);

    [DllImport(LibraryName, EntryPoint = "dak_arcade1b_state_digest64",
        CallingConvention = CallingConvention.Cdecl)]
    public static extern int StateDigest64(in Arcade1BState state, out ulong digest);

    [DllImport(LibraryName, EntryPoint = "dak_arcade1b_snapshot_capture",
        CallingConvention = CallingConvention.Cdecl)]
    public static extern int Capture(
        in Arcade1BState state,
        out Arcade1BSnapshot snapshot);

    [DllImport(LibraryName, EntryPoint = "dak_arcade1b_snapshot_restore",
        CallingConvention = CallingConvention.Cdecl)]
    public static extern int Restore(
        ref Arcade1BState state,
        in Arcade1BSnapshot snapshot);
}

public static class RunReportWriter
{
    public static void WriteAtomic(string path, RunReport report)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(path);
        ArgumentNullException.ThrowIfNull(report);

        var fullPath = Path.GetFullPath(path);
        var directory = Path.GetDirectoryName(fullPath)
            ?? throw new InvalidOperationException("Report directory is unavailable.");
        Directory.CreateDirectory(directory);

        var temporaryPath = fullPath + ".tmp";
        var json = JsonSerializer.Serialize(report);
        try
        {
            File.WriteAllText(temporaryPath, json, new UTF8Encoding(false));
            File.Move(temporaryPath, fullPath, overwrite: true);
        }
        finally
        {
            if (File.Exists(temporaryPath))
                File.Delete(temporaryPath);
        }
    }
}
