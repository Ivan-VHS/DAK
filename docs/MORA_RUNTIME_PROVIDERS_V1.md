# Mora runtime providers v1 — AI, spatial audio, sandbox and Swarm

This tranche connects the Mora Innovation Hub to real DAK runtime services instead of presenting these capabilities as decorative controls. It is layered on top of the existing native Qt desktop and wlroots compositor; it does not change the kernel ABI, syscall table, boot path or package format.

## 1. Local AI window collaboration

**Implementation:** `native/desktop/compositor/mora_ai.c`, `mora_ai.h`, and the integration in `native/desktop/compositor/main.c`.

- The model is a local 8-input / 12-hidden / 4-output multilayer perceptron. It predicts Grid, Focus, Columns or Stack from normalized display geometry, mapped window count, average aspect/area, largest window area and remaining surface area.
- The initial weights are deterministic and pre-trained on four transparent layout priors. The model is not a hosted LLM and does not send window titles, content, file paths or screenshots to an external provider.
- The compositor enumerates real mapped xdg-toplevel surfaces and current output geometry. A prediction can be applied to actual wlroots scene nodes and toplevel size requests.
- The user can choose a layout in Mora and press **Обучить по выбору**. The compositor trains the model on the current layout features, saves the updated weights and applies that selected layout.
- Model state is versioned, little-endian, bounded and protected by an FNV-1a checksum. It is written using a same-directory temporary file, `fsync`, atomic rename and parent-directory sync under `$XDG_STATE_HOME/dak/` or `$HOME/.local/state/dak/`.
- The runtime control socket is `$XDG_RUNTIME_DIR/dak-mora-ai.sock`, mode 0600. The compositor accepts clients only from the current UID using `SO_PEERCRED`. The socket is never unlinked unless the running compositor created it.
- The line protocol is intentionally tiny: `MORA/1 STATUS`, `MORA/1 AUTO`, `MORA/1 APPLY grid|focus|columns|stack`, `MORA/1 LEARN grid|focus|columns|stack`. The Qt panel uses this local socket and displays the compositor's reply.
- The compositor refuses an automatic prediction when confidence is below the defined threshold and falls back to Grid. The manual selection remains available.

This feature manages windows only inside the DAK wlroots compositor. It is not a desktop-wide API for arbitrary X11, Windows or foreign Wayland compositors. The current layout policy operates on the first available output; multi-monitor workspaces and richer app-role semantics remain future work.

## 2. Spatial audio provider

**DSP implementation:** VentuSample `src/native_dsp/spatial_audio.c` and `spatial_audio.h`.  
**DAK adapter:** `mobile-dak/native/src/ventusample_adapter.cpp` and `include/dak/ventusample_adapter.h`.

- VentuSample supplies a portable offline mono-to-binaural stereo float renderer: interaural time difference, interaural level/head-shadow filtering, a small elevation-dependent FIR tilt and distance attenuation.
- The renderer accepts finite bounded positions, sample rates from 8 kHz to 192 kHz, at most 30 seconds per call, and a gain in [0, 1]. It performs no device access, network access, heap allocation, locking or global mutable-state operations.
- DAK's adapter publishes the rendered PCM through the existing Continuum audio snapshot and generation-bound preview-buffer registry. The UI pins the exact token/generation before reading and releases/unpins it afterward.
- The user explicitly selects an active output endpoint and confirms each test. The DAK host then routes the stereo PCM to that endpoint through the existing Windows WASAPI adapter.
- No device is opened automatically, no microphone capture occurs, and no background playback begins.

The binaural renderer is an algorithmic HRTF-style approximation, not a measured individualized HRTF database. The current hardware playback adapter is Windows WASAPI; other host platforms report that no route is available rather than claiming cross-platform audio output. This is an offline preview path, not yet a low-latency real-time compositor audio service.

## 3. Real process isolation

**Runner:** `native/security/duck-sandbox.py`.  
**Mora integration:** `desktop-native/src/innovation_hub.cpp`.

On Linux, Mora can launch a user-selected program through the existing Bubblewrap runner. It does not launch the program outside the sandbox if prerequisites fail.

- Bubblewrap uses `--unshare-all`, a new session, a private mount tree, private `/proc`, `/dev`, `/tmp` and `/run`, a cleared environment and no network namespace sharing.
- The selected workspace is mounted read-only by default. Read-write access is a separate explicit user choice.
- The executable and argument vector are passed directly to QProcess and Bubblewrap; no shell command is assembled or evaluated.
- Resource controls include wall-clock timeout, CPU time, address-space memory, file-size and process-count ceilings. The runner rejects values outside its hard limits (wall 3600 s, CPU time 600 s, memory 16 GiB, file size 4 GiB, process count 256).
- The Mora panel further constrains the interactive launch profile and exposes the live process output and stop action.
- If Python, Bubblewrap, the selected workspace or the DAK runner is unavailable, launch fails closed. Windows currently reports the Linux Bubblewrap provider as unavailable; there is no unsandboxed fallback.

This is namespace and rlimit isolation provided by the Linux host's Bubblewrap/user-namespace implementation. It is not yet an independent kernel security domain, a cgroup CPU bandwidth guarantee, a per-process disk quota or a Windows sandbox provider. The CPU percentage control in the planning card is advisory; the launched runner enforces CPU time, not a percentage share.

## 4. Authenticated Swarm handoff

**Service:** `desktop-native/src/swarm_peer_service.cpp` and `swarm_peer_service.hpp`.

- The user explicitly selects a local PEM certificate, an unencrypted PEM RSA/EC private key and the exact peer certificate to pin.
- Both sides use TLS 1.2 or later and verify the peer certificate chain. The client also verifies the host name against the certificate SAN. Both sides compare the peer's exact SHA-256 certificate fingerprint after the TLS handshake.
- On Unix, the private key must belong to the current user and be owner-readable only (mode 0600 or stricter). No private key is transmitted or stored in QSettings.
- The user manually starts a TCP listener or manually enters the peer's DNS name/IP and port. There is no broadcast, scanning, mDNS or automatic pairing.
- Each exchange is one length-prefixed JSON message, capped at 16 KiB. The schema has an exact field allowlist and contains only a message UUID, timestamp and UI profile (sleep mode, chameleon mode and remaining focus seconds).
- Files, paths, shell fragments, commands, executable names, credentials, model weights, window titles and application contents are not accepted by the receiver.
- Messages older than 24 hours or too far in the future are rejected. A bounded in-memory message-ID cache rejects recent replays.
- The receiver shows the metadata to the user; received settings are not applied automatically. The service acknowledges only after the receive callback returns.
- Closing Mora stops the sandbox process and the Swarm listener.

For a self-signed peer certificate, exchange the public certificate files/fingerprints out-of-band and create each certificate with a DNS/IP Subject Alternative Name matching the address that the other device will dial. A certificate used as a trust anchor should be a self-signed CA certificate. Keep the private key out of the exchange.

Example local certificate creation (run once on each device, replacing the name and SAN with that device's identity):

```sh
umask 077
openssl req -x509 -newkey rsa:3072 -sha256 -days 365 -nodes \
  -keyout mora-device.key -out mora-device.crt \
  -subj "/CN=mora-device" \
  -addext "subjectAltName=DNS:mora-device,IP:192.168.1.20" \
  -addext "basicConstraints=critical,CA:TRUE" \
  -addext "keyUsage=critical,digitalSignature,keyCertSign,keyEncipherment"
chmod 600 mora-device.key
openssl x509 -in mora-device.crt -noout -fingerprint -sha256
```

Each side selects its own certificate/key as the local identity and imports the other device's public certificate as the peer pin. The address used for the connection must match a DNS or IP entry in the peer certificate's SAN.

This is a manually initiated, one-shot metadata transport—not a general file sync, remote execution protocol, discovery mesh or continuous replication service.

## 5. Build and verification

The native Qt build includes the Continuum adapter, Qt Network TLS service and dedicated regression targets:

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel
ctest --test-dir build/desktop --output-on-failure
```

Relevant CTest targets:

- `mora-local-ai-model` — deterministic model priors, all four layout classifications, explicit feedback training, serialization and corruption rejection.
- `mora-spatial-binaural-dsp` — center/left/right localization, distance attenuation, PCM bounds and non-finite input rejection.
- `mora-spatial-audio-continuum-adapter` — spatial render, token/generation pin, release and unpin through DAK Continuum.
- `mora-swarm-message-policy` — exact-schema validation and rejection of file paths, extra fields, stale/invalid metadata and unsupported transport values.
- `mora-sandbox` Python unit tests — hard resource caps, Bubblewrap namespace flags, explicit workspace mount mode and no-shell argv handling.

The existing `.github/workflows/native.yml` builds the wlroots 0.19 compositor and runs its Meson tests. The native desktop workflow builds/tests the Qt 6 application on Linux and Windows and runs the sandbox policy suite on Linux.

A test target being wired into CI is not evidence that its build has passed. Check the run attached to the PR before treating any of these integrations as release-qualified.
