# DAK Anthem BLACKLINE Shell

This directory contains the responsive HTML/CSS/JavaScript shell surface for the
DAK Anthem mobile operating system. It is independent from Mora desktop.

## Run

Open index.html in a modern browser or serve this directory with a local static
server. No build-time dependency or remote asset is required.

## Surfaces

- Today / local workspace
- Application cabinet for the DAK repository federation
- Control Center provider-state surface
- Theme and accessibility preferences

## Trust boundary

This is a shell UI preview, not a mobile firmware image. Hardware controls remain
unavailable until a trusted native provider connects. The app cabinet reports
that launch providers are offline; it does not start host processes, execute
commands, grant permissions, or fabricate CPU, battery, temperature, radio,
or storage values.

The native shell admission contract is in the mobile-dak native layer and the
policy mirror is in the DAK kernel Reaper source. Kernel/session services must
recheck caller identity, active epoch and capability handles before any effect.
