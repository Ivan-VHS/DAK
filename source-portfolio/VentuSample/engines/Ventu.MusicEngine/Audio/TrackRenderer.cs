using Ventu.MusicEngine.Composition;
using Ventu.MusicEngine.Core;

namespace Ventu.MusicEngine.Audio;

public sealed class RenderedSong
{
    public required int SampleRate { get; init; }
    public required int Frames { get; init; }
    public required IReadOnlyDictionary<string, float[]> Stems { get; init; }
    public required float[] MasterInterleaved { get; init; }
    public required double Peak { get; init; }
    public double DurationSeconds => (double)Frames / SampleRate;
}

public static class TrackRenderer
{
    private const double Tau = Math.PI * 2.0;

    public static RenderedSong Render(SongPlan plan, int seed, double ceilingDbfs)
    {
        var framesPerBeat = plan.SampleRate * 60.0 / plan.TempoBpm;
        var frames = checked((int)Math.Ceiling(plan.TotalBeats * framesPerBeat));
        var stems = new Dictionary<string, float[]>(StringComparer.Ordinal)
        {
            ["drums"] = new float[frames],
            ["bass"] = new float[frames],
            ["harmony"] = new float[frames],
            ["lead"] = new float[frames]
        };
        if (plan.VocalSyllables.Count > 0)
            stems["vocals"] = new float[frames];

        var noise = new SeededRandom(seed ^ 0x51A7);
        RenderDrums(stems["drums"], plan, framesPerBeat, noise);
        RenderNotes(stems["bass"], plan.BassNotes, plan.SampleRate, framesPerBeat, "bass");
        RenderNotes(stems["harmony"], plan.ChordNotes, plan.SampleRate, framesPerBeat, "harmony");
        RenderNotes(stems["lead"], plan.LeadNotes, plan.SampleRate, framesPerBeat, "lead");
        if (stems.TryGetValue("vocals", out var vocalStem))
            RenderVocals(vocalStem, plan, framesPerBeat, noise);

        var master = Mix(stems, plan.SampleRate, frames, ceilingDbfs);
        var peak = 0.0;
        foreach (var sample in master)
            peak = Math.Max(peak, Math.Abs((double)sample));

        return new RenderedSong
        {
            SampleRate = plan.SampleRate,
            Frames = frames,
            Stems = stems,
            MasterInterleaved = master,
            Peak = peak
        };
    }

    private static void RenderDrums(float[] output, SongPlan plan,
        double framesPerBeat, SeededRandom random)
    {
        foreach (var hit in plan.DrumHits)
        {
            var start = (int)Math.Round(hit.StartBeat * framesPerBeat);
            if ((uint)start >= (uint)output.Length) continue;
            var amplitude = hit.Velocity / 127.0 * 0.82;
            var lengthSeconds = hit.Kind switch
            {
                "kick" => 0.52,
                "snare" or "clap" => 0.34,
                "crash" => 0.95,
                "openhat" => 0.32,
                _ => 0.13
            };
            var length = Math.Min(output.Length - start,
                Math.Max(1, (int)(lengthSeconds * plan.SampleRate)));
            var phase = 0.0;
            var previousNoise = 0.0;
            for (var index = 0; index < length; index++)
            {
                var time = (double)index / plan.SampleRate;
                var value = hit.Kind switch
                {
                    "kick" => KickSample(time, ref phase, random, plan.SampleRate),
                    "snare" => SnareSample(time, random, ref previousNoise),
                    "clap" => ClapSample(time, random),
                    "crash" => HatSample(time, random, true),
                    "openhat" => HatSample(time, random, false) * 0.72,
                    _ => HatSample(time, random, false) * 0.55
                };
                output[start + index] += (float)(value * amplitude);
            }
        }
    }

    private static double KickSample(double time, ref double phase, SeededRandom random, int sampleRate)
    {
        var frequency = 42.0 + 112.0 * Math.Exp(-time * 24.0);
        phase += Tau * frequency / sampleRate;
        var body = Math.Sin(phase) * Math.Exp(-time * 8.6);
        var click = time < 0.012 ? (random.NextDouble() * 2.0 - 1.0) *
                    (1.0 - time / 0.012) * 0.18 : 0.0;
        return body * 0.92 + click;
    }

    private static double SnareSample(double time, SeededRandom random, ref double previousNoise)
    {
        var noise = random.NextDouble() * 2.0 - 1.0;
        var highPassed = noise - previousNoise * 0.72;
        previousNoise = noise;
        var body = Math.Sin(Tau * 185.0 * time) * Math.Exp(-time * 17.0) * 0.34;
        return highPassed * Math.Exp(-time * 20.0) * 0.64 + body;
    }

    private static double ClapSample(double time, SeededRandom random)
    {
        var burst = Math.Sin(Tau * 1400.0 * time) * 0.08;
        var noise = random.NextDouble() * 2.0 - 1.0;
        var envelope = Math.Exp(-time * 18.0);
        var flam = Math.Exp(-Math.Pow((time - 0.028) * 190.0, 2.0));
        return (noise * 0.55 + burst) * envelope * (0.65 + flam);
    }

    private static double HatSample(double time, SeededRandom random, bool longDecay)
    {
        var noise = random.NextDouble() * 2.0 - 1.0;
        var decay = longDecay ? 5.4 : 28.0;
        var envelope = Math.Exp(-time * decay);
        var shimmer = Math.Sin(Tau * 7800.0 * time) * 0.16;
        return (noise * 0.77 + shimmer) * envelope;
    }

    private static void RenderNotes(float[] output, IReadOnlyList<MusicNoteEvent> notes,
        int sampleRate, double framesPerBeat, string voice)
    {
        foreach (var note in notes)
        {
            var start = (int)Math.Round(note.StartBeat * framesPerBeat);
            if ((uint)start >= (uint)output.Length) continue;
            var duration = Math.Max(0.06, note.DurationBeats * framesPerBeat / sampleRate);
            var length = Math.Min(output.Length - start, (int)(duration * sampleRate));
            var frequency = 440.0 * Math.Pow(2.0, (note.MidiNote - 69) / 12.0);
            var velocity = note.Velocity / 127.0;
            var phaseA = 0.0;
            var phaseB = 0.0;
            var phaseC = 0.0;
            for (var index = 0; index < length; index++)
            {
                var time = (double)index / sampleRate;
                var envelope = Envelope(time, duration, voice);
                var modulation = 1.0 + 0.0018 * Math.Sin(Tau * 0.31 * time);
                var value = voice switch
                {
                    "bass" => BassWave(frequency, time, sampleRate, ref phaseA, ref phaseB),
                    "harmony" => PadWave(frequency, time, sampleRate,
                        ref phaseA, ref phaseB, ref phaseC),
                    _ => PluckWave(frequency, time, sampleRate,
                        ref phaseA, ref phaseB, ref phaseC)
                };
                output[start + index] += (float)(value * envelope * velocity *
                    modulation * (voice == "harmony" ? 0.17 : 0.42));
            }
        }
    }

    private static double Envelope(double time, double duration, string voice)
    {
        var attack = voice switch { "harmony" => 0.075, "bass" => 0.012, _ => 0.004 };
        var release = voice switch { "harmony" => 0.26, "bass" => 0.12, _ => 0.16 };
        var attackGain = Math.Min(1.0, time / attack);
        var releaseStart = Math.Max(0.0, duration - release);
        var releaseGain = time > releaseStart
            ? Math.Clamp((duration - time) / release, 0.0, 1.0) : 1.0;
        return attackGain * releaseGain;
    }

    private static double BassWave(double frequency, double time, int sampleRate,
        ref double phaseA, ref double phaseB)
    {
        phaseA += Tau * frequency / sampleRate;
        phaseB += Tau * frequency * 2.003 / sampleRate;
        var fundamental = Math.Sin(phaseA);
        var harmonic = Math.Sin(phaseB) * 0.21;
        return Math.Tanh((fundamental + harmonic) * 1.28);
    }

    private static double PadWave(double frequency, double time, int sampleRate,
        ref double phaseA, ref double phaseB, ref double phaseC)
    {
        phaseA += Tau * frequency / sampleRate;
        phaseB += Tau * frequency * 1.003 / sampleRate;
        phaseC += Tau * frequency * 0.997 / sampleRate;
        var slowMotion = 0.92 + 0.08 * Math.Sin(Tau * 0.17 * time);
        return (Math.Sin(phaseA) * 0.52 +
                Math.Sin(phaseB) * 0.25 +
                Math.Sin(phaseC) * 0.23) * slowMotion;
    }

    private static double PluckWave(double frequency, double time, int sampleRate,
        ref double phaseA, ref double phaseB, ref double phaseC)
    {
        phaseA += Tau * frequency / sampleRate;
        phaseB += Tau * frequency * 2.01 / sampleRate;
        phaseC += Tau * frequency * 3.98 / sampleRate;
        return Math.Sin(phaseA) * 0.68 + Math.Sin(phaseB) * 0.22 +
               Math.Sin(phaseC) * 0.10;
    }

    private static void RenderVocals(float[] output, SongPlan plan,
        double framesPerBeat, SeededRandom random)
    {
        foreach (var syllable in plan.VocalSyllables)
        {
            var start = (int)Math.Round(syllable.StartBeat * framesPerBeat);
            if ((uint)start >= (uint)output.Length) continue;
            var duration = Math.Max(0.12, syllable.DurationBeats * framesPerBeat /
                                    plan.SampleRate);
            var length = Math.Min(output.Length - start, (int)(duration * plan.SampleRate));
            var frequency = 440.0 * Math.Pow(2.0, (syllable.MidiNote - 69) / 12.0);
            var (f1, f2, f3) = Formants(syllable.Vowel);
            var amplitude = syllable.Velocity / 127.0 * 0.40;

            for (var index = 0; index < length; index++)
            {
                var time = (double)index / plan.SampleRate;
                var attack = Math.Min(1.0, time / 0.035);
                var release = Math.Clamp((duration - time) / 0.10, 0.0, 1.0);
                var breath = time < 0.035
                    ? (random.NextDouble() * 2.0 - 1.0) * (1.0 - time / 0.035) * 0.11
                    : 0.0;
                var harmonic = 0.0;
                var maxHarmonics = Math.Min(28, (int)(plan.SampleRate / (2.0 * frequency)));
                for (var partial = 1; partial <= maxHarmonics; partial++)
                {
                    var partialFrequency = frequency * partial;
                    var spectralWeight =
                        Gaussian(partialFrequency, f1, 125.0) * 1.0 +
                        Gaussian(partialFrequency, f2, 210.0) * 0.72 +
                        Gaussian(partialFrequency, f3, 310.0) * 0.32;
                    harmonic += Math.Sin(Tau * partialFrequency * time) *
                                spectralWeight / Math.Pow(partial, 0.72);
                }
                output[start + index] += (float)((harmonic * 0.42 + breath) *
                    attack * release * amplitude);
            }
        }
    }

    private static double Gaussian(double frequency, double center, double width)
    {
        var distance = (frequency - center) / width;
        return Math.Exp(-0.5 * distance * distance);
    }

    private static (double F1, double F2, double F3) Formants(char vowel) => char.ToLowerInvariant(vowel) switch
    {
        'e' or 'е' or 'э' => (530, 1840, 2480),
        'i' or 'и' or 'ы' => (300, 2200, 2960),
        'o' or 'о' => (570, 840, 2410),
        'u' or 'у' => (440, 1020, 2240),
        'a' or 'а' => (730, 1090, 2440),
        'я' => (650, 1650, 2500),
        'ю' => (420, 1100, 2200),
        _ => (700, 1200, 2600)
    };

    private static float[] Mix(
        IReadOnlyDictionary<string, float[]> stems, int sampleRate, int frames,
        double ceilingDbfs)
    {
        var left = new float[frames];
        var right = new float[frames];
        var roomSend = new float[frames];
        var gains = new Dictionary<string, double>(StringComparer.Ordinal)
        {
            ["drums"] = 0.82,
            ["bass"] = 0.75,
            ["harmony"] = 0.48,
            ["lead"] = 0.38,
            ["vocals"] = 0.72
        };
        var pans = new Dictionary<string, double>(StringComparer.Ordinal)
        {
            ["drums"] = 0.0,
            ["bass"] = 0.0,
            ["harmony"] = -0.12,
            ["lead"] = 0.16,
            ["vocals"] = 0.0
        };

        foreach (var (name, stem) in stems)
        {
            var gain = gains.GetValueOrDefault(name, 0.4);
            var pan = pans.GetValueOrDefault(name, 0.0);
            var leftGain = Math.Sqrt((1.0 - pan) * 0.5) * 1.4142;
            var rightGain = Math.Sqrt((1.0 + pan) * 0.5) * 1.4142;
            for (var frame = 0; frame < frames; frame++)
            {
                var sample = stem[frame] * gain;
                left[frame] += (float)(sample * leftGain);
                right[frame] += (float)(sample * rightGain);
                if (name is "harmony" or "lead" or "vocals")
                    roomSend[frame] += (float)(sample * 0.18);
            }
        }

        var delayFrames = Math.Max(1, (int)(sampleRate * 0.173));
        var delayLine = new float[delayFrames];
        for (var frame = 0; frame < frames; frame++)
        {
            var delayed = delayLine[frame % delayFrames];
            delayLine[frame % delayFrames] = roomSend[frame] + delayed * 0.22f;
            left[frame] += delayed * 0.15f;
            right[frame] += delayed * 0.13f;
        }

        var peak = 0.0;
        for (var frame = 0; frame < frames; frame++)
            peak = Math.Max(peak, Math.Max(Math.Abs(left[frame]), Math.Abs(right[frame])));
        if (peak < 1.0e-9) throw new InvalidOperationException("The composition rendered silence.");

        var ceiling = Math.Pow(10.0, ceilingDbfs / 20.0);
        var gainToCeiling = Math.Min(4.0, ceiling / peak);
        var result = new float[frames * 2];
        for (var frame = 0; frame < frames; frame++)
        {
            var l = left[frame] * gainToCeiling;
            var r = right[frame] * gainToCeiling;
            result[frame * 2] = (float)Math.Tanh(l * 1.04) ;
            result[frame * 2 + 1] = (float)Math.Tanh(r * 1.04);
        }
        return result;
    }
}
