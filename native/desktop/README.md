# DAK native desktop prototype

This directory contains an experimental wlroots compositor and a separate Wayland EGL/GLES shell-preview client. It is distinct from the current Qt 6 host-native Mora application and from the legacy browser reference preview.

## Supported live graphical session

The compositor uses wlroots 0.19 to create a Wayland server, initialize output rendering and manage xdg-shell surfaces. It delegates DRM/KMS and input backends to wlroots on the Linux host.

```sh
meson setup native/desktop/compositor/build native/desktop/compositor
meson compile -C native/desktop/compositor/build
```

Run it from a local graphical session with the seat and DRM permissions required by the host's libseat setup:

```sh
WLR_RENDERER=gles2 native/desktop/compositor/build/duckos-compositor
```

The output executable retains its historical name. It is a host-side prototype, not a freestanding DAK kernel service.

## GPU-backed shell client

The shell preview is a native Wayland xdg-toplevel client in `shell/`. It creates a `wl_egl_window`, initializes EGL, binds an OpenGL ES 2 context and draws workspace panels through GLES. It reports GL_VENDOR, GL_RENDERER and GL_VERSION so a software renderer is not mistaken for hardware acceleration.

```sh
meson setup native/desktop/shell/build native/desktop/shell
meson compile -C native/desktop/shell/build
native/desktop/shell/build/duckos-shell
```

The client requires Wayland client/wayland-egl, wayland-protocols and scanner, EGL and GLESv2 development files. It must run inside a Wayland session.

Known software renderer names are reported as software. Other renderer names are only reported as active EGL/GLES drivers; check the actual GPU device and driver before claiming hardware acceleration.

Run the platform-independent profile check with:

This is a graphical bring-up prototype, not the current Mora host-native shell and not a completed kernel-owned DAK desktop. It currently draws graphical panels but has no text shaping, input actions, application launch service, accessibility layer or settings backend.

The DAK bring-up kernel still has no PCI enumeration, DRM/KMS, GPU memory management, command submission, firmware loader, IOMMU integration or vendor GPU driver. The EGL/GLES path can only use host Mesa/DRM on a suitable Linux host; it is not GPU acceleration provided by the DAK kernel.

The [root README visual gallery](../../README.md#mora-and-ecosystem-ui-gallery) distinguishes existing browser-preview and federated-workbench captures. It does not contain a verified screenshot of this compositor prototype or the newer Qt Mora shell.
