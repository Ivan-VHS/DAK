## Change

### Summary

<!-- State the subsystem change and the observable behavior. -->

### Ownership and boundary

- [ ] Reaper policy/source, native boot/kernel, host tooling, desktop, schema/data or peer integration is identified.
- [ ] Kernel enforcement is not claimed from a Reaper reference contract or a host-side test.
- [ ] Host desktop and browser reference remain distinct from a DuckOS kernel-owned user session.
- [ ] Imported peer code remains in its declared user-space/host boundary.

### Compatibility and safety

- [ ] ABI, schema, manifest, boot protocol or image compatibility impact is stated.
- [ ] Bounds, failure behavior, rollback and resource limits are documented where relevant.
- [ ] No hidden network access, driver installation, firmware flashing or device mutation was added.
- [ ] Third-party pins, license notices and provenance are preserved.

### Evidence

- [ ] CTest / native build results are listed with exact commands.
- [ ] Reaper contract and Node tests are listed where relevant.
- [ ] QEMU BIOS/UEFI evidence is included for boot-path changes.
- [ ] Schemas and representative valid/invalid fixtures are updated.
- [ ] `docs/IMPLEMENTATION_STATUS.md` and the repository layout/capability contracts are updated when status changes.

### Review readiness

- [ ] Conventional Commit messages are used.
- [ ] The PR is focused and does not introduce placeholder directories or duplicate canonical contracts.
- [ ] All required CI checks pass, or every failure and its ownership are explained.
