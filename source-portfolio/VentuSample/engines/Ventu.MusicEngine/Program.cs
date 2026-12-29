using System.Text.Json;
using Ventu.MusicEngine.Contracts;
using Ventu.MusicEngine.Engine;

namespace Ventu.MusicEngine;

internal static class Program
{
    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        PropertyNameCaseInsensitive = true,
        WriteIndented = true
    };

    public static int Main(string[] args)
    {
        if (args.Length == 0 || args.Contains("--help", StringComparer.Ordinal))
        {
            PrintUsage();
            return 0;
        }

        var requestIndex = Array.IndexOf(args, "--request");
        if (requestIndex < 0 || requestIndex + 1 >= args.Length)
        {
            Console.Error.WriteLine("VNT-E0001: expected --request <json-file>.");
            return 2;
        }

        var requestPath = Path.GetFullPath(args[requestIndex + 1]);
        if (!File.Exists(requestPath))
        {
            Console.Error.WriteLine($"VNT-E0002: request file does not exist: {requestPath}");
            return 2;
        }

        try
        {
            using var input = File.OpenRead(requestPath);
            var request = JsonSerializer.Deserialize<GenerationRequest>(input, JsonOptions);
            if (request is null)
            {
                Console.Error.WriteLine("VNT-E0003: request JSON is empty or invalid.");
                return 2;
            }

            var result = new MusicGenerationEngine().Generate(request);
            Console.WriteLine(JsonSerializer.Serialize(result, JsonOptions));
            return 0;
        }
        catch (JsonException exception)
        {
            Console.Error.WriteLine($"VNT-E0004: invalid request JSON: {exception.Message}");
            return 2;
        }
        catch (ArgumentException exception)
        {
            Console.Error.WriteLine($"VNT-E0005: invalid generation request: {exception.Message}");
            return 2;
        }
        catch (OperationCanceledException)
        {
            Console.Error.WriteLine("VNT-E0006: generation was cancelled.");
            return 130;
        }
        catch (Exception exception)
        {
            Console.Error.WriteLine($"VNT-E0099: generation failed: {exception.Message}");
            return 1;
        }
    }

    private static void PrintUsage()
    {
        Console.WriteLine("""
            Ventu Music Engine — offline full-track composition and rendering

            Usage:
              Ventu.MusicEngine --request <request.json>

            The request contains Prompt, Lyrics, Style, Mood, Key, TempoBpm,
            DurationSeconds, SampleRate, Seed, GenerateVocals, ExportStems,
            ExportMidi, ExportPcm24, OutputDirectory and MasterCeilingDbfs.

            The current backend is deterministic procedural composition and DSP.
            No pretrained neural model weights are bundled or implied.
            """);
    }
}
