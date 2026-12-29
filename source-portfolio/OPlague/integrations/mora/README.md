# OPlague — DAK Desktop registration

**Status:** registration metadata only.  
**Purpose:** optional discovery of the OPlague read-only inspection workbench from the DAK host desktop.

## Manifest contract

`manifest.json` follows the versioned DAK host-desktop application manifest and references the existing `oplague_app.py` compatibility entry point through Python 3.

This is a declaration, not an active OS launcher. It does not change OPlague's read-only design, request device permissions, install drivers or execute driver packages. The DAK browser reference preview cannot start native processes; the Qt 6 host-native shell does not execute manifest command strings or provide a process broker.

The declared UI can inspect saved data on supported Python/Tkinter platforms. Full live Plug-and-Play inventory depends on Windows and PowerShell and remains subject to OPlague's own feature matrix.

## Local compatibility launch

From the repository root:

~~~sh
python oplague_app.py
~~~

The correctly spelled `oplague_app.py` entry point delegates to the existing implementation module.

## Security boundary

A future native application broker must validate the manifest, resolve the entry point within a trusted OPlague installation, invoke an approved runtime directly, avoid shell interpolation and require explicit first-launch approval. OPlague remains read-only: DAK integration must not add driver installation, package execution or device mutation.

Project: [Ivan-VHS/OPlague](https://github.com/Ivan-VHS/OPlague). Project author/developer: Ivan-VHS.

## Mora window profile

See [window-profile.v1.json](window-profile.v1.json). The workbench adapts the sample's focus and contextual-window idea to a read-only inventory: device/driver records remain primary, while provenance, provider limitations and signature evidence live in the context panel. Refresh is user-triggered. Mora does not gain driver installation, package execution, privileged writes or background hardware polling. The profile remains **specified, not activated**.
