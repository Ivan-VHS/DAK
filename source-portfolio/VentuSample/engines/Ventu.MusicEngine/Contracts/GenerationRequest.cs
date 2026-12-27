namespace Ventu.MusicEngine.Contracts;

public sealed record GenerationRequest
{
    public string Prompt { get; init; } = "cinematic modern trap with soulful harmony";
    public string Lyrics { get; init; } = "";
    public string Style { get; init; } = "modern trap";
    public string Mood { get; init; } = "cinematic";
    public string Key { get; init; } = "D minor";
    public int TempoBpm { get; init; } = 93;
    public int DurationSeconds { get; init; } = 45;
    public int SampleRate { get; init; } = 44100;
    public int Seed { get; init; } = 2500;
    public bool GenerateVocals { get; init; } = true;
    public bool ExportStems { get; init; } = true;
    public bool ExportMidi { get; init; } = true;
    public bool ExportPcm24 { get; init; } = true;
    public string OutputDirectory { get; init; } = "VentuSong";
    public double MasterCeilingDbfs { get; init; } = -1.0;

    public IReadOnlyList<string> Validate()
    {
        var errors = new List<string>();
        if (string.IsNullOrWhiteSpace(Prompt) || Prompt.Length > 4000)
            errors.Add("Prompt must contain 1..4000 characters.");
        if (Style.Length > 80 || Mood.Length > 80 || Key.Length > 32)
            errors.Add("Style, mood or key exceeds its length limit.");
        if (TempoBpm is < 55 or > 190)
            errors.Add("TempoBpm must be between 55 and 190.");
        if (DurationSeconds is < 8 or > 120)
            errors.Add("DurationSeconds must be between 8 and 120.");
        if (SampleRate is not (44100 or 48000 or 96000))
            errors.Add("SampleRate must be 44100, 48000 or 96000 Hz.");
        if (Lyrics.Length > 12000)
            errors.Add("Lyrics must not exceed 12000 characters.");
        if (!double.IsFinite(MasterCeilingDbfs) || MasterCeilingDbfs is < -12.0 or > -0.1)
            errors.Add("MasterCeilingDbfs must be between -12 and -0.1 dBFS.");
        if (string.IsNullOrWhiteSpace(OutputDirectory) || OutputDirectory.Length > 1024)
            errors.Add("OutputDirectory is required and must not exceed 1024 characters.");
        return errors;
    }
}

public sealed record GenerationResult
{
    public required string EngineVersion { get; init; }
    public required string Backend { get; init; }
    public required string NeuralModelStatus { get; init; }
    public required string OutputDirectory { get; init; }
    public required string MasterWave { get; init; }
    public required string MidiFile { get; init; }
    public required IReadOnlyList<string> StemFiles { get; init; }
    public required string ManifestFile { get; init; }
    public required int TempoBpm { get; init; }
    public required int Bars { get; init; }
    public required double DurationSeconds { get; init; }
    public required int SampleRate { get; init; }
    public required int Seed { get; init; }
    public required IReadOnlyList<string> Sections { get; init; }
    public required IReadOnlyList<string> Warnings { get; init; }
}
