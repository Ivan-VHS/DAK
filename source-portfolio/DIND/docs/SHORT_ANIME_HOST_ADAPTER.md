# Reaper-only short anime: executable host path

This patch adds the host executor missing from the DIND planning path while keeping the application logic and creative decisions in Reaper.

## Responsibilities

- Reaper source owns the story, stable character description, shot prompts, seeds, frame ranges, job graph and acceptance rules.
- DIND owns the versioned media-job and host-dispatch contracts.
- The host adapter performs infrastructure only: provider transport, dependency execution, file I/O, FFmpeg invocation and evidence persistence.
- ComfyUI performs GPU inference using the locally installed workflow and checkpoints.
- FFmpeg/ffprobe normalize shot videos, assemble the MP4, mux audio and run technical checks.
- VentuSample remains the audio/DSP owner and supplies one mastered WAV premix.

## Requirements

Python 3.12, the Reaper runtime, FFmpeg/ffprobe, ComfyUI with a compatible local text-to-video API workflow and model weights, and a mastered 48 kHz WAV export from VentuSample.

The example targets Comfy-Org Wan 2.2 14B T2V. Model weights are not included. GPU memory demand depends on quantization, resolution, sampler and offload settings; verify the actual local workflow before approving a run. The configured model revision is an operator-supplied provenance label, not a cryptographic attestation of checkpoint files.

Official workflow template:
https://github.com/Comfy-Org/workflow_templates/blob/main/templates/video_wan2_2_14B_t2v.json

## Install source and tests

The Python adapter and its tests are packed into five binary Git objects to keep the source tree compact. Reassemble and verify the archive, then extract it:

    python tools/assemble_source_bundle.py --extract
    python -m unittest tests.test_dind_host_adapter -v

The reassembler verifies the exact expected file set and rejects unsafe archive paths before extraction.

## ComfyUI workflow

Open the Wan 2.2 T2V workflow in ComfyUI, confirm it runs locally, then export its API prompt JSON to:

    projects/short-anime/workflows/anime_t2v_api.json

The example binding map targets positive prompt node 89, negative prompt 72, latent video node 74, samplers 81 and 78, video FPS node 88 and SaveVideo node 80. Custom-node versions may change node IDs and input names. The adapter checks the bindings before submitting a job; edit config/host.local.json to match the local API export when needed.

Each of the three shots is 81 frames at 24 fps. Verify that the installed workflow accepts this frame count and returns video from its configured output node.

## Configure the project

Install Reaper in the same Python environment and copy the local config:

    python -m pip install -e ../Reaper
    cp config/host.example.json config/host.local.json
    mkdir -p projects/short-anime/audio projects/short-anime/workflows projects/short-anime/evidence projects/short-anime/motion projects/short-anime/deliveries

Export the VentuSample premix to:

    projects/short-anime/audio/short_anime_premix.wav

The adapter fails closed when the premix is missing; it will not create fake silence or invent a soundtrack. Keep credentials in the host environment/secret store, never in the Reaper source or checked-in config.

## Compile, inspect, approve

Compile the Reaper-authored dispatch plan without inference:

    python tools/dind_host_adapter.py --config config/host.local.json --source examples/short_anime.rpr --dry-run

Review workflow bindings, frame count, paths, model provenance and resource cost. Only then start GPU inference and muxing:

    python tools/dind_host_adapter.py --config config/host.local.json --source examples/short_anime.rpr --approve

Expected output:

    projects/short-anime/deliveries/short_anime.mp4

Evidence and hashes are recorded under the project .dind/runs directory.

## Repository subsystem boundaries

Pytyliki host profiles and OPlague device snapshots are optional read-only evidence. Potreby motion metadata can be passed to a custom conditioning workflow, but is not treated as rendered animation. Kaskad receives technical computational observations, not perceptual proof. VentuSample owns audio synthesis and DSP. DAK/Mora remains the desktop/launch boundary; SAM remains the release policy gate; Kungen is a reference/content source. These repos are not represented as fake GPU or renderer backends.

## QC and limitations

Technical QC checks media streams, frame count, dimensions, FPS, duration, audio presence/synchronization, container metadata and SHA-256 checksums. Without a separately configured vision-QC model, the adapter does not certify face identity, anatomy, costume continuity or flicker perceptually; human picture review remains required before publication.

The default finish is a configurable FFmpeg Rec.709 filter, not ACEScg/OCIO mastering. The sample VFX stage is pass-through; non-empty VFX graphs fail closed unless a real compositor workflow is configured. No model weights, private ComfyUI API workflow, audio premix, credentials or finished MP4 are included.


## MP4 + MP3 delivery

The short-anime render creates the H.264 MP4 and muxes the mastered VentuSample WAV as AAC. The separate MP3 is encoded from that same mastered WAV, not re-encoded from the MP4, so it avoids an unnecessary lossy generation step.

The Reaper delivery profile is exposed by:

    python -m reaper examples/audio_export.rpr

It declares the audio owner, WAV source, MP4/AAC picture master and MP3/320 kbit/s CBR sidecar. It is a delivery manifest, not a claim that Reaper itself encodes audio.

### One-time self-hosted GPU runner setup

The GitHub workflow `.github/workflows/render-short-anime.yml` is designed for a Linux x64 self-hosted runner labelled `gpu`. The runner must have:

- Python 3.12 and the Reaper runtime installed in the same Python environment.
- ComfyUI running locally at `http://127.0.0.1:8188`, with the Wan 2.2 14B T2V model/workflow installed and tested.
- FFmpeg and ffprobe; the FFmpeg build must include `libmp3lame`.
- The extracted VentuSample master WAV and the ComfyUI API workflow export.

Create the persistent project directories:

    sudo mkdir -p /var/lib/dind/projects/short-anime/{audio,workflows,deliveries,evidence,motion}
    sudo mkdir -p /etc/dind

Copy the API-exported ComfyUI workflow to:

    /var/lib/dind/projects/short-anime/workflows/anime_t2v_api.json

Export the VentuSample mastered premix to:

    /var/lib/dind/projects/short-anime/audio/short_anime_premix.wav

Copy `config/host.example.json` to `/etc/dind/host.local.json`. In that local-only file, set `project_root` to the absolute path `/var/lib/dind/projects/short-anime`; leave ComfyUI at `http://127.0.0.1:8188` unless your runner uses another local endpoint. Keep this file outside the repository and never commit credentials.

Register the runner in GitHub repository Settings → Actions → Runners, and add the custom label `gpu`. Start ComfyUI as a local service before triggering the workflow. The runner must be online and idle.

### Run from GitHub

After this workflow is merged into the default branch, open Actions → **Render short anime (self-hosted GPU)** → Run workflow.

- Leave `approve_generation` disabled to run preflight, adapter tests and a Reaper dry-run only.
- Enable `approve_generation` to submit the local GPU jobs, assemble the H.264/AAC MP4, encode the 320 kbit/s MP3 from the VentuSample WAV, decode-check both outputs, and upload them as the `dind-short-anime-masters` workflow artifact.

The workflow deliberately targets a self-hosted GPU runner. A normal GitHub-hosted runner does not provide access to your local ComfyUI service, your local model weights or your VentuSample WAV. This repository change does not include model weights, user media, or a finished MP4/MP3; those are produced on the configured runner after explicit approval.


### Windows self-hosted GPU runner

For a Windows workstation with ComfyUI already installed, use the companion workflow `.github/workflows/render-short-anime-windows.yml`.

Prepare the persistent paths:

    C:\DIND\host.local.json
    C:\DIND\projects\short-anime\workflows\anime_t2v_api.json
    C:\DIND\projects\short-anime\audio\short_anime_premix.wav

Copy `config/host.example.json` to `C:\DIND\host.local.json` and set `project_root` to the JSON-escaped absolute path `C:\\DIND\\projects\\short-anime`. Keep this local config outside the repository. Put the ComfyUI API prompt export and mastered VentuSample WAV at the paths above. Add the `gpu` label to the Windows self-hosted runner in GitHub Settings → Actions → Runners. Make sure Python (with Reaper installed), ComfyUI, FFmpeg, ffprobe and FFmpeg's `libmp3lame` encoder are available in the runner's PATH.

After the workflow is merged into the default branch, select Actions → **Render short anime (Windows GPU)**. Dry-run is the default; enable `approve_generation` only after reviewing the workflow/model/seed configuration and confirming the local GPU is available.
