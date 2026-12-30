# Ventu.MusicEngine

Local C# 14 / .NET 10 full-song composition and PCM rendering component for VentuSample.

See [MUSIC_ENGINE_CSHARP.md](../../docs/MUSIC_ENGINE_CSHARP.md) for the architecture, build commands, request format, desktop integration and the explicit boundary between the procedural backend and future neural model runtime.

Run:

```sh
dotnet run --project engines/Ventu.MusicEngine/Ventu.MusicEngine.csproj -- --request engines/Ventu.MusicEngine.Tests/fixtures/smoke-request.json
```

The executable produces a stereo master WAV, mono stems, a multitrack MIDI file and a generation manifest. No cloud or paid API is required.
