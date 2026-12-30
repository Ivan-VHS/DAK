# Mora System Pulse

Mora System Pulse is the read-only resource overview embedded in the native Blackline System page.

## Scope

- CPU utilisation is calculated from two host counter samples. Windows uses GetSystemTimes; Linux reads the aggregate CPU line in /proc/stat.
- Physical memory uses GlobalMemoryStatusEx on Windows and MemTotal / MemAvailable from /proc/meminfo on Linux.
- Root-volume usage comes from Qt QStorageInfo.
- CPU and memory trends retain at most 48 samples each. The UI refreshes on a bounded 1.2-second timer.
- The panel does not scan processes, execute shell commands, modify services, change devices or send telemetry over the network.

## Trust boundary

The panel reports the current host session, not a kernel-launched DAK session. Kernel, network and GPU values are not fabricated: they remain marked as unavailable until their respective providers are connected. GPU details continue to live in the dedicated native hardware monitor.

## Verification

The native-host-telemetry-contract CTest target checks CPU counter deltas, zero-interval handling, counter regression, invalid idle deltas and bounded utilisation results. A live metric is shown only when a platform provider returns a valid sample.
