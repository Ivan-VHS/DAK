# DAK: multimodal asset quality lane

This lane supports visual ideation and reviewed media assets for two distinct products: **Mora / DAK desktop** and **DAK Anthem mobile OS**.

## Create structured briefs

```bash
python media_generation/prompt_builder.py --modality image --brief "Mora desktop settings view in the DAK black/white/yellow system"
python media_generation/prompt_builder.py --modality gif --brief "Show the Control Center opening on a phone"
python media_generation/prompt_builder.py --modality video --brief "Demonstrate the adaptive desktop-to-tablet workflow"
python media_generation/prompt_builder.py --modality audio --brief "A restrained system notification cue, short and non-fatiguing"
python media_generation/quality_gate.py
python -m unittest discover -s tests -p 'test_media_generation*.py' -v
```

## Production rules

Desktop and mobile designs use separate aspect ratios, navigation patterns, input assumptions and responsive acceptance checks. Keep icon, type, color and motion tokens consistent. Generated images are references only: the shipping interface must be implemented natively and pass accessibility, focus, touch-target, scaling and performance tests.

Audio in this lane describes system cues and optional instrumental ambience only; it does not introduce a new OS audio engine. The audio owner/runtime boundary remains explicit.

## Provider boundary

GPT Image 2.6 supports still images and GIF. Sora Web/App and API were discontinued in 2026; video requires local capture/rendering or a separately configured provider. ChatGPT Work sound generation is interactive, not a public API, and is limited to instrumental music, effects, ambience and speech.
