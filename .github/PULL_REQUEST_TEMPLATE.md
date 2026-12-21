## User outcome

What does a user or maintainer need to accomplish, and what observable result does this PR deliver?

## Scope and ownership

- **Affected surface:** boot/kernel, Reaper contracts, native desktop, application, reference preview, build/release, federation, documentation, or other.
- **Smallest coherent change:** describe what is added, changed or removed and why this boundary is sufficient.
- **Owning repository/module:** identify the source of truth and any consumers.
- **Related work:** link issues, PRs and cross-repository contracts; state merge order for dependent changes.

## Architecture and compatibility

- [ ] New DAK-owned system/application behavior uses Reaper as the native language, or the reason for an existing low-level/platform-specific implementation is documented.
- [ ] Boot, kernel, ABI, DABI64, application manifest and runtime boundaries are explicit where affected.
- [ ] Public contracts are additive or versioned; compatibility effects are described.
- [ ] No implementation is duplicated in a second layer without a documented ownership boundary.
- [ ] Planned, prototype, host-side, reference-preview and implemented capabilities are clearly distinguished.

## User experience (when applicable)

- [ ] The entry point is organized around the user's intent, object and expected outcome.
- [ ] Duplicate routes to the same operation are consolidated or justified as accessible shortcuts to one canonical behavior.
- [ ] Expert controls remain available through progressive disclosure.
- [ ] Keyboard access, visible focus, labels, contrast, localization and responsive behavior are checked.
- [ ] Context adaptation does not silently change permissions or action semantics.

## Safety, permissions and resources

- [ ] Privileged actions, hardware/device access and external side effects are explicit.
- [ ] Driver installation/loading, firmware changes, destructive operations and host mutation are never implicit.
- [ ] Inputs, memory, time, concurrency and artifact sizes are bounded where relevant.
- [ ] Offline/read-only behavior and external network dependencies are stated.
- [ ] Cancellation, rollback or recovery behavior is documented where applicable.

## Verification and evidence

List exact commands and link the relevant CI runs or artifacts. Mark anything not run as pending; do not imply that CI passed before it has.

- [ ] Reaper syntax, type/effect, IR/Span, ABI or runtime checks pass where affected.
- [ ] Native build, unit, integration and regression checks pass for affected components.
- [ ] Negative, boundary and failure-path behavior is tested.
- [ ] Cross-repository contracts and compatibility checks pass where affected.
- [ ] Documentation, examples and release claims match the verified implementation.

## Delivery and recovery

- [ ] No direct push or force-push to `main`.
- [ ] Workflow permissions are least-privilege; jobs have bounded time and resource budgets.
- [ ] The PR is a single independently reviewable change.
- [ ] The exact head SHA has complete required checks and independent human approval before merge.
- [ ] Rollback, migration or recovery steps are recorded.

## Honest implementation status

State what is **implemented and verified**, what is **partially implemented**, what remains **planned**, and what could not be tested. List known limitations explicitly.
