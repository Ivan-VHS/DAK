using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Threading;
using Raylib_cs;

namespace OrbitalBreach.Audio;

/// <summary>
/// Tiny runtime synth: no audio files, sample assets or background worker.
/// Raylib requests signed 16-bit mono PCM from a native audio callback.
/// </summary>
public sealed unsafe class SynthPulse : IDisposable
{
    private const int SampleRate = 44100;
    private const int EnvelopeSamples = 11025;
    private readonly AudioStream _stream;
    private readonly bool _ready;

    private static int _frequencyMilliHz = 220_000;
    private static int _remainingSamples;
    private static int _gainMilli = 150;
    private static double _phase;

    public SynthPulse()
    {
        try
        {
            Raylib.InitAudioDevice();
            _stream = Raylib.LoadAudioStream(SampleRate, 16, 1);
            if (!Raylib.IsAudioStreamValid(_stream))
                return;

            Raylib.SetAudioStreamCallback(_stream, &FillBuffer);
            Raylib.PlayAudioStream(_stream);
            _ready = true;
        }
        catch
        {
            _ready = false;
        }
    }

    public void Trigger(float frequency, float duration = 0.12f, float gain = 0.16f)
    {
        if (!_ready)
            return;

        Volatile.Write(ref _frequencyMilliHz, (int)(Math.Clamp(frequency, 45f, 1800f) * 1000f));
        Volatile.Write(ref _gainMilli, (int)(Math.Clamp(gain, 0f, 0.35f) * 1000f));
        Volatile.Write(ref _remainingSamples, Math.Clamp((int)(duration * SampleRate), 1, SampleRate));
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static void FillBuffer(void* buffer, uint frameCount)
    {
        short* samples = (short*)buffer;
        int remaining = Volatile.Read(ref _remainingSamples);
        int frequency = Volatile.Read(ref _frequencyMilliHz);
        int gain = Volatile.Read(ref _gainMilli);

        for (uint i = 0; i < frameCount; i++)
        {
            if (remaining <= 0)
            {
                samples[i] = 0;
                continue;
            }

            float envelope = Math.Clamp(remaining / (float)EnvelopeSamples, 0f, 1f);
            float amplitude = gain * 32.767f * envelope;
            float sample = MathF.Sin((float)_phase) * amplitude;
            samples[i] = (short)Math.Clamp((int)sample, short.MinValue, short.MaxValue);

            _phase += Math.Tau * (frequency / 1000.0) / SampleRate;
            if (_phase >= Math.Tau)
                _phase -= Math.Tau;

            remaining--;
        }

        Volatile.Write(ref _remainingSamples, remaining);
    }

    public void Dispose()
    {
        Volatile.Write(ref _remainingSamples, 0);
        if (_ready)
        {
            Raylib.UnloadAudioStream(_stream);
            Raylib.CloseAudioDevice();
        }
    }
}
