# Security policy

Potreby is an offline-first fighting-game project. The repository does not require a network service for the native combat-core baseline.

## Reporting a vulnerability

Please do not publish exploit details, save-file contents containing personal data, or weaponized proof-of-concept code in a public issue.

Use GitHub's **Report a vulnerability** flow for this repository when private vulnerability reporting is available. If that option is unavailable, contact the repository owner privately through their GitHub profile and include:

- the affected revision or release;
- the affected file, component, or integration boundary;
- the impact and conditions required to reproduce it;
- a minimal, non-destructive reproduction when possible.

## Scope

Security-relevant areas include input and replay parsing, project/data manifests, asset import tools, save/profile handling, package boundaries, and any future DAK host adapter.

Do not assume that an archived executable, a historical package, or an unverified build artifact is a supported release. The current supported build and its checks are identified by the repository's CI runs and release notes.
