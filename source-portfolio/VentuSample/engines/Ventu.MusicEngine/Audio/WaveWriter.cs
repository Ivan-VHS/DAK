using Ventu.MusicEngine.Core;

namespace Ventu.MusicEngine.Audio;

public static class WaveWriter
{
    public static void WritePcm16(string path, ReadOnlySpan<float> samples,
        int channels, int sampleRate, int seed)
    {
        if (channels is not (1 or 2))
            throw new ArgumentOutOfRangeException(nameof(channels));
        if (sampleRate is not (44100 or 48000 or 96000))
            throw new ArgumentOutOfRangeException(nameof(sampleRate));
        if (samples.IsEmpty || samples.Length % channels != 0)
            throw new ArgumentException("Audio must contain complete, non-empty frames.", nameof(samples));
        var dataBytes = checked(samples.Length * 2);
        if (dataBytes > int.MaxValue - 44)
            throw new ArgumentOutOfRangeException(nameof(samples), "WAV payload exceeds RIFF size limit.");

        Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(path))!);
        using var stream = new FileStream(path, FileMode.Create, FileAccess.Write, FileShare.None);
        using var writer = new BinaryWriter(stream);
        writer.Write("RIFF"u8);
        writer.Write(36 + dataBytes);
        writer.Write("WAVE"u8);
        writer.Write("fmt "u8);
        writer.Write(16);
        writer.Write((short)1);
        writer.Write((short)channels);
        writer.Write(sampleRate);
        writer.Write(sampleRate * channels * 2);
        writer.Write((short)(channels * 2));
        writer.Write((short)16);
        writer.Write("data"u8);
        writer.Write(dataBytes);

        var random = new SeededRandom(seed);
        foreach (var input in samples)
        {
            if (!float.IsFinite(input))
                throw new InvalidDataException("Audio contains a non-finite sample.");
            var dither = random.NextDouble() - random.NextDouble();
            var quantized = (int)Math.Round(Math.Clamp((double)input, -1.0, 0.99996948) *
                                            32768.0 + dither,
                                            MidpointRounding.ToEven);
            writer.Write((short)Math.Clamp(quantized, -32768, 32767));
        }
        writer.Flush();
    }

    public static void WritePcm24(string path, ReadOnlySpan<float> samples,
        int channels, int sampleRate, int seed)
    {
        if (channels is not (1 or 2))
            throw new ArgumentOutOfRangeException(nameof(channels));
        if (sampleRate is not (44100 or 48000 or 96000))
            throw new ArgumentOutOfRangeException(nameof(sampleRate));
        if (samples.IsEmpty || samples.Length % channels != 0)
            throw new ArgumentException("Audio must contain complete, non-empty frames.", nameof(samples));
        var dataBytes = checked(samples.Length * 3);
        if (dataBytes > int.MaxValue - 44)
            throw new ArgumentOutOfRangeException(nameof(samples), "WAV payload exceeds RIFF size limit.");

        Directory.CreateDirectory(Path.GetDirectoryName(Path.GetFullPath(path))!);
        using var stream = new FileStream(path, FileMode.Create, FileAccess.Write, FileShare.None);
        using var writer = new BinaryWriter(stream);
        writer.Write("RIFF"u8);
        writer.Write(36 + dataBytes);
        writer.Write("WAVE"u8);
        writer.Write("fmt "u8);
        writer.Write(16);
        writer.Write((short)1);
        writer.Write((short)channels);
        writer.Write(sampleRate);
        writer.Write(sampleRate * channels * 3);
        writer.Write((short)(channels * 3));
        writer.Write((short)24);
        writer.Write("data"u8);
        writer.Write(dataBytes);

        var random = new SeededRandom(seed);
        foreach (var input in samples)
        {
            if (!float.IsFinite(input))
                throw new InvalidDataException("Audio contains a non-finite sample.");
            // TPDF dither at one least-significant-bit peak-to-peak.
            var dither = (random.NextDouble() - random.NextDouble());
            var quantized = (int)Math.Round(Math.Clamp((double)input, -1.0, 0.99999988) *
                                            8388608.0 + dither,
                                            MidpointRounding.ToEven);
            quantized = Math.Clamp(quantized, -8388608, 8388607);
            writer.Write((byte)(quantized & 0xFF));
            writer.Write((byte)((quantized >> 8) & 0xFF));
            writer.Write((byte)((quantized >> 16) & 0xFF));
        }
        writer.Flush();
    }
}
