# Mora ↔ Duck Native Graphics Session v1

**Status:** session contract and Qt Wayland entry path implemented; DAK-kernel display/input providers and a kernel-owned interactive session are not yet implemented.  
**Owner:** DAK / Mora  
**Contract:** `dak.native-session.v1`

## Goal

Mora remains the single desktop shell, but its presentation must not be coupled to the host operating system's window manager. In the Duck-native session, Mora is a Wayland client of the DAK compositor and opens as the full-screen desktop surface. The compositor owns output, seat, focus and surface composition. The host-preview adapter remains an explicitly separate development path.

The application catalogue, workspace model, Mora UI and application semantics stay above this boundary. They must not depend on X11, Win32 HWND management, the host's desktop shell or host screen enumeration.

## Runtime graph

```text
Duck kernel
  ├── native display provider ── buffers / modes / presentation
  ├── native input provider ──── keyboard / pointer / seat events
  ├── memory + synchronization + IPC + process services
  └── capability broker
           │
           ▼
  DAK session supervisor / Service Yard
           │ starts and owns lifecycle
           ▼
  DAK compositor ── private Wayland socket
           │
           ├── Mora (Qt Wayland client, full-screen shell surface)
           └── allowlisted native applications (Wayland clients)
```

The host preview graph is deliberately different:

```text
Host OS / host display server → Qt host adapter → Mora preview
```

A host preview is not evidence that the Duck kernel owns the screen, input devices or session lifecycle.

## Session handoff

The session supervisor creates a private per-user runtime directory and starts the DAK compositor before Mora. It passes the following environment to Mora:

| Variable | Required value | Owner / purpose |
|---|---|---|
| `DAK_SESSION_MODE` | `duck-native` | Selects the strict Duck session path. |
| `DAK_DISPLAY_OWNER` | `duck` | Attests that the active output provider belongs to Duck. |
| `DAK_INPUT_OWNER` | `duck` | Attests that the active seat/input provider belongs to Duck. |
| `DAK_COMPOSITOR_OWNER` | `duck` | Attests that the Wayland compositor is the DAK session compositor. |
| `XDG_RUNTIME_DIR` | Absolute private session directory | Location of the session socket. |
| `WAYLAND_DISPLAY` | `wayland-duck-0` (or another safe socket basename) | Compositor socket name, relative to `XDG_RUNTIME_DIR`. |
| `DAK_SESSION_ALLOW_HOST_FALLBACK` | unset or `0` | Host display fallback is forbidden. |
| `DISPLAY` | **unset** | X11 must not be visible to the native session. |
| `QT_QPA_PLATFORM` | forced to `wayland` by Mora | Prevents implicit XCB/host-window fallback. |

The compositor supports an explicit socket basename through `DAK_WAYLAND_SOCKET`; when absent it retains automatic socket naming for existing preview workflows.

Mora is started with:

```sh
dak-desktop --duck-native-session --root /system
```

Before constructing `QApplication`, Mora validates the versioned C11 session contract, rejects any visible host `DISPLAY`, requires Duck ownership of display/input/compositor providers and forces Qt's Wayland QPA plugin. After Qt initializes, Mora verifies that the selected platform is actually `wayland`. A missing Wayland plugin or server is a hard startup error, never a request to fall back to the host window system. The shell opens full-screen in this mode.

## C contract

`native/desktop/session/native_session_contract.h` defines `dak.native-session.v1`. It checks:

- ABI version and exact structure size;
- absolute runtime directory and a safe Wayland socket basename;
- Duck ownership of display, input and compositor providers;
- absence of a host display and prohibition of host fallback.

Host preview uses the separate `DAK_NATIVE_SESSION_MODE_HOST_PREVIEW` mode and may use host-owned providers. The contract is deliberately a launch/configuration contract, not a security credential. Provider ownership must be supplied by the trusted session supervisor and enforced by the native capability broker; process environment variables alone do not grant device access.

## Compositor and future kernel providers

The current `native/desktop/compositor` is a wlroots 0.19 Wayland compositor with an EGL/GLES rendering path, scene/output handling and an input seat. Its current backend is selected through wlroots' Linux backend discovery. It is useful for the host-native and direct-DRM bring-up stages, but it is **not** a DAK-kernel graphics driver and cannot run on the current Stage 1 kernel as-is.

The Duck-native provider boundary must supply, before the session is promoted:

1. output discovery, mode negotiation and hotplug lifecycle;
2. bounded buffer allocation/import, format/modifier negotiation and presentation completion;
3. input seat discovery, keyboard/pointer events, keymap and focus-safe device removal;
4. monotonic frame timing, synchronization/fences and bounded event delivery;
5. process creation, IPC, memory mapping and teardown under DABI64;
6. explicit display/input capabilities enforced by the kernel and Capability Broker;
7. service supervision, compositor health, crash recovery and session restart.

The compositor must consume those providers through a DAK-owned backend adapter. It must not silently select the host X11 or Wayland backend in Duck-native mode. A Linux DRM backend is a useful hardware bring-up adapter, but it is not the final Duck kernel ABI.

## Ownership rules

- Duck kernel owns hardware, memory safety, interrupts, process and capability enforcement.
- Native display/input providers own device lifecycle and report only validated state.
- DAK compositor owns surfaces, focus, output composition and Wayland socket lifetime.
- Mora owns desktop navigation, launcher, workspaces, shell chrome and system presentation.
- Applications own their domain logic and present surfaces through the compositor.
- The session supervisor owns startup order, environment handoff, health and shutdown.
- The host adapter is development/compatibility infrastructure only. It is never a dependency of the Duck-native runtime path.

## Promotion gates

| Gate | Evidence required | Current maturity |
|---|---|---|
| Mora Wayland entry | Qt Wayland QPA selected, full-screen surface, no X11 fallback | Implemented in source; needs CI/runtime verification with a live DAK compositor |
| Stable session handoff | Versioned C11 contract and negative tests | Implemented; host contract tests |
| Explicit compositor socket | Configurable Wayland socket basename | Implemented in source; needs compositor build/runtime test |
| DAK-owned compositor lifecycle | Session Yard starts/stops compositor without host systemd | Specified |
| Native output/input providers | DAK device/driver ABI, KMS-equivalent output and seat events | Not implemented |
| Duck-kernel user session | Process/syscall/VFS/memory/IPC/capability path plus interactive QEMU/hardware session | Not implemented |

Do not mark the desktop as a kernel-owned Duck session until the last three gates have reproducible target-specific evidence.
