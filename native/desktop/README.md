# DAK native desktop

The native desktop contains a wlroots Wayland compositor and a separate EGL/GLES shell preview client. The live-build image currently uses the existing native X11 compositor/window manager with the Mora web shell, because the bring-up kernel does not yet own DRM/KMS, seat input or a GPU driver.

## Supported live graphical session

The Debian live-build image installs LightDM/Xorg and the DuckOS Mora Xsession. Its session supervisor is a hosted C11 executable (native/desktop/session/) that validates the local display and installed application files, starts the duckos-session.target systemd user target, and remains alive until a required desktop service exits.

The user target supervises:

- duckos-mora-web.service: read-only static Mora files served only on 127.0.0.1:8760;
- duckos-mora-compositor.service: the native X11 compositor/window manager, with an X extension preflight;
- duckos-mora-browser.service: Firefox ESR in kiosk mode after the Mora endpoint responds successfully.

The complete rootfs, login and service wiring is described in [GRAPHICAL_SESSION.md](../../docs/desktop/GRAPHICAL_SESSION.md).

Build and test the native session boundary:

    make -C native CC=gcc session session-test x11-compositor

## Wayland compositor preview

The compositor uses wlroots 0.19 to create a Wayland server, initialize output rendering and manage xdg-shell surfaces. It delegates DRM/KMS and input backends to wlroots on the Linux host.

    meson setup native/desktop/compositor/build native/desktop/compositor
    meson compile -C native/desktop/compositor/build
    WLR_RENDERER=gles2 native/desktop/compositor/build/duckos-compositor

The shell preview is a native Wayland xdg-toplevel client in shell/. It creates a wl_egl_window, initializes EGL, binds an OpenGL ES 2 context and draws the workspace panels through GLES. It reports GL_VENDOR, GL_RENDERER and GL_VERSION so a software renderer is not mistaken for hardware acceleration.

```sh
meson setup native/desktop/shell/build native/desktop/shell
meson compile -C native/desktop/shell/build
native/desktop/shell/build/duckos-shell
```

## Shared native visual profile

The kernel, Qt host desktop and EGL/GLES shell preview consume one immutable C11 MORA appearance contract from `foundation/mora_visual_profile.h`. It supplies the canonical dark/light palettes, spacing, interaction targets, radii, motion limits and a small material-depth budget. The boot framebuffer validates and paints with this profile; the host renderers apply the same tokens to their own surfaces.

Run the platform-independent profile check with:

    make -C native visual-profile-test

The contract is freestanding and does not bring Qt, Wayland or GPU libraries into the kernel. It is a shared appearance API, not evidence of a complete kernel-owned desktop session. UI Foundry exposes it through the native Qt bridge; QML material controls and the dark/light switch do not maintain a separate palette.
 
## Platform boundary

The live X11 path is a working host-backed desktop session, not a kernel-native desktop. The current kernel still lacks process loading, VFS, scheduling, DRM/KMS, input routing and GPU drivers. The wlroots/EGL path is an independent preview requiring a host with a suitable libseat/DRM or nested backend; it is not enabled as the default login session and does not imply that the DuckOS kernel provides GPU acceleration.


## DAK Nexus system cursor integration

The shared cursor contract lives in `include/dak/desktop/cursor_provider.h` and
is implemented by the C11 desktop core. The live X11 Mora session loads the
selected Xcursor files, assigns the default cursor to the root/window surfaces,
and re-reads `~/.config/dak/cursor.conf` on SIGHUP. The browser service and
compositor service import `~/.config/dak/cursor.env`, while the Settings Center
updates the user manager environment for newly started applications.

The separate wlroots preview exposes the pointer seat and cursor-shape-v1
protocol. Standard named shapes are mapped through the same DAK cursor provider
and Xcursor theme IDs. Client-supplied custom cursor surfaces remain client
owned by design.

The live X11 path is the currently packaged session. The wlroots compositor
continues to be a separate host-backed preview; neither path implies that the
bring-up kernel's USB HID transport or GPU/DRM driver is complete.
