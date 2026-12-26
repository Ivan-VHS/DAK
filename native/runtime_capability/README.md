# Duck Runtime Capability Completion

RCC is Duck's bounded on-demand completion path: detect a missing capability after a user action, generate a reviewed artifact, build and verify it, attach it to the running user-space host and resume the action without a reboot when the contract permits.

The first vertical slice is wired into Mora's audio panel. Clicking **Достроить расширенные настройки** generates a C11 extension with six headphone preference controls, compiles it as a user-space shared module, checks ABI v1 and attaches the controls into the active Mora session. Values are stored in the user's profile.

This first slice does not claim that physical ANC, equalizer, spatial sound, sidetone or sample-rate changes are active. Those require a real audio service and a driver that advertises and enforces each capability. RCC never loads generated code into the kernel.

See the full architecture and acceptance criteria in docs/runtime/DUCK_RUNTIME_CAPABILITY_COMPLETION_V1.md.
