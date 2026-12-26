# Duck Type Foundry 150 — integration

This is an optional, locally bundled font collection. It does not silently change Duck's system defaults.

- Native desktop builds may bundle selected files from `fonts/` and register them in a process-private font collection where the platform supports it.
- Web surfaces may import `duck-foundry-150.css`; it references local files under `web/` and `fonts/` only.
- Load only the cuts used by a given surface. Do not eagerly load all 150 faces at startup.
- Use `font-profile.v1.json` as a suggested role map, not as an automatic global theme override.
- Keep system UI, body copy, code, tables and accessibility-critical status labels on a proven UI/text family until each Duck surface has passed visual, high-DPI and accessibility review.

System font installation is an explicit user action. Duck applications should prefer process-private font registration or an opt-in installer rather than silently changing global font settings.
