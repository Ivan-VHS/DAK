using System.Text.RegularExpressions;
using Ventu.MusicEngine.Contracts;

namespace Ventu.MusicEngine.Core;

public sealed record MusicalConditioning(
    string Style,
    string Mood,
    double Energy,
    double Swing,
    double Density,
    double HarmonicColor,
    double VocalIntensity,
    IReadOnlyList<string> Tags);

/// <summary>
/// Converts a free-form prompt into explicit, inspectable controls.
/// This is deterministic prompt conditioning, not a trained language model.
/// </summary>
public static class PromptConditioner
{
    private static readonly string[] MoodWords =
    [
        "dark", "uplifting", "melancholic", "aggressive", "warm",
        "hopeful", "cinematic", "romantic", "tense", "dreamy"
    ];

    public static MusicalConditioning Condition(GenerationRequest request)
    {
        var text = $"{request.Prompt} {request.Style} {request.Mood}".ToLowerInvariant();
        var tags = Regex.Split(text, @"[^\p{L}\p{N}]+")
            .Where(token => token.Length > 1)
            .Distinct(StringComparer.Ordinal)
            .Take(96)
            .ToArray();

        var style = ResolveStyle(request.Style, text);
        var mood = ResolveMood(request.Mood, text);

        var energy = 0.52;
        if (ContainsAny(text, "aggressive", "heavy", "hard", "anthem", "energetic", "club"))
            energy += 0.28;
        if (ContainsAny(text, "ambient", "soft", "intimate", "slow", "gentle"))
            energy -= 0.22;

        var swing = style.Contains("boom bap", StringComparison.Ordinal) ? 0.60 : 0.52;
        if (ContainsAny(text, "swung", "shuffle", "swing")) swing += 0.13;
        if (ContainsAny(text, "straight", "quantized", "rigid")) swing -= 0.10;

        var density = style.Contains("drill", StringComparison.Ordinal) ||
                      style.Contains("trap", StringComparison.Ordinal) ? 0.72 : 0.58;
        if (ContainsAny(text, "minimal", "sparse", "space")) density -= 0.20;
        if (ContainsAny(text, "busy", "maximal", "layered", "dense")) density += 0.15;

        var harmonicColor = 0.50;
        if (ContainsAny(text, "soul", "gospel", "jazz", "neo-soul")) harmonicColor += 0.28;
        if (ContainsAny(text, "industrial", "cold", "minimal")) harmonicColor -= 0.18;

        var vocalIntensity = request.GenerateVocals ? 0.75 : 0.0;
        if (ContainsAny(text, "choir", "harmonies", "backing vocals")) vocalIntensity = 1.0;
        if (ContainsAny(text, "instrumental", "no vocals", "no voice")) vocalIntensity = 0.0;

        return new MusicalConditioning(
            style,
            mood,
            Math.Clamp(energy, 0.15, 1.0),
            Math.Clamp(swing, 0.35, 0.75),
            Math.Clamp(density, 0.20, 0.95),
            Math.Clamp(harmonicColor, 0.05, 0.95),
            vocalIntensity,
            tags);
    }

    private static string ResolveStyle(string configured, string text)
    {
        if (!string.IsNullOrWhiteSpace(configured) &&
            !configured.Equals("auto", StringComparison.OrdinalIgnoreCase))
            return configured.Trim();

        string[] styles = ["uk drill", "boom bap", "neo soul", "r&b", "afrobeats",
            "house", "ambient", "cinematic", "jazz", "trap", "hip hop"];
        return styles.FirstOrDefault(style => text.Contains(style, StringComparison.Ordinal))
               ?? "cinematic hip hop";
    }

    private static string ResolveMood(string configured, string text)
    {
        if (!string.IsNullOrWhiteSpace(configured) &&
            !configured.Equals("auto", StringComparison.OrdinalIgnoreCase))
            return configured.Trim();

        return MoodWords.FirstOrDefault(word => text.Contains(word, StringComparison.Ordinal))
               ?? "expressive";
    }

    private static bool ContainsAny(string text, params string[] terms) =>
        terms.Any(term => text.Contains(term, StringComparison.Ordinal));
}
