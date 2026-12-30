using Ventu.MusicEngine.Contracts;
using Ventu.MusicEngine.Core;

namespace Ventu.MusicEngine.Composition;

public static class SongComposer
{
    private static readonly int[] MinorDegrees = [0, 5, 2, 6, 0, 3, 5, 6];
    private static readonly int[] MajorDegrees = [0, 4, 5, 3, 0, 2, 4, 5];

    public static SongPlan Compose(GenerationRequest request, MusicalConditioning conditioning)
    {
        var random = new SeededRandom(request.Seed);
        var (root, isMinor, keyName) = ParseKey(request.Key);
        var bars = Math.Clamp((int)Math.Round(request.DurationSeconds * request.TempoBpm / 240.0), 4, 96);
        var sections = CreateSections(bars);
        var scale = BuildScale(root, isMinor);
        var plan = new SongPlan
        {
            TempoBpm = request.TempoBpm,
            Bars = bars,
            SampleRate = request.SampleRate,
            RootMidiNote = root,
            KeyName = keyName,
            Style = conditioning.Style,
            Mood = conditioning.Mood,
            Seed = request.Seed,
            SectionMap = new MusicalSectionMap(
                sections.Where(s => s.Name == "Intro").Sum(s => s.BarCount),
                sections.Where(s => s.Name.StartsWith("Verse", StringComparison.Ordinal)).Sum(s => s.BarCount),
                sections.Where(s => s.Name.Contains("Chorus", StringComparison.Ordinal)).Sum(s => s.BarCount),
                sections.Where(s => s.Name == "Bridge").Sum(s => s.BarCount),
                sections.Where(s => s.Name == "Outro").Sum(s => s.BarCount)),
            Sections = sections
        };

        var progression = isMinor ? MinorDegrees : MajorDegrees;
        var style = conditioning.Style.ToLowerInvariant();
        var isBoomBap = style.Contains("boom bap", StringComparison.Ordinal) ||
                        style.Contains("hip hop", StringComparison.Ordinal);
        var isDrill = style.Contains("drill", StringComparison.Ordinal);
        var isAmbient = style.Contains("ambient", StringComparison.Ordinal);
        var isHouse = style.Contains("house", StringComparison.Ordinal) ||
                      style.Contains("afro", StringComparison.Ordinal);

        for (var bar = 0; bar < bars; bar++)
        {
            var section = sections.Last(s => bar >= s.StartBar && bar < s.StartBar + s.BarCount);
            var chordIndex = (bar / 2) % progression.Length;
            var degreeIndex = progression[chordIndex];
            var chordRoot = scale[degreeIndex];
            var chordThird = scale[(degreeIndex + 2) % scale.Length] +
                             ((degreeIndex + 2) >= scale.Length ? 12 : 0);
            var chordFifth = scale[(degreeIndex + 4) % scale.Length] +
                             ((degreeIndex + 4) >= scale.Length ? 12 : 0);
            var chordSeventh = scale[(degreeIndex + 6) % scale.Length] +
                               ((degreeIndex + 6) >= scale.Length ? 12 : 0);
            var startBeat = bar * 4.0;
            var sectionEnergy = section.Energy * conditioning.Energy;

            plan.ChordNotes.Add(new MusicNoteEvent(startBeat, 3.90,
                chordRoot + 24, (int)(65 + sectionEnergy * 22), "harmony"));
            plan.ChordNotes.Add(new MusicNoteEvent(startBeat, 3.90,
                chordThird + 24, (int)(58 + sectionEnergy * 19), "harmony"));
            plan.ChordNotes.Add(new MusicNoteEvent(startBeat, 3.90,
                chordFifth + 24, (int)(54 + sectionEnergy * 20), "harmony"));
            if (conditioning.HarmonicColor > 0.62)
                plan.ChordNotes.Add(new MusicNoteEvent(startBeat, 3.90,
                    chordSeventh + 24, (int)(36 + sectionEnergy * 24), "harmony"));

            var bassRoot = chordRoot - 12;
            plan.BassNotes.Add(new MusicNoteEvent(startBeat,
                isAmbient ? 3.4 : 1.65, bassRoot, (int)(88 + sectionEnergy * 12), "bass"));
            if (conditioning.Density > 0.45 && random.Chance(0.74))
            {
                var passing = random.Chance(0.35) ? chordFifth : chordThird;
                var bassBeat = isHouse ? startBeat + 2.0 : startBeat + 2.5;
                plan.BassNotes.Add(new MusicNoteEvent(bassBeat, 0.8,
                    passing - 12, (int)(70 + sectionEnergy * 14), "bass"));
            }

            AddDrums(plan, bar, section, conditioning, random,
                isBoomBap, isDrill, isHouse, isAmbient);
            AddLead(plan, bar, section, conditioning, random, scale, root, isAmbient);
        }

        if (request.GenerateVocals && !string.IsNullOrWhiteSpace(request.Lyrics))
            AddVocals(plan, request.Lyrics, sections, scale, root, random, conditioning);

        return plan;
    }

    private static void AddDrums(
        SongPlan plan, int bar, SongSection section, MusicalConditioning conditioning,
        SeededRandom random, bool boomBap, bool drill, bool house, bool ambient)
    {
        var start = bar * 4.0;
        var energy = section.Energy * conditioning.Energy;
        if (section.Name == "Intro" && bar < 2)
        {
            if (random.Chance(0.42)) plan.DrumHits.Add(new DrumHit(start + 3.0, "hat", 45));
            return;
        }

        var kickBeats = boomBap
            ? new[] { 0.0, 2.5 }
            : drill
                ? new[] { 0.0, 1.75, 2.5, 3.5 }
                : house
                    ? new[] { 0.0, 1.0, 2.0, 3.0 }
                    : new[] { 0.0, 1.5, 2.75 };
        foreach (var beat in kickBeats)
        {
            if (random.Chance(0.72 + energy * 0.22))
                plan.DrumHits.Add(new DrumHit(start + beat, "kick",
                    (int)(82 + energy * 16)));
        }

        if (!house && !ambient)
        {
            var snareBeats = boomBap ? new[] { 1.0, 3.0 } : new[] { 2.0 };
            foreach (var beat in snareBeats)
                plan.DrumHits.Add(new DrumHit(start + beat + (boomBap ? 0.0 : 0.015),
                    "snare", (int)(78 + energy * 17)));
            if (drill && random.Chance(0.48))
                plan.DrumHits.Add(new DrumHit(start + 3.5, "snare", 52));
        }
        else if (house)
        {
            for (var beat = 0; beat < 4; beat++)
                plan.DrumHits.Add(new DrumHit(start + beat, "clap", 65));
        }

        var hatStep = boomBap ? 0.5 : 0.25;
        for (double beat = 0; beat < 4.0; beat += hatStep)
        {
            var probability = beat % 1.0 == 0.0 ? 0.98 : conditioning.Density;
            if (random.Chance(probability))
            {
                var velocity = beat % 1.0 == 0.0 ? 62 : random.NextInt(26) + 28;
                var swungBeat = beat;
                if (Math.Abs((beat % 1.0) - 0.5) < 0.001)
                    swungBeat += (conditioning.Swing - 0.5) * 0.25;
                plan.DrumHits.Add(new DrumHit(start + swungBeat, "hat", velocity));
            }
        }

        if (!ambient && random.Chance(0.32 + energy * 0.40))
            plan.DrumHits.Add(new DrumHit(start + 3.75, "openhat", 49));
        if (section.Name.Contains("Chorus", StringComparison.Ordinal) && bar % 4 == 3)
            plan.DrumHits.Add(new DrumHit(start + 3.5, "crash", 76));
    }

    private static void AddLead(
        SongPlan plan, int bar, SongSection section, MusicalConditioning conditioning,
        SeededRandom random, int[] scale, int root, bool ambient)
    {
        if (section.Name == "Intro" && bar % 2 == 0) return;
        var density = ambient ? 0.12 : conditioning.Density;
        var isBoomBap = conditioning.Style.Contains("boom bap", StringComparison.OrdinalIgnoreCase) ||
                        conditioning.Style.Contains("hip hop", StringComparison.OrdinalIgnoreCase);
        var step = isBoomBap ? 0.5 : 0.25;
        var start = bar * 4.0;
        for (double beat = step; beat < 4.0; beat += step)
        {
            if (!random.Chance(density * (section.Energy > 0.75 ? 0.84 : 0.58)))
                continue;
            var octave = random.Chance(0.16) ? 79 : 72;
            var scaleNote = scale[random.NextInt(scale.Length)];
            var note = octave + scaleNote - root;
            var duration = random.Chance(0.25) ? 0.25 : 0.45;
            var performedBeat = beat;
            if (Math.Abs((beat % 1.0) - 0.5) < 0.001)
                performedBeat += (conditioning.Swing - 0.5) * 0.25;
            plan.LeadNotes.Add(new MusicNoteEvent(start + performedBeat, duration, note,
                random.NextInt(24) + 54, "lead"));
        }
    }

    private static void AddVocals(
        SongPlan plan, string lyrics, IReadOnlyList<SongSection> sections,
        int[] scale, int root, SeededRandom random, MusicalConditioning conditioning)
    {
        var syllables = LyricsToSyllables(lyrics);
        if (syllables.Count == 0) return;

        var targetSections = sections.Where(section =>
            section.Name.StartsWith("Verse", StringComparison.Ordinal) ||
            section.Name.Contains("Chorus", StringComparison.Ordinal)).ToArray();
        if (targetSections.Length == 0) targetSections = sections.ToArray();

        var cursor = 0;
        foreach (var section in targetSections)
        {
            var availableBeats = section.BarCount * 4.0;
            var syllableCount = Math.Min(syllables.Count - cursor,
                Math.Max(1, (int)(availableBeats * (section.Name.Contains("Chorus", StringComparison.Ordinal) ? 0.55 : 0.42))));
            if (syllableCount <= 0) break;
            var beatSpacing = availableBeats / syllableCount;
            for (var index = 0; index < syllableCount; index++)
            {
                var syllable = syllables[cursor++];
                var beat = section.StartBar * 4.0 + index * beatSpacing;
                var scaleNote = scale[random.NextInt(scale.Length)];
                var pitch = 60 + scaleNote - root + (section.Name.Contains("Chorus", StringComparison.Ordinal) ? 12 : 0);
                var length = Math.Clamp(beatSpacing * 0.78, 0.18, 1.25);
                var velocity = (int)(58 + conditioning.VocalIntensity * 28 + random.NextInt(12));
                plan.VocalSyllables.Add(new LyricSyllable(
                    beat, length, pitch, Math.Clamp(velocity, 1, 127), syllable.Text, syllable.Vowel));
            }
            if (cursor >= syllables.Count) break;
        }

        // A small, deterministic pickup echoes the final lyric phrase in the final chorus.
        var finalChorus = sections.LastOrDefault(section =>
            section.Name.Contains("Final Chorus", StringComparison.Ordinal));
        if (finalChorus is not null && plan.VocalSyllables.Count > 2)
        {
            var phrase = plan.VocalSyllables.TakeLast(Math.Min(4, plan.VocalSyllables.Count)).ToArray();
            for (var i = 0; i < phrase.Length; i++)
            {
                var source = phrase[i];
                var beat = finalChorus.StartBar * 4.0 + finalChorus.BarCount * 4.0 - phrase.Length * 0.5 + i * 0.5;
                plan.VocalSyllables.Add(source with { StartBeat = beat, DurationBeats = 0.42,
                    MidiNote = source.MidiNote + (i % 2 == 0 ? 0 : 2), Velocity = Math.Min(127, source.Velocity + 5) });
            }
        }
    }

    private static List<(string Text, char Vowel)> LyricsToSyllables(string lyrics)
    {
        var result = new List<(string Text, char Vowel)>();
        var words = System.Text.RegularExpressions.Regex.Matches(lyrics.ToLowerInvariant(), @"[\p{L}\p{N}']+");
        const string vowels = "aeiouyаеёиоуыэюя";
        foreach (System.Text.RegularExpressions.Match wordMatch in words)
        {
            var word = wordMatch.Value;
            var chunks = new List<string>();
            var current = "";
            for (var i = 0; i < word.Length; i++)
            {
                current += word[i];
                var isVowel = vowels.Contains(word[i]);
                var nextIsVowel = i + 1 < word.Length && vowels.Contains(word[i + 1]);
                if (isVowel && !nextIsVowel && current.Length > 1)
                {
                    chunks.Add(current);
                    current = "";
                }
                else if (current.Length >= 5)
                {
                    chunks.Add(current);
                    current = "";
                }
            }
            if (current.Length > 0) chunks.Add(current);
            if (chunks.Count == 0) chunks.Add(word);
            foreach (var chunk in chunks)
            {
                var vowel = chunk.LastOrDefault(character => vowels.Contains(character));
                result.Add((chunk, vowel == default ? 'a' : vowel));
            }
        }
        return result;
    }

    private static IReadOnlyList<SongSection> CreateSections(int bars)
    {
        var names = new[] { "Intro", "Verse 1", "Pre-Chorus", "Chorus",
            "Verse 2", "Bridge", "Final Chorus", "Outro" }.Take(Math.Min(8, bars)).ToArray();
        var weights = new[] { 0.08, 0.19, 0.10, 0.18, 0.17, 0.10, 0.13, 0.05 }
            .Take(names.Length).ToArray();
        var remaining = bars - names.Length;
        var allocations = weights.Select(weight => 1 + (int)Math.Floor(weight * remaining)).ToArray();
        var assigned = allocations.Sum();
        var fractions = weights.Select((weight, index) =>
            (Index: index, Fraction: weight * remaining - Math.Floor(weight * remaining)))
            .OrderByDescending(item => item.Fraction).ToArray();
        for (var index = 0; index < bars - assigned; index++)
            allocations[fractions[index % fractions.Length].Index]++;

        var sections = new List<SongSection>();
        var cursor = 0;
        for (var index = 0; index < names.Length; index++)
        {
            var energy = names[index] switch
            {
                "Intro" => 0.38,
                "Bridge" => 0.56,
                "Outro" => 0.28,
                _ when names[index].Contains("Chorus", StringComparison.Ordinal) => 1.0,
                "Pre-Chorus" => 0.78,
                _ => 0.72
            };
            sections.Add(new SongSection(names[index], cursor, allocations[index], energy));
            cursor += allocations[index];
        }
        return sections;
    }

    private static int[] BuildScale(int root, bool minor)
    {
        int[] intervals = minor ? [0, 2, 3, 5, 7, 8, 10] : [0, 2, 4, 5, 7, 9, 11];
        return intervals.Select(interval => interval + root).ToArray();
    }

    private static (int Root, bool Minor, string Name) ParseKey(string key)
    {
        var normalized = key.Trim().ToLowerInvariant();
        var names = new Dictionary<string, int>(StringComparer.Ordinal)
        {
            ["c"] = 0, ["c#"] = 1, ["db"] = 1, ["d"] = 2, ["d#"] = 3,
            ["eb"] = 3, ["e"] = 4, ["f"] = 5, ["f#"] = 6, ["gb"] = 6,
            ["g"] = 7, ["g#"] = 8, ["ab"] = 8, ["a"] = 9, ["a#"] = 10,
            ["bb"] = 10, ["b"] = 11
        };
        var first = normalized.Split(' ', StringSplitOptions.RemoveEmptyEntries).FirstOrDefault() ?? "d";
        var pitchName = first.Length >= 2 && (first[1] == '#' || first[1] == 'b')
            ? first[..2] : first[..1];
        if (!names.TryGetValue(pitchName, out var semitone))
            throw new ArgumentException($"Unsupported musical key '{key}'.");
        var isMinor = normalized.Contains("minor", StringComparison.Ordinal) ||
                      normalized.EndsWith("m", StringComparison.Ordinal) ||
                      !normalized.Contains("major", StringComparison.Ordinal) &&
                      !normalized.Contains("maj", StringComparison.Ordinal);
        var midiRoot = 50 + semitone; // D4 is the default melodic register.
        return (midiRoot, isMinor, $"{pitchName.ToUpperInvariant()} {(isMinor ? "minor" : "major")}");
    }
}
