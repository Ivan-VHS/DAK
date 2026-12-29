using System.Text.Json;
using Ventu.MusicEngine.Audio;
using Ventu.MusicEngine.Composition;
using Ventu.MusicEngine.Contracts;
using Ventu.MusicEngine.Core;
using Ventu.MusicEngine.Export;

namespace Ventu.MusicEngine.Engine;

public sealed class MusicGenerationEngine
{
    public const string EngineVersion = "0.1.0";

    public GenerationResult Generate(GenerationRequest request, CancellationToken cancellationToken = default)
    {
        var errors = request.Validate();
        if (errors.Count > 0)
            throw new ArgumentException(string.Join(Environment.NewLine, errors));

        cancellationToken.ThrowIfCancellationRequested();
        var conditioning = PromptConditioner.Condition(request);
        var plan = SongComposer.Compose(request, conditioning);
        cancellationToken.ThrowIfCancellationRequested();
        var rendered = TrackRenderer.Render(plan, request.Seed, request.MasterCeilingDbfs);

        var outputDirectory = Path.GetFullPath(request.OutputDirectory);
        if (File.Exists(outputDirectory))
            throw new IOException("The output path is an existing file.");
        if (Directory.Exists(outputDirectory) && Directory.EnumerateFileSystemEntries(outputDirectory).Any())
            throw new IOException("The output directory must be empty; Ventu will not overwrite an existing song.");
        var parentDirectory = Path.GetDirectoryName(outputDirectory)
            ?? throw new IOException("The output directory has no parent.");
        Directory.CreateDirectory(parentDirectory);

        var stagingDirectory = outputDirectory + ".staging-" + Guid.NewGuid().ToString("N");
        Directory.CreateDirectory(stagingDirectory);
        var warnings = new List<string>
        {
            "No pretrained neural audio weights are bundled. This run uses Ventu's deterministic local composition and DSP synthesizer.",
            "The vocal stem is a formant-based singing prototype, not a neural voice clone or natural-language singer.",
            "The technical renderer is reproducible by seed; this does not imply learned musical semantics or Suno-level perceptual quality."
        };

        try
        {
            var masterPath = Path.Combine(stagingDirectory, "master.wav");
            if (request.ExportPcm24)
                WaveWriter.WritePcm24(masterPath, rendered.MasterInterleaved, 2,
                    request.SampleRate, request.Seed);
            else
                WaveWriter.WritePcm16(masterPath, rendered.MasterInterleaved, 2,
                    request.SampleRate, request.Seed);

            var stemPaths = new List<string>();
            if (request.ExportStems)
            {
                foreach (var (name, samples) in rendered.Stems.OrderBy(pair => pair.Key, StringComparer.Ordinal))
                {
                    cancellationToken.ThrowIfCancellationRequested();
                    var path = Path.Combine(stagingDirectory, $"{name}.wav");
                    if (request.ExportPcm24)
                        WaveWriter.WritePcm24(path, samples, 1, request.SampleRate,
                            unchecked(request.Seed + name.Length * 997));
                    else
                        WaveWriter.WritePcm16(path, samples, 1, request.SampleRate,
                            unchecked(request.Seed + name.Length * 997));
                    stemPaths.Add(path);
                }
            }

            var midiPath = "";
            if (request.ExportMidi)
            {
                midiPath = Path.Combine(stagingDirectory, "arrangement.mid");
                MidiWriter.Write(midiPath, plan);
            }

            var manifestPath = Path.Combine(stagingDirectory, "generation-manifest.json");
            var manifest = new
            {
                schema = "ventu.music-generation.v1",
                engine_version = EngineVersion,
                backend = "procedural-offline",
                neural_model_status = "not_loaded",
                source = new
                {
                    prompt = request.Prompt,
                    lyrics = request.Lyrics,
                    style = conditioning.Style,
                    mood = conditioning.Mood,
                    tags = conditioning.Tags
                },
                parameters = request,
                arrangement = new
                {
                    key = plan.KeyName,
                    tempo_bpm = plan.TempoBpm,
                    bars = plan.Bars,
                    sections = plan.Sections,
                    notes = new
                    {
                        bass = plan.BassNotes.Count,
                        chords = plan.ChordNotes.Count,
                        lead = plan.LeadNotes.Count,
                        drums = plan.DrumHits.Count,
                        vocal_syllables = plan.VocalSyllables.Count
                    }
                },
                audio = new
                {
                    sample_rate = rendered.SampleRate,
                    channels = 2,
                    frames = rendered.Frames,
                    duration_seconds = rendered.DurationSeconds,
                    sample_peak = rendered.Peak,
                    master_format = request.ExportPcm24 ? "PCM24" : "PCM16",
                    stems = stemPaths.Select(Path.GetFileName).ToArray(),
                    midi = Path.GetFileName(midiPath)
                },
                reproducibility = new
                {
                    seed = request.Seed,
                    deterministic_planning = true,
                    deterministic_synthesis = true
                },
                limitations = warnings
            };

            WriteJsonAtomically(manifestPath, manifest);
            cancellationToken.ThrowIfCancellationRequested();

            if (Directory.Exists(outputDirectory))
                Directory.Delete(outputDirectory);
            Directory.Move(stagingDirectory, outputDirectory);

            return new GenerationResult
            {
                EngineVersion = EngineVersion,
                Backend = "procedural-offline",
                NeuralModelStatus = "not_loaded",
                OutputDirectory = outputDirectory,
                MasterWave = Path.Combine(outputDirectory, "master.wav"),
                MidiFile = request.ExportMidi ? Path.Combine(outputDirectory, "arrangement.mid") : "",
                StemFiles = stemPaths.Select(path =>
                    Path.Combine(outputDirectory, Path.GetFileName(path))).ToArray(),
                ManifestFile = Path.Combine(outputDirectory, "generation-manifest.json"),
                TempoBpm = plan.TempoBpm,
                Bars = plan.Bars,
                DurationSeconds = rendered.DurationSeconds,
                SampleRate = request.SampleRate,
                Seed = request.Seed,
                Sections = plan.Sections.Select(section =>
                    $"{section.Name}: {section.BarCount} bars").ToArray(),
                Warnings = warnings
            };
        }
        catch
        {
            if (Directory.Exists(stagingDirectory))
                Directory.Delete(stagingDirectory, recursive: true);
            throw;
        }
    }

    private static void WriteJsonAtomically(string path, object value)
    {
        var temporaryPath = path + ".tmp";
        var options = new JsonSerializerOptions { WriteIndented = true };
        File.WriteAllText(temporaryPath, JsonSerializer.Serialize(value, options));
        File.Move(temporaryPath, path, overwrite: true);
    }
}
