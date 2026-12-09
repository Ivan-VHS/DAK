# Reaper Affect Language Extension v1

**Contract:** \`dak.reaper-affect-language/v1\`  
**Implementation:** DAK-owned Reaper policy module plus a native C17 host contract  
**Status:** implemented increment; compiler grammar and kernel enforcement remain separate

## 1. Purpose and terminology

The Affect System for Reaper (ASR) is one coherent extension for selecting and transforming the expressive style of generated language. The terms *emotion modifier*, *feeling tuner*, *mood regulator*, *affective operator*, *semantic transformer* and *expressive-language adapter* refer to this same system; they are not separate engines or independent sources of truth.

Affect profiles control output characteristics such as warmth, directness, formality, clarity and de-escalation. They are explicit communication-style parameters selected by a user, application or policy. They do not represent a diagnosis, measurement or inference about a person's internal psychological state. DAK and Reaper do not claim to experience emotions.

## 2. Channel contract

Both Reaper and the native C API use the same ten-channel order:

| Index | Channel | Range | Meaning |
|---:|---|---:|---|
| 0 | valence | -1000..1000 | expressive positive/negative framing |
| 1 | arousal | 0..1000 | energy of the delivery |
| 2 | intensity | 0..1000 | strength of emphasis |
| 3 | warmth | 0..1000 | conversational warmth |
| 4 | empathy | 0..1000 | acknowledgement and consideration |
| 5 | directness | 0..1000 | how directly the message states its point |
| 6 | formality | 0..1000 | register and formality |
| 7 | clarity | 0..1000 | explicitness and structural clarity |
| 8 | deescalation | 0..1000 | preference for calm, non-inflammatory wording |
| 9 | caution | 0..1000 | conservatism around uncertainty and claims |

Values are integer fixed-point thousandths. The bounds are enforced at every C ABI boundary. The Reaper policy module validates the same bounds before producing a transformed profile.

## 3. Presets

The v1 preset catalogue is:

- \`neutral\`
- \`calm\`
- \`supportive\`
- \`encouraging\`
- \`empathetic\`
- \`assertive\`
- \`deescalating\`
- \`formal\`
- \`focused\`
- \`alert\`

A preset is a parameter vector, not a claim about the user. A custom profile is produced when a modifier or blend transforms a preset.

## 4. Reaper language surface

The DAK-owned policy module is \`policy/specs/ui/affect_language.rpr\`. It exports:

| Function | Contract |
|---|---|
| \`style_valid(style)\` | Recognizes a v1 preset name |
| \`profile_for(style)\` | Returns a profile vector, or an empty list for an unknown style |
| \`profile_valid(profile)\` | Checks ten channels and their bounds |
| \`modifier_valid(modifier)\` | Checks ten signed deltas in [-1000, 1000] |
| \`apply_modifier(profile, modifier)\` | Applies a bounded, saturating delta |
| \`blend_profiles(left, right, weight)\` | Interpolates two profiles with weight 0..1000 |
| \`language_directives(profile)\` | Produces register, sentence shape, expression and de-escalation guidance |
| \`compose(profile, modifier)\` | Composes a transformation through Reaper's existing \`::\` pipeline operator |

Example:

~~~reaper
import "policy/specs/ui/affect_language.rpr" as affect

make base := affect["profile_for"]("supportive")
make modifier := [0, -100, 0, 100, 50, 50, -100, 100, 100, 0]
make tailored := base :: affect["apply_modifier"](modifier)
make directives := affect["language_directives"](tailored)

emit directives
~~~

The v1 syntax deliberately uses Reaper's existing module, list, function and \`::\` composition features. It does not add a new token, parser production, type declaration, compiler backend or runtime opcode. The pinned Reaper parser does not yet accept arbitrary user-defined type or operator declarations; adding those belongs in the Reaper compiler repository and must later be adopted through a verified DAK submodule update.

## 5. Native DAK API

The host implementation is:

- \`native/reaper/include/dak/reaper/affect.h\`
- \`native/reaper/src/affect.c\`
- library target: \`dak_reaper_affect\`

The ABI is versioned as \`DAK_AFFECT_ABI_VERSION == 1\`. C functions provide:

- default and named-preset construction;
- validation of version, structure size, channel ranges, provenance and reserved bits;
- saturating modifier application;
- deterministic fixed-point blend with signed rounding;
- language-directive derivation;
- style-name parsing and stable status strings.

All functions are deterministic and host-side. They do not issue syscalls, change system configuration, access devices, start processes or write persistent state. The native API is designed for a DAK service or UI adapter to consume after explicit profile selection.

## 6. Directive derivation

Language directives are a deterministic mapping, not a generative model:

- Formal register when formality is at least 700.
- Conversational register when formality is at most 300 and warmth is at least 500; otherwise plain.
- Concise sentence shape when directness is at least 700 and clarity at least 550.
- Explanatory sentence shape when clarity is at least 800 and directness is below 700; otherwise balanced.
- Expressive emphasis when intensity is at least 700.
- Warm expression when warmth is at least 650 or empathy at least 700; otherwise restrained.
- De-escalation guidance when de-escalation is at least 600.

The C API always returns the required guard constraints: no claims that the system has feelings, no coercion, no shaming, no sensitive-trait inference and no automatic inference of user emotional state.

## 7. Trust, privacy and safety invariants

1. A profile is applied only when an explicit profile, preset or modifier is supplied by the caller.
2. The module does not infer a person's emotion, diagnosis, vulnerability, identity or sensitive trait from text, voice, behavior or telemetry.
3. No profile may authorize a kernel action, service operation, package install, network request, device access or filesystem mutation.
4. Invalid versions, malformed structures, out-of-range values and reserved fields fail closed.
5. C transformations are bounded and saturating; malformed input never silently becomes a neutral profile.
6. Output directives are recommendations for wording and structure, not a substitute for factual correctness, user consent or application policy.

## 8. Verification

Native tests are registered as \`dak-reaper-affect-contracts\`. Reaper policy tests are in \`policy/tests/affect_language_tests.rpr\` and run through both the tree-walk runtime and VM in the DAK Reaper OS heritage workflow.

The presence of a policy module and a host C library does not imply kernel enforcement or automatic emotional-state adaptation. The compiler-level extension beyond the existing Reaper grammar remains a separate upstream task.
