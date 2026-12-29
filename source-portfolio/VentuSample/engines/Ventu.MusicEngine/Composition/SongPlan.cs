using Ventu.MusicEngine.Core;

namespace Ventu.MusicEngine.Composition;

public sealed record SongSection(string Name, int StartBar, int BarCount, double Energy);

public sealed record MusicNoteEvent(
    double StartBeat,
    double DurationBeats,
    int MidiNote,
    int Velocity,
    string Track);

public sealed record DrumHit(double StartBeat, string Kind, int Velocity);

public sealed record LyricSyllable(
    double StartBeat,
    double DurationBeats,
    int MidiNote,
    int Velocity,
    string Text,
    char Vowel);

public sealed class SongPlan
{
    public required int TempoBpm { get; init; }
    public required int Bars { get; init; }
    public required int SampleRate { get; init; }
    public required int RootMidiNote { get; init; }
    public required string KeyName { get; init; }
    public required string Style { get; init; }
    public required string Mood { get; init; }
    public required int Seed { get; init; }
    public required MusicalSectionMap SectionMap { get; init; }
    public required IReadOnlyList<SongSection> Sections { get; init; }
    public List<MusicNoteEvent> BassNotes { get; } = [];
    public List<MusicNoteEvent> ChordNotes { get; } = [];
    public List<MusicNoteEvent> LeadNotes { get; } = [];
    public List<DrumHit> DrumHits { get; } = [];
    public List<LyricSyllable> VocalSyllables { get; } = [];
    public double TotalBeats => Bars * 4.0;
}

public sealed record MusicalSectionMap(
    int IntroBars,
    int VerseBars,
    int ChorusBars,
    int BridgeBars,
    int OutroBars);
