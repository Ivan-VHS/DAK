using System.Globalization;
using System.Text;

namespace Ventu.InstrumentForge;

internal static class Program
{
    private static readonly Archetype[] Archetypes =
    [
        new("felt-piano", "Felt Piano", "keyboard", 18, 0.00035, 0.92, 7.0, 1850, 0.16, 520,
            0.22, 0.009, 0.88, 0.004, 0.5, 5.1, 0.7, 2.2, 0.22),
        new("velvet-rhodes", "Velvet Rhodes", "keyboard", 16, 0.0011, 1.06, 3.2, 1120, 0.34, 430,
            0.12, 0.016, 0.68, 0.003, 1.2, 5.2, 1.8, 5.0, 0.38),
        new("glass-celesta", "Glass Celesta", "bell", 24, 0.014, 0.66, 0.55, 3450, 0.025, 1750,
            0.62, 0.021, 0.76, 0.001, 2.0, 4.8, 1.1, 2.2, 0.72),
        new("ember-pluck", "Ember Pluck", "pluck", 20, 0.0024, 1.28, 0.9, 940, 0.07, 620,
            0.44, 0.025, 0.52, 0.004, 1.8, 5.7, 2.0, 4.2, 0.34),
        new("bowed-halo", "Bowed Halo", "bowed", 22, 0.0048, 0.98, 92, 2650, 0.74, 1250,
            0.09, 0.028, 0.91, 0.018, 9.5, 5.25, 4.2, 8.0, 0.72),
        new("brass-bloom", "Brass Bloom", "brass", 18, 0.0018, 0.62, 18, 780, 0.68, 540,
            0.16, 0.019, 0.48, 0.022, 4.2, 4.7, 2.8, 6.0, 0.52),
        new("air-choir", "Air Choir", "voice", 20, 0.0039, 1.42, 185, 3100, 0.84, 1900,
            0.035, 0.092, 0.64, 0.18, 8.0, 5.45, 4.5, 7.5, 0.88),
        new("warm-organ", "Warm Organ", "organ", 16, 0.0002, 0.48, 2.5, 860, 0.93, 390,
            0.045, 0.002, 0.31, 0.001, 0.45, 5.0, 0.55, 1.5, 0.28),
        new("wooden-mallet", "Wooden Mallet", "mallet", 16, 0.0065, 1.34, 0.7, 1480, 0.035, 870,
            0.39, 0.036, 0.82, 0.002, 0.8, 6.1, 1.1, 2.8, 0.44),
        new("fretless-bass", "Fretless Bass", "bass", 12, 0.0028, 1.18, 5.5, 1460, 0.52, 590,
            0.15, 0.014, 0.73, 0.008, 2.1, 4.6, 2.7, 4.8, 0.16)
    ];

    public static int Main(string[] args)
    {
        try
        {
            if (args.Length == 1 && args[0] == "--self-test")
            {
                RunSelfTest();
                Console.WriteLine("Ventu Instrument Forge self-test passed.");
                return 0;
            }

            if (args.Length == 1 && args[0] is "--help" or "-h")
            {
                PrintHelp();
                return 0;
            }

            string? output = ReadOption(args, "--out");
            int count = ReadIntOption(args, "--count", 12, 1, 128);
            int seed = ReadIntOption(args, "--seed", 20261221, int.MinValue, int.MaxValue);

            if (string.IsNullOrWhiteSpace(output))
            {
                PrintHelp();
                return 2;
            }

            GenerateBank(Path.GetFullPath(output), count, seed);
            Console.WriteLine($"Generated {count} deterministic Ventu instrument recipes in: {Path.GetFullPath(output)}");
            return 0;
        }
        catch (ArgumentException error)
        {
            Console.Error.WriteLine($"Invalid arguments: {error.Message}");
            return 2;
        }
        catch (IOException error)
        {
            Console.Error.WriteLine($"Instrument generation failed: {error.Message}");
            return 1;
        }
        catch (UnauthorizedAccessException error)
        {
            Console.Error.WriteLine($"Instrument generation failed: {error.Message}");
            return 1;
        }
    }

    private static void GenerateBank(string outputDirectory, int count, int seed)
    {
        Directory.CreateDirectory(outputDirectory);

        var random = new StableRandom(unchecked((ulong)(uint)seed) ^ 0xD1B54A32D192ED03UL);
        for (int index = 0; index < count; index++)
        {
            Archetype archetype = Archetypes[index % Archetypes.Length];
            InstrumentRecipe recipe = CreateRecipe(archetype, index + 1, random);
            string destination = Path.Combine(outputDirectory, recipe.Id + ".vti");
            WriteAtomically(destination, Serialize(recipe));
        }
    }

    private static InstrumentRecipe CreateRecipe(Archetype baseRecipe, int sequence, StableRandom random)
    {
        double Scale(double value, double amount, double minimum, double maximum) =>
            Math.Clamp(value * (1.0 + random.Range(-amount, amount)), minimum, maximum);

        double Offset(double value, double amount, double minimum, double maximum) =>
            Math.Clamp(value + random.Range(-amount, amount), minimum, maximum);

        return new InstrumentRecipe(
            $"{baseRecipe.Slug}-{sequence:000}",
            $"{baseRecipe.Name} {sequence:00}",
            baseRecipe.Family,
            baseRecipe.Partials,
            Scale(baseRecipe.Inharmonicity, 0.12, 0.0, 0.03),
            Scale(baseRecipe.SpectralTilt, 0.06, 0.2, 2.2),
            Scale(baseRecipe.AttackMs, 0.10, 0.2, 300.0),
            Scale(baseRecipe.DecayMs, 0.12, 20.0, 8000.0),
            Offset(baseRecipe.Sustain, 0.035, 0.0, 1.0),
            Scale(baseRecipe.ReleaseMs, 0.12, 10.0, 8000.0),
            Scale(baseRecipe.Transient, 0.12, 0.0, 0.9),
            Scale(baseRecipe.Noise, 0.16, 0.0, 0.3),
            Offset(baseRecipe.Body, 0.06, 0.0, 1.0),
            Scale(baseRecipe.Breath, 0.15, 0.0, 0.3),
            Scale(baseRecipe.VibratoCents, 0.10, 0.0, 40.0),
            Offset(baseRecipe.VibratoHz, 0.20, 0.1, 12.0),
            Scale(baseRecipe.DriftCents, 0.18, 0.0, 18.0),
            Scale(baseRecipe.DetuneCents, 0.15, 0.0, 24.0),
            Offset(baseRecipe.StereoSpread, 0.06, 0.0, 1.0));
    }

    private static string Serialize(InstrumentRecipe recipe)
    {
        var text = new StringBuilder(512);
        text.AppendLine("VENTU_INSTRUMENT_V1");
        text.Append("id=").AppendLine(recipe.Id);
        text.Append("name=").AppendLine(recipe.Name);
        text.Append("family=").AppendLine(recipe.Family);
        text.Append("partials=").AppendLine(recipe.Partials.ToString(CultureInfo.InvariantCulture));
        text.Append("inharmonicity=").AppendLine(Format(recipe.Inharmonicity));
        text.Append("spectral_tilt=").AppendLine(Format(recipe.SpectralTilt));
        text.Append("attack_ms=").AppendLine(Format(recipe.AttackMs));
        text.Append("decay_ms=").AppendLine(Format(recipe.DecayMs));
        text.Append("sustain=").AppendLine(Format(recipe.Sustain));
        text.Append("release_ms=").AppendLine(Format(recipe.ReleaseMs));
        text.Append("transient=").AppendLine(Format(recipe.Transient));
        text.Append("noise=").AppendLine(Format(recipe.Noise));
        text.Append("body=").AppendLine(Format(recipe.Body));
        text.Append("breath=").AppendLine(Format(recipe.Breath));
        text.Append("vibrato_cents=").AppendLine(Format(recipe.VibratoCents));
        text.Append("vibrato_hz=").AppendLine(Format(recipe.VibratoHz));
        text.Append("drift_cents=").AppendLine(Format(recipe.DriftCents));
        text.Append("detune_cents=").AppendLine(Format(recipe.DetuneCents));
        text.Append("stereo_spread=").AppendLine(Format(recipe.StereoSpread));
        return text.ToString();
    }

    private static void WriteAtomically(string destination, string content)
    {
        string temporary = Path.Combine(Path.GetDirectoryName(destination)!, $".{Path.GetFileName(destination)}.{Guid.NewGuid():N}.tmp");
        try
        {
            byte[] bytes = new UTF8Encoding(encoderShouldEmitUTF8Identifier: false).GetBytes(content);
            using (var stream = new FileStream(temporary, FileMode.CreateNew, FileAccess.Write, FileShare.None,
                                               4096, FileOptions.WriteThrough))
            {
                stream.Write(bytes);
                stream.Flush(flushToDisk: true);
            }

            // Never overwrite an existing recipe. A repeated run must be explicit and reviewable.
            File.Move(temporary, destination, overwrite: false);
        }
        finally
        {
            if (File.Exists(temporary))
                File.Delete(temporary);
        }
    }

    private static string? ReadOption(string[] args, string name)
    {
        int index = Array.IndexOf(args, name);
        if (index < 0)
            return null;
        if (index + 1 >= args.Length || args[index + 1].StartsWith("--", StringComparison.Ordinal))
            throw new ArgumentException($"{name} requires a value.");
        return args[index + 1];
    }

    private static int ReadIntOption(string[] args, string name, int fallback, int minimum, int maximum)
    {
        string? raw = ReadOption(args, name);
        if (raw is null)
            return fallback;
        if (!int.TryParse(raw, NumberStyles.Integer, CultureInfo.InvariantCulture, out int value)
            || value < minimum || value > maximum)
            throw new ArgumentException($"{name} must be between {minimum} and {maximum}.");
        return value;
    }

    private static string Format(double value) => value.ToString("0.######", CultureInfo.InvariantCulture);

    private static void RunSelfTest()
    {
        var firstRandom = new StableRandom(0x123456789ABCDEF0UL);
        var secondRandom = new StableRandom(0x123456789ABCDEF0UL);
        string first = Serialize(CreateRecipe(Archetypes[0], 1, firstRandom));
        string second = Serialize(CreateRecipe(Archetypes[0], 1, secondRandom));
        if (!StringComparer.Ordinal.Equals(first, second))
            throw new InvalidOperationException("A fixed seed must create byte-identical recipe text.");

        var otherRandom = new StableRandom(0x123456789ABCDEF1UL);
        string other = Serialize(CreateRecipe(Archetypes[0], 1, otherRandom));
        if (StringComparer.Ordinal.Equals(first, other))
            throw new InvalidOperationException("Different seeds must create different recipe text.");

        foreach (Archetype archetype in Archetypes)
        {
            var random = new StableRandom(0xA341316Cu);
            InstrumentRecipe recipe = CreateRecipe(archetype, 1, random);
            if (recipe.Partials is < 4 or > 24 ||
                recipe.Inharmonicity is < 0.0 or > 0.03 ||
                recipe.SpectralTilt is < 0.2 or > 2.2 ||
                recipe.AttackMs is < 0.2 or > 300.0 ||
                recipe.DecayMs is < 20.0 or > 8000.0 ||
                recipe.Sustain is < 0.0 or > 1.0 ||
                recipe.ReleaseMs is < 10.0 or > 8000.0 ||
                recipe.Transient is < 0.0 or > 0.9 ||
                recipe.Noise is < 0.0 or > 0.3 ||
                recipe.Body is < 0.0 or > 1.0 ||
                recipe.Breath is < 0.0 or > 0.3 ||
                recipe.VibratoCents is < 0.0 or > 40.0 ||
                recipe.VibratoHz is < 0.1 or > 12.0 ||
                recipe.DriftCents is < 0.0 or > 18.0 ||
                recipe.DetuneCents is < 0.0 or > 24.0 ||
                recipe.StereoSpread is < 0.0 or > 1.0)
                throw new InvalidOperationException($"Archetype '{archetype.Slug}' generated an out-of-range recipe.");
        }
    }

    private static void PrintHelp()
    {
        Console.WriteLine("Ventu Instrument Forge");
        Console.WriteLine("  dotnet run --project tools/InstrumentForge -- --out <directory> [--count 1..128] [--seed integer]");
        Console.WriteLine("  dotnet run --project tools/InstrumentForge -- --self-test");
        Console.WriteLine("Recipes are data-only .vti files consumed by Ventu's native C++ offline engine.");
    }

    private sealed record Archetype(
        string Slug, string Name, string Family, int Partials, double Inharmonicity,
        double SpectralTilt, double AttackMs, double DecayMs, double Sustain, double ReleaseMs,
        double Transient, double Noise, double Body, double Breath, double VibratoCents,
        double VibratoHz, double DriftCents, double DetuneCents, double StereoSpread);

    private sealed record InstrumentRecipe(
        string Id, string Name, string Family, int Partials, double Inharmonicity,
        double SpectralTilt, double AttackMs, double DecayMs, double Sustain, double ReleaseMs,
        double Transient, double Noise, double Body, double Breath, double VibratoCents,
        double VibratoHz, double DriftCents, double DetuneCents, double StereoSpread);

    private sealed class StableRandom(ulong seed)
    {
        private ulong _state = seed;

        public ulong NextUInt64()
        {
            unchecked
            {
                _state += 0x9E3779B97F4A7C15UL;
                ulong value = _state;
                value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9UL;
                value = (value ^ (value >> 27)) * 0x94D049BB133111EBUL;
                return value ^ (value >> 31);
            }
        }

        public double NextUnit() => (NextUInt64() >> 11) * (1.0 / 9007199254740992.0);

        public double Range(double minimum, double maximum) =>
            minimum + (maximum - minimum) * NextUnit();
    }
}
