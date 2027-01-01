# BAV context-review module

The bounded Java 17 context classifier is now consolidated into the Beelzebub AV application at:

`apps/beelzebub-av/src/main/java/ai/duckos/beelzebub/context/ContextClassifier.java`

The BAV package includes a copy of the versioned UTF-8 taxonomy at `apps/beelzebub-av/src/main/resources/defense-context.v1.tsv`; CI checks that this packaged copy remains byte-identical to the canonical `security/defense-context.v1.tsv`.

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

From the repository root, with JDK 17 or newer:

```sh
./apps/beelzebub-av/test.sh
```

The BAV test suite compiles the classifier into the same application JAR, checks all three categories, normal-text non-matches, whole-phrase boundaries, size limits and classpath catalogue loading.

## Integration contract

The caller supplies bounded text from an explicitly selected local object. The classifier returns tags only; malware analysis, native policy and response actions retain independent evidence and authorization contracts.
