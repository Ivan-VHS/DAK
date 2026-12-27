# OPlague · MORA Device Workbench 2026

## Product boundary

OPlague is a local, read-only device inventory and evidence workbench. MORA changes presentation, not the hardware contract: scan, inspect and export evidence remain the supported operations. Driver, firmware, device configuration, kernel and ring-0 mutations remain unavailable unless separately specified and authorized by the product's security architecture.

## Screens

- **Overview & Pulse:** actual inventory counts, scan status, evidence completeness and warnings. Unknown values stay unknown; no synthetic hardware metrics.
- **Bus Topology:** PCI/PCIe/USB graph and node selection, with a stable details inspector.
- **UDRV Unifier / Package Forge:** explicit source selection, manifest review, build and integrity verification for data-only bundles.
- **Driver Evidence:** signed/verified/invalid/unknown states, source references, timestamps and checksums.
- **Latency Lab:** only real provider data; unsupported ETW measurements remain N/A.
- **Settings:** MORA Dark/Light, reduced motion, text scale and accessibility.

## Visual system

Smoked charcoal and walnut surfaces; brushed blue-silver for primary inspection actions; coral danger; warm porcelain for the light theme. The same 8 px grid, 44 px targets, 2 px focus and tactile hover/pressed states apply. The native Slint workbench remains responsive from a 900 logical-pixel window width; on compact windows, the inspector and secondary panels are expected to move to stacked layouts rather than hide data.

## Native architecture

The Slint tree is the native view layer. Rust application services and `oplague-core` own device inventory, hardware adapter and evidence state. UI callbacks request only the declared read-only scan/export and safe bundle operations; they do not call arbitrary shell commands or privileged hardware interfaces.

## Motion and accessibility

Uptown easing is limited to navigation/selection; it is not applied to scanning, evidence state or package integrity checks. Reduced-motion removes non-essential animation. Focus and status are visible independently of color.
