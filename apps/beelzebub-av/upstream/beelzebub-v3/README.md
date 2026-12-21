# Beelzebub integration boundary

DuckOS does not vendor Beelzebub source code or distribute a downstream patch against its implementation.

The upstream project is maintained at https://github.com/beelzebub-labs/beelzebub. Its LICENSE at the previously referenced base commit identifies GNU GPL-3.0. To avoid embedding upstream implementation fragments or creating an unreviewed derivative patch, the former patch artifact has been removed from this repository.

## Current boundary

- DuckOS-owned BAV event processing and local receiver code remain separate project components.
- No Beelzebub runtime modification is included here.
- An operator who wants to connect an upstream Beelzebub installation must use a separately maintained adapter and verify the exact upstream extension interface and applicable license.
- Any future distributed adapter must carry its own source provenance, license review and tests. Do not copy upstream implementation bodies into this repository.

This document describes an integration boundary; it does not claim that the upstream Beelzebub event sink is implemented or enabled.
