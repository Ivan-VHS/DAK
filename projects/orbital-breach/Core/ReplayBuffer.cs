using System.Buffers.Binary;

namespace OrbitalBreach.Core;

/// <summary>
/// Bounded, allocation-free input recorder. The file format is versioned and
/// carries the sector seed and packed plan alongside the exact host-tick input.
/// </summary>
public sealed class ReplayBuffer
{
    public const int DefaultCapacity = 8192;
    private const int Magic = 0x3152424F; // "OBR1" in little-endian byte order.
    private const ushort Version = 1;

    private readonly ReplayFrame[] _frames;
    private int _writeIndex;
    private int _count;

    public ReplayBuffer(ulong seed, SlotPlan plan, int capacity = DefaultCapacity)
    {
        if (capacity < 1 || capacity > 1_000_000)
            throw new ArgumentOutOfRangeException(nameof(capacity));

        Seed = seed;
        Plan = plan;
        _frames = new ReplayFrame[capacity];
    }

    public ulong Seed { get; }
    public SlotPlan Plan { get; }
    public int Count => _count;
    public int Capacity => _frames.Length;

    public void Record(int hostTick, bool pressed, bool held)
    {
        _frames[_writeIndex] = new ReplayFrame(hostTick, pressed, held);
        _writeIndex = (_writeIndex + 1) % _frames.Length;
        if (_count < _frames.Length)
            _count++;
    }

    public bool TryGetFrame(int index, out ReplayFrame frame)
    {
        if ((uint)index >= (uint)_count)
        {
            frame = default;
            return false;
        }

        int oldest = (_writeIndex - _count + _frames.Length) % _frames.Length;
        frame = _frames[(oldest + index) % _frames.Length];
        return true;
    }

    public ReplayBuffer Clone()
    {
        var copy = new ReplayBuffer(Seed, Plan, Math.Max(1, _count));
        for (int i = 0; i < _count; i++)
        {
            TryGetFrame(i, out ReplayFrame frame);
            copy.Record(frame.HostTick, frame.Pressed, frame.Held);
        }
        return copy;
    }

    public void WriteTo(Stream destination)
    {
        ArgumentNullException.ThrowIfNull(destination);
        using var writer = new BinaryWriter(destination, System.Text.Encoding.UTF8, leaveOpen: true);
        writer.Write(Magic);
        writer.Write(Version);
        writer.Write(Seed);
        writer.Write(Plan.Packed);
        writer.Write(_count);

        for (int i = 0; i < _count; i++)
        {
            TryGetFrame(i, out ReplayFrame frame);
            writer.Write(frame.HostTick);
            writer.Write(frame.Pressed);
            writer.Write(frame.Held);
        }

        writer.Write(ComputeChecksum());
        writer.Flush();
    }

    public static ReplayBuffer ReadFrom(Stream source)
    {
        ArgumentNullException.ThrowIfNull(source);
        using var reader = new BinaryReader(source, System.Text.Encoding.UTF8, leaveOpen: true);

        if (reader.ReadInt32() != Magic)
            throw new InvalidDataException("Not an ORBITAL BREACH replay.");
        if (reader.ReadUInt16() != Version)
            throw new InvalidDataException("Unsupported replay version.");

        ulong seed = reader.ReadUInt64();
        SlotPlan plan = SlotPlan.FromPacked(reader.ReadUInt64());
        int count = reader.ReadInt32();
        if (count < 0 || count > DefaultCapacity)
            throw new InvalidDataException("Replay frame count is outside the supported bound.");

        var replay = new ReplayBuffer(seed, plan, Math.Max(1, count));
        int previousTick = 0;
        for (int i = 0; i < count; i++)
        {
            int tick = reader.ReadInt32();
            bool pressed = reader.ReadBoolean();
            bool held = reader.ReadBoolean();
            if (tick <= previousTick)
                throw new InvalidDataException("Replay ticks must be strictly increasing.");
            previousTick = tick;
            replay.Record(tick, pressed, held);
        }

        ulong expected = reader.ReadUInt64();
        if (replay.ComputeChecksum() != expected)
            throw new InvalidDataException("Replay checksum mismatch.");

        return replay;
    }

    private ulong ComputeChecksum()
    {
        const ulong offset = 14695981039346656037UL;
        const ulong prime = 1099511628211UL;
        ulong hash = offset;

        Mix(Seed);
        Mix(Plan.Packed);
        Mix((ulong)_count);
        for (int i = 0; i < _count; i++)
        {
            TryGetFrame(i, out ReplayFrame frame);
            Mix((uint)frame.HostTick);
            Mix(frame.Pressed ? 1UL : 0UL);
            Mix(frame.Held ? 1UL : 0UL);
        }

        return hash;

        void Mix(ulong value)
        {
            for (int b = 0; b < 8; b++)
            {
                hash ^= (byte)(value & 0xFF);
                hash *= prime;
                value >>= 8;
            }
        }
    }
}
