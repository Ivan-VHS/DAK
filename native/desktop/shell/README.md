# DAK native shell client

The native shell client is a Wayland xdg-toplevel application. It creates an EGL window surface backed by Wayland, binds an OpenGL ES 2 context and draws the DAK Mora workspace layout using GPU-driver-backed GLES clear/scissor operations.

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

This is a graphical bring-up client, not yet the complete DAK desktop shell. It has no text shaping, input actions, application launcher, settings backend, or accessibility layer. The wlroots compositor must also provide an output and a running backend. The current native kernel does not have DRM/KMS or a GPU driver, so this client can currently demonstrate hardware acceleration only when run on a suitable Linux host.

## Responsive layout contract

The preview derives its geometry from the C11 `shell_layout.c` contract. The content area uses two cards below 960 logical pixels, three from 960 to 1279, and four from 1280 onward. The resolver enforces the window's 800×520 minimum, bounds dimensions to 16384, rejects invalid geometry without modifying the caller's output, and is covered by the Meson test target `native shell layout contract`.

The preview palette is aligned with Mora's DAK black / white / yellow theme. This remains a visual bring-up only: there is still no text shaping, keyboard or pointer action handling, application launcher, settings backend, or accessibility tree. These limitations are explicit rather than simulated with decorative controls.
