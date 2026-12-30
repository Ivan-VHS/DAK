# Unified media preservation workflow

The offline preservation tooling exposes `preserve_media()` as one end-to-end
operation: it creates content-addressed copies, atomically writes the manifest,
and optionally verifies all archived objects in the same call.

```python
from pathlib import Path
from tools.ventu_preserve import preserve_media

report = preserve_media(
    Path("source-media"),
    Path("archive"),
    ["take.wav", "notes.txt"],
    Path("archive/manifest.json"),
)
```

The report distinguishes `verified`, `failed`, and `not_requested` integrity
states. The source tree is checked to ensure that archive objects and manifest
outputs cannot be written inside it. Focused create/write/verify helpers remain
available as implementation primitives and for explicit workflows.

This feature is offline file preservation only. It does not change realtime DSP,
the audio render path, or the DAW host architecture.
