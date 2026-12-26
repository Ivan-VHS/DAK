# Mora Spaces v1

Mora Spaces replaces the native shell's four fixed workspace cards with a persistent context manager.

## Included

- Four protected defaults: DAK, DEV, AUDIO and GAMES.
- Up to twelve user-created spaces with a name, description and checked-in Blackline appearance profile.
- Create, rename, activate and remove custom spaces from the native Workspaces page.
- Ctrl+Alt+Left and Ctrl+Alt+Right cycle through available spaces.
- The active context is displayed in the shell sidebar and written to a versioned JSON store.
- Each activation applies the selected visual profile and records a local notification.

## Persistence and validation

The default store is mora/workspaces.v1.json below the application configuration directory. Writes use QSaveFile for atomic replacement. The schema id is mora.workspace-store.v1.

Names are case-insensitively unique, limited to 40 characters and reject path separators and control characters. Descriptions are limited to 180 characters. Appearance profiles must match one of the ten checked-in Blackline profile ids. Built-in spaces cannot be renamed or removed.

A malformed or unsupported file causes a visible warning and a read-only fallback to the four built-in spaces. The original file is not overwritten.

## Capability boundary

These are local native-shell profiles, not compositor-managed virtual desktops. Switching spaces does not launch applications, restore processes, move windows between kernel sessions, change devices or grant capabilities. App launch remains an explicit action through the existing catalogue.

## Verification

The native-mora-workspace-manager CTest target covers defaults, field validation, persistence and reload, activation, edit, protected built-ins, capacity limits and corrupt-file preservation.
