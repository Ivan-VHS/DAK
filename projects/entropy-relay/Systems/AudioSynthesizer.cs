using System.Runtime.InteropServices;

namespace EntropyRelay.Systems;

public sealed class AudioSynthesizer : IDisposable
{
    private const uint SoundMemory = 0x0004;
    private const uint SoundNoDefault = 0x0002;
    private readonly bool _enabled;
    private readonly object _playbackGate = new();
    private volatile bool _disposed;

    public AudioSynthesizer(bool enabled) => _enabled = enabled;

    public void PlayPulse(float accuracy)
    {
        var frequency = 78.0 + Math.Clamp(accuracy, 0f, 1f) * 168.0;
        var duration = accuracy >= 0.82f ? 0.18 : 0.09;
        PlayTone(frequency, duration, 0.22);
    }

    public void PlayTransition(int frequency) => PlayTone(Math.Clamp(frequency, 70, 1200), 0.15, 0.18);

    private void PlayTone(double frequency, double durationSeconds, double volume)
    {
        if (!_enabled || _disposed) return;
        if (!OperatingSystem.IsWindows())
        {
            try { Console.Write('\a'); } catch (IOException) { }
            return;
        }

        _ = Task.Run(() =>
        {
            lock (_playbackGate)
            {
                if (_disposed) return;
                try
                {
                    var wave = BuildWave(frequency, durationSeconds, volume);
                    var handle = GCHandle.Alloc(wave, GCHandleType.Pinned);
                    try
                    {
                        PlaySound(handle.AddrOfPinnedObject(), IntPtr.Zero, SoundMemory | SoundNoDefault);
                    }
                    finally
                    {
                        handle.Free();
                    }
                }
                catch (Exception exception) when (exception is DllNotFoundException or EntryPointNotFoundException)
                {
                    // The game remains fully playable when the platform audio API is absent.
                }
            }
        });
    }

    private static byte[] BuildWave(double frequency, double durationSeconds, double volume)
    {
        const int sampleRate = 22050;
        const short bitsPerSample = 16;
        const short channels = 1;
        var sampleCount = Math.Max(1, (int)(sampleRate * durationSeconds));
        var dataLength = sampleCount * sizeof(short);
        using var stream = new MemoryStream(44 + dataLength);
        using var writer = new BinaryWriter(stream);

        writer.Write("RIFF"u8);
        writer.Write(36 + dataLength);
        writer.Write("WAVE"u8);
        writer.Write("fmt "u8);
        writer.Write(16);
        writer.Write((short)1);
        writer.Write(channels);
        writer.Write(sampleRate);
        writer.Write(sampleRate * channels * bitsPerSample / 8);
        writer.Write((short)(channels * bitsPerSample / 8));
        writer.Write(bitsPerSample);
        writer.Write("data"u8);
        writer.Write(dataLength);

        for (var index = 0; index < sampleCount; index++)
        {
            var time = index / (double)sampleRate;
            var envelope = Math.Exp(-time * (durationSeconds > 0.14 ? 8.5 : 13.0));
            var fundamental = Math.Sin(Math.Tau * frequency * time);
            var overtone = Math.Sin(Math.Tau * frequency * 2.01 * time) * 0.18;
            var sample = Math.Clamp((fundamental + overtone) * envelope * volume, -1.0, 1.0);
            writer.Write((short)(sample * short.MaxValue));
        }

        return stream.ToArray();
    }

    [DllImport("winmm.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool PlaySound(IntPtr sound, IntPtr module, uint flags);

    public void Dispose()
    {
        _disposed = true;
    }
}
