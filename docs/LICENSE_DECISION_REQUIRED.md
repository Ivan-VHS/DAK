# DAK Project License — Owner Decision Required

**Status:** unresolved. No root project license is asserted by this repository change.

The repository contains original DAK source, independent peer projects and vendored third-party material with their own licensing terms. Those scopes must not be conflated.

Before adding a root `LICENSE` or SPDX headers to original source files, the rights holder must select and approve one project license (for example MIT or Apache-2.0) and confirm the copyright attribution. An automated refactor must not make that legal decision on the owner's behalf.

Until approval:

- Do not infer a license from the peer submodules or the vendored Limine protocol notice.
- Do not add a misleading `LICENSE` placeholder or bulk source headers.
- Keep third-party attribution and licenses intact.
- CI accepts this explicit decision record in place of a root license and reports the unresolved status.

After approval, add the complete license text, define the SPDX identifier and copyright attribution, then make new-file header enforcement a required CI check.
