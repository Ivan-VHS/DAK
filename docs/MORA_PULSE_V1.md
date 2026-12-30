# Mora Pulse v1

Mora Pulse is the compact, native status entry point in the BLACKLINE dock. It reduces the distance between the desktop shell and the System page while keeping the shell honest about which machine and execution layer it can observe.

## Current host-side slice

The Qt desktop can observe only its host process environment. The status button reports:

- the current host operating system, kernel version and architecture;
- the host root filesystem's free-space percentage when the provider returns a valid reading;
- the host's reported logical CPU thread count;
- the explicit fact that native DAK kernel telemetry and the native service bus are not attached to this host preview.

The root filesystem is sampled every five seconds. Storage thresholds are semantic: above 15% free is healthy, 6–15% is a warning, and 0–5% is critical. An absent or invalid reading remains UNKNOWN; it is never converted to a healthy state.

## Interaction and trust boundary

Activating the button opens the existing System page. Its tooltip provides the current snapshot and states that this is a read-only host diagnostic, not a kernel-launched DAK session. Mora Pulse does not change host services, mounts, devices, power settings, packages, or kernel state.

Native kernel and service-bus readings remain NOT ATTACHED until versioned DABI64/service providers are registered and qualified. Host metrics must never be relabelled as native DAK telemetry.

## Implementation

- desktop-native/src/mora_pulse.hpp
- desktop-native/src/mora_pulse.cpp
- desktop-native/src/blackline_shell.cpp
- desktop-native/src/blackline_shell_services.cpp
- desktop-native/tests/test_mora_pulse.cpp

Build and run the focused test with the regular desktop-native CMake build:

~~~sh
cmake -S desktop-native -B build/dak-desktop-native -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target dak-mora-pulse-tests dak-desktop
ctest --test-dir build/dak-desktop-native --output-on-failure -R native-mora-pulse
~~~

The test covers healthy, warning, critical, unknown and out-of-range storage readings, plus the UI's provider-disclosure contract.
