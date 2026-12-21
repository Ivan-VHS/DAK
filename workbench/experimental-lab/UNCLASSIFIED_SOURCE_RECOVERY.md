# Unclassified source recovery intake

This intake is part of SAMBU's internal experimental workbench. It provides neutral recovery IDs for historical project references whose original purpose and source cannot currently be verified.

## Intake rules

A bundle remains quarantined until the original source or a trustworthy specification is available. A name is not a feature definition. No app, executable, service, UI label or runtime module is created from a name alone.

Required evidence before admission:

1. Original repository URL, immutable archive or an exported Git history.
2. README, design brief or API specification describing intended behavior.
3. Source tree, callers, dependencies and tests.
4. License, authorship and provenance evidence.
5. A capability-by-capability mapping to one canonical current application.
6. A bounded design, negative tests, migration plan and exact-head CI.

## Current intake

The machine-readable file [recovery-intake.v1.json](recovery-intake.v1.json) contains five neutral bundle IDs. All five remain unresolved; no canonical product owner or executable behavior has been assigned.

The historical references are retained only in the internal provenance field. The active product surface uses the neutral IDs and does not display those older labels.

## Admission outcome

After evidence is recovered, each bundle is split into capabilities and assigned to the owning current application. The old project boundary is retired; reusable source and data are moved, adapted and tested in the destination. The new application is the only user-facing product.
