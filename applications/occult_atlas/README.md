# Occult Atlas — DAK workbench

**Version:** 1.0.0  
**Language:** Reaper, implemented syntax profile v1  
**Execution:** offline, read-only, user-space  
**App ID:** `dak.occult_atlas`

## Purpose

A searchable reference index for the vocabulary supplied for this workbench: demonology as a historical subject, comparative mythology, folklore, afterlife concepts, religious history, occult literature, symbolic objects, Gothic imagery and related cultural motifs.

The catalogue is descriptive. It does not assert that demons, possession, curses or paranormal explanations are real.

## Included

- 13 themed groups with localized labels and scope tags (566 category placements; repeated terms may appear in multiple contexts).
- Substring search with a hard result limit.
- Case-insensitive exact-term lookup.
- Category browsing and an overview/count API.
- Scope-specific safety notes.
- A Reaper smoke-test program.

## Reaper API

```reaper
import "catalogue.rpr" as atlas

make status := atlas["overview"]()
make categories := atlas["categories"]()
make hits := atlas["search"]("люцифер", 12)
make exact := atlas["find_exact"]("геенна")
make group := atlas["category_terms"]("folklore_beings", 50)

emit status
emit hits
```

Exported functions:

| Function | Contract |
|---|---|
| `overview()` | App/version, category and term counts, execution mode |
| `catalogue_valid()` | Validates group and term records |
| `category_count()` | Number of groups |
| `term_count()` | Number of category placements (not a global unique-term count) |
| `categories()` | Group IDs, titles, counts and scope tags |
| `category_terms(id, limit)` | Bounded category browse |
| `search(query, limit)` | Case-insensitive substring search, 1–100 result cap |
| `find_exact(term)` | Case-insensitive exact lookup |
| `safety_note(scope)` | Returns the scope-specific notice |
| `open_entry(term)` | Exact lookup plus the matching safety note |

## Run

From the Reaper source tree, with the Reaper reference runtime installed:

```sh
python -m reaper applications/occult_atlas/main.rpr
python -m reaper applications/occult_atlas/smoke.rpr
```

The native AOT compiler currently does not cover the string/list-heavy slice used by this workbench. Use the Reaper reference runtime; do not describe this package as a native DABI64 executable.

## Safety and editorial boundaries

- This package contains **no step-by-step ritual, summoning, possession, binding or exorcism procedure**.
- Mentions of poisonous plants and toxins are hazard/reference labels only: no preparation, extraction, dosage, mixing or use instructions.
- Torture, execution and sacrifice terms are categorized for historical and literary context only.
- Sleep paralysis, hallucinations, convulsions, loss of consciousness, panic and other symptoms are medical or psychological topics, not evidence of possession. Acute or severe symptoms and injuries require appropriate medical assessment.
- The catalogue is not a medical, religious or legal authority. Entries need curated citations before being expanded into full articles.

## Integration boundary

The package lives under DAK's `applications/` tree as an independent user-space workbench. It requests no OS capability, filesystem, network or device permission and does not modify the kernel, boot path, service registry or DABI64. The manifest declares the intended Mora application-catalogue surface; a live native Mora launcher binding is not claimed by this source package alone.
