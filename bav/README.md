# BAV context-review module

This Java 17 module is the first limited BAV implementation increment for DAK. It reads the versioned local catalog at `security/defense-context.v1.tsv`, normalizes text with Unicode NFKC and returns whole-phrase context matches in three categories.

## Scope

- local, deterministic and read-only;
- Unicode NFKC normalization and whole-phrase matching;
- duplicate/unknown-category validation;
- 32 KiB catalog, 128 line and 1 MiB input-character limits;
- selected local text/source files only, with bounded UTF-8 read and symlink rejection;
- returns category and matched-term metadata only;
- no network, native calls, process execution or dynamic class loading.

BAV exposes this as a separate **Context Review** workbench page. It is not a malware detector. A context match must never become a malware verdict, increase malware confidence, block execution or trigger quarantine. A reviewer interprets the tags and surrounding document context.

## Build and self-test

From the DAK repository root, with JDK 17 or newer:

```sh
./apps/beelzebub-av/test.sh
```

The BAV test suite compiles the classifier into the same application JAR, checks all three categories, normal-text non-matches, whole-phrase boundaries, size limits and classpath catalogue loading.

## Integration contract

The caller supplies bounded text from an explicitly selected local object. The classifier returns tags only; malware analysis, native policy and response actions retain independent evidence and authorization contracts.
