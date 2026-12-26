# tools — DAK

> Developer utilities for validation, auditing, building, packaging, release preparation, and repository maintenance.

**Project:** Duck operating-system platform, kernel, services, and userland.

## How this area is used

This is one of the five standard entry areas for **DAK**: \`docs/\`, \`src/\`, \`tests/\`, \`examples/\`, and \`tools/\`. Existing nested folders and established project-specific paths remain authoritative.

## Working rules

- Use explicit arguments and actionable error messages.
- Destructive operations should default to safe behavior and provide a dry-run mode when practical.
- Do not embed credentials, tokens, or machine-specific paths.

## Navigation

- Start with the [repository overview](../README.md).
- Follow existing module-level READMEs and contracts for component-specific guidance.
- Keep this index current when the area gains a new major component.

## DAK Pulse

Run a local, read-only host snapshot:

\`\`\`sh
python -m tools.dak_pulse
\`\`\`

Use \`--json\` for a versioned machine-readable snapshot or \`--watch 5\` for a
live terminal view refreshed every five seconds. \`--watch\` accepts intervals
from 1 to 60 seconds. The optional \`--root PATH\` argument selects the
filesystem whose capacity is displayed; it does not write to that path.

DAK Pulse is a host-side diagnostic utility, not a kernel service or proof of
native DAK runtime support. It reads aggregate CPU/load, memory, uptime and
filesystem information where the host exposes those metrics. Unsupported
values remain \`null\`/\`unavailable\`. The tool does not inspect process details,
network state, sensors, application content or user identity, and it never
changes host configuration.
