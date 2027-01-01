# DAK native Wayland shell-preview client

The client is a Wayland xdg-toplevel application. It creates an EGL window surface backed by Wayland, binds an OpenGL ES 2 context and draws an experimental workspace layout using GLES clear/scissor operations.

Build with the Meson project in this directory:

```sh
meson setup build .
meson compile -C build
```

Required development packages include Wayland client, wayland-egl, wayland-protocols, wayland-scanner, EGL and GLESv2.

Run inside a Wayland session:

```sh
./build/duckos-shell
```

The executable retains its historical name for compatibility. At startup it prints GL_VENDOR, GL_RENDERER and GL_VERSION. Known software renderers such as llvmpipe, softpipe, swrast and SwiftShader are labelled as software. Other renderers are reported as active EGL/GLES drivers; the actual device and driver must still be checked before claiming hardware acceleration.

This is a graphical bring-up client, not the current Qt 6 host-native Mora application and not a complete kernel-owned DAK interface. It has no text shaping, input actions, application launcher, settings backend or accessibility layer. The wlroots compositor must provide an output and running backend. The DAK kernel does not yet have DRM/KMS or a GPU driver, so this client currently demonstrates accelerated rendering only when run on a suitable Linux host.
