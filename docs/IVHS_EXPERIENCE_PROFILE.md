# Duck — IVHS Experience Profile

**Product role:** operating-system foundation, native platform contracts and Mora desktop shell.  
**Repository locator:** [Ivan-VHS/DAK](https://github.com/Ivan-VHS/DAK).  
**Shared authority:** [IVHS Design System 2027](https://github.com/Ivan-VHS/Reaper/blob/chore/ivhs-experience-system-2026-12/docs/IVHS_DESIGN_SYSTEM_2027.md).

## Experience direction

**System Deck.** Duck uses the shared Noir / white / signal-yellow foundation for system surfaces, settings, boot/installer identity and the Mora desktop shell. Mora remains the name of the desktop environment; it is not a second name for the operating system.

## Local rules

- The only user-facing operating-system name is **Duck**. Do not use DAK, Dak OS, DAK OS, Dac or other variants as product names.
- The GitHub repository slug **DAK**, stable dak_* identifiers, boot contracts and historical paths may remain technical compatibility locators. Do not rename them in a visual/documentation pass.
- Preserve the distinction between the experimental x86_64 kernel, host-side desktop, browser preview and mobile PWA. A UI preview is not proof of a booted kernel desktop.
- Yellow marks selected system actions, focus and active navigation. Warnings, failures and permission states keep explicit semantic treatment.
- Keep privileged/system-changing operations behind clear authorization, exact scope, confirmation and post-operation verification.
- Preserve Mora, DuckID, Illidia and other separately named application identities.

## Primary composition

Mora desktop shell with restrained top-level system navigation, a clear desktop/workspace area, concise status surfaces and task-focused settings/Control Center views. Boot, installer, kernel and host-app surfaces share labels and tokens but remain honest about their execution layer.

## Do not

Do not perform global string replacement over ABI names, boot records, persistent paths, package IDs or migration shims. Do not represent host-side functionality as kernel-native capability.
