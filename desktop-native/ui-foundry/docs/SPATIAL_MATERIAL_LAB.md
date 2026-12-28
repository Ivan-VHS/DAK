# DAK UI Foundry — Spatial Material Lab

The optional **DAK Spatial Material Lab** adds a real Qt Quick 3D viewport next to the existing native UI Foundry workflow. It is not a 2D rectangle-depth simulation: the scene contains 3D models, a perspective camera, a directional light with real-time shadow mapping, a point fill light and a generated HDR environment light probe. The Gold/Graphite controls and roughness slider update the live PrincipledMaterial.

## Build

The existing C11 layout library and the current Qt Quick studio remain independently buildable. The 3D lab is a separate optional executable and is built only when Qt 6.4+ Quick Controls 2, Quick 3D and Quick 3D Helpers targets are available.

~~~sh
cmake -S desktop-native/ui-foundry -B build/ui-foundry -DBUILD_TESTING=ON
cmake --build build/ui-foundry --target dak-ui-spatial-preview
~~~

If the Quick 3D modules are missing, CMake skips the optional preview and leaves the current UI Foundry target unchanged. This avoids making an optional graphics feature a hard dependency for the OS/toolchain build.

## Boundary

This preview uses Qt Quick 3D's renderer and its metal/roughness PrincipledMaterial. It is a real 3D material scene, but it is **not yet the Reaper C17 mesh adapter or the Reaper Vulkan 1.3 backend**. The preview presently uses Qt's built-in primitives for the stage. The Reaper spatial mesh ABI must be connected by a separately tested native QQuick3DGeometry adapter before product controls are rendered from Reaper-generated bevel meshes.
