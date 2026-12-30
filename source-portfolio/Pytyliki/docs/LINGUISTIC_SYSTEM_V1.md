# Linguistic System v1 — Pytyliki integration

**Native layer:** C11  
**Semantic owner:** Reaper  
**Status:** implemented read-only catalogue and lookup API; no NLP or translation runtime is claimed.

## Role

Pytyliki consumes the versioned Linguistic System ontology owned by Reaper. It keeps a local mirror at `language/linguistic_system.v1.json` so offline builds and native consumers do not need network access. The schema and 34 stable concept identifiers match Reaper's `ivan-vhs.linguistic-system/v1` contract.

This facility complements, but does not replace, the existing `i18n/` subsystem:

- **i18n** selects UI locale, message catalogues, text direction and platform formatting.
- **Linguistic System** classifies language concepts, varieties, expression forms, lexical resources, symbolic codes and communication protocols.

## Native API

`src/linguistic_system.h` exposes a C11, allocation-free, read-only catalogue:

- `pl_linguistic_system_count()` / `pl_linguistic_system_at()` enumerate concepts;
- `pl_linguistic_system_find_id()` resolves a stable concept ID;
- `pl_linguistic_system_lookup()` searches a canonical label or alias;
- `pl_linguistic_system_validate()` checks catalogue integrity and hierarchy references.

Example:

```c
#include "linguistic_system.h"

const pl_linguistic_concept_v1 *matches[4] = {0};
size_t count = pl_linguistic_system_lookup("idiom", matches, 4u);
/* count is 2: the variety sense and the fixed-expression sense. */
```

ASCII letters are compared case-insensitively; non-ASCII UTF-8 bytes are exact. Lookup returns all matches, including polysemous terms, and reports the total even when the caller's result buffer is smaller than the result set.

## Safety and scope

The catalogue is static, deterministic and read-only. It performs no file access, network access, dynamic loading, locale mutation, text translation, speech recognition, synthesis or language-model inference. It does not normalize or rewrite user text. The native implementation indexes the supplied English canonical labels and aliases; it is not a multilingual morphological analyser.

Pytyliki owns the C11 consumer API and its tests. Reaper remains the authority for concept identity and semantic definitions. Changes to a concept ID or definition require a contract-version review and mirrored update in both repositories.
