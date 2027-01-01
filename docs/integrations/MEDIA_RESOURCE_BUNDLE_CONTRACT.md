# Application media-resource bundle contract

DAK's task-specific contribution is limited to resource packaging and filesystem boundaries. DAK does not gain a game-specific voice engine or an audio playback service from this contract.

## Bundle layout

Application-owned media assets live beside the installed application under a declared relative resource root. Potreby's current resource key is assets/audio/voices/; the executable resolves this root relative to its own installed directory, never relative to the caller's working directory.

## Installer rules

- Preserve the directory tree and file bytes.
- Validate the archive manifest and SHA-256 inventory before installation.
- Reject absolute paths, traversal, symbolic links and members outside the declared prefix.
- Install only into the owning application's resource directory.
- Keep package absence non-fatal for optional resources; the consuming application decides its fallback.
- Do not register codecs or create system-wide media associations.

This contract helps DAK package application data safely while keeping the system layer independent from Potreby's presentation implementation.
