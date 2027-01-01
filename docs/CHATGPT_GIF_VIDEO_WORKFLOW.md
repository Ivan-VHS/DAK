# DAK — ChatGPT GIF and Video Workflow

## Purpose

This project uses ChatGPT as a manual creative partner for accurate, reviewable motion media. Use the machine-readable profile at `config/chatgpt-motion-profile.v1.json` and the copy-ready templates at `prompts/CHATGPT_GIF_VIDEO_PROMPTS.md`. ChatGPT generation is performed in the ChatGPT interface; no private API or repository credential is assumed.

## Workflow

1. Choose one scenario that exists in the current repository and collect its source-of-truth screenshot, data export, manuscript or other approved references.
2. Build the prompt from the relevant template. Keep factual inputs and exclusions in separate sections.
3. Attach only materials you are authorized to share. Remove private data, secrets and unrelated personal information.
4. Ask ChatGPT for a short GIF for one repeated action or a video for a multi-step explanation. Require stable identity, typography, layout and timing.
5. Compare every factual label, metric, formula, system state or product claim with the canonical source.
6. Store prompt, reference paths, output file, generation notes and output hash in the project media record. Keep AI-generated visuals separate from tests, benchmark logs, proofs or production evidence.

## Repository-specific truth rules

- Keep DAK OS desktop/Mora and DAK Anthem mobile OS separate in every storyboard and prompt.
- Use only UI states, services, boot stages and device targets evidenced by repository source.
- A roadmap or design mockup is not proof of a working feature; label concept visuals explicitly.
- Do not claim universal device support, stable release status, secure boot, hardware acceleration or driver coverage without verified implementation evidence.

## Delivery targets

- **GIF:** desktop/mobile shell interactions and system setting loops (4–8 seconds).
- **Video:** boot sequence, architecture and product tours (20–60 seconds).
- Use the ratio and resolution required by the target UI or publication channel.
- Keep text readable at actual playback size; avoid fast flashing, jitter and unnecessary camera movement.
- Preserve a clear starting pose and finish pose. For loops, review the first-to-last seam.

## Quality gate

Review factual accuracy, reference fidelity, frame continuity, typography, visual accessibility, rights/provenance and consistency with the current project. An attractive generated clip is not proof that the depicted feature, number, result or behavior exists.

## ChatGPT boundary

This workflow creates prompts and acceptance rules. It does not invoke ChatGPT automatically, fetch private generated assets or claim that an image/video has been rendered when no file has been returned.
