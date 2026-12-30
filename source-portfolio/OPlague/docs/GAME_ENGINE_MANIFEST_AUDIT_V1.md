# DAK Game Engine Manifest Audit v1

**Language:** OPL v1 (`.opl`)  
**Repository:** OPlague  
**Mode:** read-only static configuration inspection  
**Status:** executable audit example and regression tests

## Purpose

The versioned game-engine manifest at `contracts/game-engine/subsystems.v1.json` is inspected through OPL's existing `inspect config` and typed scalar accessors. The audit checks the manifest identity, declared capacity limits, non-mutation/offline safety flags and all twelve subsystem maturity identifiers against the canonical DAK contract.

## Scope boundary

OPL remains a read-only inspection language. It does not execute game scripts, load native libraries, inspect live devices for the game runtime, authorize device access, compile shaders, run Vulkan, or start services. It verifies declared configuration evidence only. A passed manifest audit is not proof that the described subsystem or hardware backend is operational.

## Verify

```sh
python -m oplague.lang check game-engine-audit.opl
python -m oplague.lang run game-engine-audit.opl
python -m unittest tests.test_game_engine_manifest_audit -v
```

The negative test flips the no-device-mutation flag and expects OPL runtime validation to reject the manifest.
