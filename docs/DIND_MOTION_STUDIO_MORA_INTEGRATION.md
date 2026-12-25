# DIND Motion Studio in Duck / Mora

## Discovery

Mora registers DIND Motion Studio under `ecosystem_workbenches` with the stable ID `dind-motion-studio-workbench`. The Python host launcher exposes a separate fixed allowlist ID, `dind-motion-studio`, and only resolves the hard-coded module `dind_motion.ui` under the restored DIND package folder.

## Install and launch

Clone DIND beside the Duck repository or configure its repository path in the local Mora workspace settings. Restore the pinned archive:

```sh
cd DIND
python tools/restore_motion_studio.py
```

Install Python package requirements from the restored source folder; Blender, FFmpeg and FFprobe are external local tools. Open the DIND Motion Studio card in Native Mora and explicitly choose **Открыть в Native Mora**.

The browser-only Mora preview is panel-only unless it is served by the loopback Native Mora host. It does not execute renderer commands itself.

## Capability boundary

The workbench uses only the selected project root and explicit local rendering. No kernel privilege, driver installation, arbitrary shell, unrestricted filesystem or remote inference is granted. DIND remains the project and rendering owner; Duck owns OS authority and the launcher boundary.

## Readiness

This PR adds a versioned workbench catalogue entry, a native-host allowlist and an explicit Mora launch action. It does not include Blender, FFmpeg, GPU drivers or user scenes, and it does not claim a validated 8K render on every machine.
