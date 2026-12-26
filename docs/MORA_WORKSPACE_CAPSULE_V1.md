# Mora Workspace Capsule v1

## Purpose

Mora Workspace Capsule is a small, portable profile for the native Mora desktop shell. It captures the selected workspace, validated Blackline design profile, wallpaper mode, interface scale and two accessibility preferences. A capsule can be exported from one host desktop and imported into another without copying private user data.

The feature is deliberately narrower than a system backup. It does not restore applications, files, credentials, network state, drivers, packages, boot settings, kernel configuration or machine identity.

## Format

The file is UTF-8 JSON with schema \`dak.mora.workspace-capsule.v1\`, version \`1\`, and product \`DAK\`.

\`\`\`json
{
  "schema": "dak.mora.workspace-capsule.v1",
  "version": 1,
  "product": "DAK",
  "created_at": "2026-12-27T00:00:00.000Z",
  "settings": {
    "workspace": "DEV",
    "profile": "dev-console",
    "wallpaper": "midnight",
    "scale": "125%",
    "high_contrast": true,
    "reduced_motion": true
  }
}
\`\`\`

Allowed workspaces: \`DAK\`, \`DEV\`, \`AUDIO\`, \`GAMES\`.

Allowed wallpaper modes: \`profile\`, \`carbon\`, \`midnight\`, \`amber\`, \`dynamic\`.

Allowed scales: \`90%\`, \`100%\`, \`110%\`, \`125%\`, \`150%\`. The design profile ID must be a lowercase slug and is separately resolved against the installed, validated Blackline profile registry before import is applied.

The reader rejects unknown fields, unsupported schema/product versions, invalid types, unsupported values, invalid timestamps and files larger than 16 KiB.

## User flow

1. Open Mora **Settings**.
2. Choose **Export Profile** to atomically write a portable JSON capsule.
3. On another Mora host, choose **Import Profile**.
4. Review the proposed workspace, visual profile and preferences.
5. Confirm explicitly. The desktop updates the local profile settings and applies the selected visual profile.

Cancelling the confirmation leaves the active settings unchanged. An invalid profile is rejected before settings are written.

## Safety and consistency

- The capsule contains only the six declared presentation/workspace fields.
- No secrets, host usernames, host paths, application data, external resources or user files are collected.
- Import does not execute code, install packages, enable services, change privileges or touch kernel/driver/boot state.
- The import dialog is an explicit approval boundary, not an automatic restore.
- Files are bounded to 16 KiB and parsed against a strict allow-list schema.
- Export uses \`QSaveFile\` with direct-write fallback disabled.
- Import stages a known key set in \`QSettings\`; on a persistence error, the previous values are restored.
- A saved capsule is portable configuration, not proof that the target machine supports any hardware feature.

## Verification

The native contract test is built as \`dak-workspace-capsule-tests\` and registered with CTest as \`native-workspace-capsule\`.

\`\`\`sh
cmake -S desktop-native -B build/dak-desktop-native -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/dak-desktop-native --target dak-desktop dak-workspace-capsule-tests --parallel
ctest --test-dir build/dak-desktop-native --output-on-failure -R native-workspace-capsule
\`\`\`
