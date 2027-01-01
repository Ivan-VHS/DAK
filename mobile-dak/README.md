# Mobile DAK

Mobile DAK is the first touch-first, installable shell surface in the DAK repository. It is intentionally shipped as a dependency-free PWA foundation so the UX can be exercised on real phone browsers while the native mobile host and kernel session integration are designed and implemented.

DAK ANTHEM is DAK's touch-first mobile application shell with two delivery surfaces: an installable dependency-free PWA and a native Android companion built with Jetpack Compose and JNI. It is not yet a DAK mobile ROM, kernel session or privileged Android fork.

## Run the PWA

Serve the repository root with a static HTTP server:

```sh
python -m http.server 8000
```

Open `http://<your-host>:8000/mobile-dak/`; HTTPS or localhost is required for service-worker installation. Use the browser's **Add to Home Screen** action to install it.

The generated catalogue contains 33 first-party Mora application entries, nine peer-repository workbenches, internal DAK projects (including Potreby and Entropy Relay) and DAK platform surfaces. It is a discovery and informational surface: browser JavaScript cannot call Android JNI libraries or launch host processes.

## Download center

Open the [DAK / DAK ANTHEM Download Center](installer/) for the supported target catalog, verified release links and browser SHA-256 check. The companion Python CLI is documented in [tools/dak_device_loader.py](../tools/dak_device_loader.py). The center does not flash devices or claim universal phone support.

## Native Android companion

The Android target is under `android/` and uses Jetpack Compose plus a shared native C11/C++20 Continuum library. Current peer integration boundaries:

| Repository | Mobile state | Connected scope |
|---|---|---|
| Reaper | Native-limited | Pure signed-int64 expression evaluation; not general `.rpr` execution |
| Pytyliki | Native-limited | Read-only CPU topology and memory snapshot; no benchmark or temperature sampler |
| Kaskad | Native-limited | Canonical K3 signed-int64 integer evaluation; not arbitrary precision |
| VentuSample | Native-limited | Bounded deterministic offline PCM generation and waveform metadata; no realtime DAW |
| OPlague | Adapter required | Typed native summary contract exists; Android importer and schema/digest validation are not connected |
| MEMENTO | Native-limited | RIFT C11 record lifecycle, CRC32 Capsule persistence, search and due projection; no Android notification delivery or sync |
| SAM | Catalogue only | Read-only queue-plan review mapped; no GitHub writes or merge action |
| Ynifed | Catalogue only | Read-only archive reader mapped; no federation writes or general `.ynq` execution |
| Kungen | Catalogue only | Curriculum reader mapped; offline content and bookmarks are not connected |

**Current status:** Mobile UI/PWA foundation implemented; native package and OS session integration remain unimplemented.
