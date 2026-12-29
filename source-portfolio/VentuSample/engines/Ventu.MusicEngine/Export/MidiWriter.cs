using System.Text;
using Ventu.MusicEngine.Composition;

namespace Ventu.MusicEngine.Export;

public static class MidiWriter
{
    private const int TicksPerQuarter = 480;

    private sealed record ScheduledEvent(int Tick, int Priority, byte[] Bytes);

    public static void Write(string path, SongPlan plan)
    {
        var tracks = new List<byte[]>
        {
            BuildMetaTrack(plan),
            BuildNoteTrack("Drums", 9, plan.DrumHits.Select(hit =>
                (hit.StartBeat, 0.20, DrumNote(hit.Kind), hit.Velocity))),
            BuildNoteTrack("Bass", 0, plan.BassNotes.Select(note =>
                (note.StartBeat, note.DurationBeats, note.MidiNote, note.Velocity))),
            BuildNoteTrack("Harmony", 1, plan.ChordNotes.Select(note =>
                (note.StartBeat, note.DurationBeats, note.MidiNote, note.Velocity))),
            BuildNoteTrack("Lead", 2, plan.LeadNotes.Select(note =>
                (note.StartBeat, note.DurationBeats, note.MidiNote, note.Velocity)))
        };
        if (plan.VocalSyllables.Count > 0)
        {
            tracks.Add(BuildNoteTrack("Vocals", 3, plan.VocalSyllables.Select(note =>
                (note.StartBeat, note.DurationBeats, note.MidiNote, note.Velocity))));
        }

        Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(path))!);
        using var stream = new FileStream(path, FileMode.Create, FileAccess.Write, FileShare.None);
        using var writer = new BinaryWriter(stream);
        writer.Write(Encoding.ASCII.GetBytes("MThd"));
        WriteBigEndian(writer, 6);
        WriteBigEndianShort(writer, 1);
        WriteBigEndianShort(writer, (short)tracks.Count);
        WriteBigEndianShort(writer, TicksPerQuarter);
        foreach (var track in tracks)
        {
            writer.Write(Encoding.ASCII.GetBytes("MTrk"));
            WriteBigEndian(writer, track.Length);
            writer.Write(track);
        }
    }

    private static byte[] BuildMetaTrack(SongPlan plan)
    {
        using var stream = new MemoryStream();
        using var writer = new BinaryWriter(stream);
        WriteVariableLength(writer, 0);
        writer.Write((byte)0xFF);
        writer.Write((byte)0x03);
        WriteVariableLength(writer, 11);
        writer.Write(Encoding.UTF8.GetBytes("Ventu Tempo"));

        var microseconds = (int)Math.Round(60_000_000.0 / plan.TempoBpm);
        WriteVariableLength(writer, 0);
        writer.Write((byte)0xFF);
        writer.Write((byte)0x51);
        writer.Write((byte)0x03);
        writer.Write((byte)((microseconds >> 16) & 0xFF));
        writer.Write((byte)((microseconds >> 8) & 0xFF));
        writer.Write((byte)(microseconds & 0xFF));

        WriteVariableLength(writer, 0);
        writer.Write((byte)0xFF);
        writer.Write((byte)0x58);
        writer.Write(new byte[] { 4, 2, 24, 8 });

        WriteEndOfTrack(writer);
        return stream.ToArray();
    }

    private static byte[] BuildNoteTrack(string name, int channel,
        IEnumerable<(double StartBeat, double DurationBeats, int Note, int Velocity)> notes)
    {
        var events = new List<ScheduledEvent>();
        using var stream = new MemoryStream();
        using var writer = new BinaryWriter(stream);

        var encodedName = Encoding.UTF8.GetBytes(name);
        WriteVariableLength(writer, 0);
        writer.Write((byte)0xFF);
        writer.Write((byte)0x03);
        WriteVariableLength(writer, encodedName.Length);
        writer.Write(encodedName);

        foreach (var note in notes)
        {
            var midi = Math.Clamp(note.Note, 0, 127);
            var velocity = Math.Clamp(note.Velocity, 1, 127);
            var start = Math.Max(0, (int)Math.Round(note.StartBeat * TicksPerQuarter));
            var end = start + Math.Max(1, (int)Math.Round(note.DurationBeats * TicksPerQuarter));
            events.Add(new ScheduledEvent(start, 1,
                [(byte)(0x90 | channel), (byte)midi, (byte)velocity]));
            events.Add(new ScheduledEvent(end, 0,
                [(byte)(0x80 | channel), (byte)midi, (byte)0]));
        }

        var cursor = 0;
        foreach (var item in events.OrderBy(item => item.Tick).ThenBy(item => item.Priority))
        {
            WriteVariableLength(writer, item.Tick - cursor);
            writer.Write(item.Bytes);
            cursor = item.Tick;
        }
        WriteEndOfTrack(writer);
        return stream.ToArray();
    }

    private static int DrumNote(string kind) => kind switch
    {
        "kick" => 36,
        "snare" =>  snareNote,
        "clap" => 39,
        "hat" => 42,
        "openhat" => 46,
        "crash" => 49,
        _ => 42
    };

    private const int snareNote = 38;

    private static void WriteVariableLength(BinaryWriter writer, int value)
    {
        value = Math.Max(0, value);
        Span<byte> buffer = stackalloc byte[4];
        var index = 3;
        buffer[index] = (byte)(value & 0x7F);
        while ((value >>= 7) > 0)
            buffer[--index] = (byte)((value & 0x7F) | 0x80);
        writer.Write(buffer[index..]);
    }

    private static void WriteEndOfTrack(BinaryWriter writer)
    {
        WriteVariableLength(writer, 0);
        writer.Write((byte)0xFF);
        writer.Write((byte)0x2F);
        writer.Write((byte)0x00);
    }

    private static void WriteBigEndian(BinaryWriter writer, int value)
    {
        writer.Write((byte)((value >> 24) & 0xFF));
        writer.Write((byte)((value >> 16) & 0xFF));
        writer.Write((byte)((value >> 8) & 0xFF));
        writer.Write((byte)(value & 0xFF));
    }

    private static void WriteBigEndianShort(BinaryWriter writer, short value)
    {
        writer.Write((byte)((value >> 8) & 0xFF));
        writer.Write((byte)(value & 0xFF));
    }
}
