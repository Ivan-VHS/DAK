# NEXT-10: DuckOS rootfs, systemd and graphical session

## Outcome

Deliver a reproducible rootfs overlay and a LightDM session in which systemd user units supervise the native X11 compositor, loopback Mora server and Firefox kiosk client. Keep the host-backed desktop claim separate from the freestanding kernel/Wayland bring-up path.

## Known / Inferred / Unknown

- Known: rootfs/ did not exist; the image already installed LightDM, Xorg and Firefox ESR; the previous session script launched an unbuilt compositor binary and served mora/ rather than the actual web application in ecosystem/mora/.
- Known: native/mora-x11.c implements an X11 compositor/window manager and its --check mode validates the X extension set.
- Known: the wlroots compositor is a preview backend and the kernel README explicitly says DRM/KMS, process loading, VFS and input support are absent.
- Inferred: LightDM's authenticated Xsession plus systemd --user is the least disruptive supported graphical login path for the current live image.
- Known: C11 session supervisor and its regression tests compile and pass locally; nine configuration tests pass; systemd-analyze verifies the unit set using a temporary display-manager fixture.
- Known: local compositor compilation is blocked because the current tool runtime lacks X11 development headers/libraries; the live image package list includes the required packages.
- Unknown: a full QEMU graphical boot cannot be established without a freshly built ISO, the required Limine assets and an available display test environment.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Reconcile repository boot and desktop architecture | Inspect AGENTS, image hook, native desktop sources, package list and Mora assets | Repository inventory may expose an existing but incomplete path | High | Verified — repository review |
| 2 | Define the system/user service boundary | LightDM owns login; user units own display-bound processes; no root desktop | User manager may not be available if PAM/logind is misconfigured | High | Verified — unit design |
| 3 | Implement a C session preflight/supervisor | Strict C11 build and contract regression test; validate local DISPLAY and required files | Xauthority/environment import still depends on authenticated LightDM/PAM session | Medium | Verified — GCC warnings-as-errors and C tests passed |
| 4 | Compile the native X11 compositor from the image hook | Live-build compiles native/mora-x11.c with X11 Composite/Damage/Render/Fixes headers | This agent runtime lacks the X11 development packages; the image package list includes them | High | Blocked locally — compile must run in the Debian image build |
| 5 | Add rootfs system and user units | Nine configuration regressions plus systemd-analyze verify against a temporary service fixture | Final verification remains specific to the image systemd and LightDM alias | High | Verified — static unit verification passed |
| 6 | Correct the Mora asset staging | Hook copies ecosystem/mora/, catalog and optional theme into the served root | Browser-level rendering on a built image remains untested | Medium | Implemented — path contract regression passed |
| 7 | Integrate LightDM and live-build | Shell syntax check and configuration regression verify overlay install and target enablement | Full live-build chroot execution remains outstanding | Medium | Verified — hook syntax/configuration checks passed |
| 8 | Run C and configuration regression tests | session-test and 9 Python session tests pass; systemd unit fixture passes | The X11 binary and browser still need testing in the built image | High | Verified — all available local checks passed |
| 9 | Build and boot the live image | QEMU reaches LightDM and the Mora desktop on the declared X11 profile | Limine assets, complete chroot, QEMU and display stack were not available here | Low | Blocked — ISO/QEMU boot not run |
| 10 | Review and document exact platform boundary | Docs distinguish host X11 from kernel-native Wayland/DRM capability | Avoid overstating kernel completion | High | Verified — documentation and task record updated |

## Languages and ownership

- C11: hosted session preflight/supervisor and regression tests; DAK-owned native runtime boundary.
- systemd unit files / LightDM configuration: declarative OS service and login wiring.
- Python 3: bounded local HTTP readiness check before exec of the browser; no privileged behavior.
- POSIX shell: live-build glue only; it does not own session policy.

## Execution notes

The local C and configuration gates are complete. The remaining acceptance gate is a Debian live-build image and a QEMU graphical boot on a recorded machine profile. Do not mark the native Wayland path or kernel-native graphical boot as delivered by this task.
