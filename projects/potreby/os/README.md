# Duck host registration contract

This manifest describes the Potreby host-module contract: ABI, system and user-data roots, controller/render/audio capabilities, replay dispatch, foreground scheduling hint, and atomic-slot update metadata.

The inspected repository exposes the DAK Game Engine library, but no Duck shell registrar or standalone game-window API. The manifest is therefore a validated integration contract, not evidence that Duck has already registered or launched an interactive window. The host still needs to consume the manifest and implement that lifecycle.

Only `.rpl` is registered because a versioned replay reader/writer now exists. `.fmod` and `.fpal` remain disabled until safe validators/importers exist.
