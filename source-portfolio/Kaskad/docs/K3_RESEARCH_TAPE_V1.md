# K3 Research Tape v1 — mathematical claim notation

**Owner:** Kaskad  
**Extension:** `.k3lab`  
**Domain:** exact finite mathematics and research evidence  
**Status:** proposed notation; no parser or automatic theorem prover is implemented.

## 1. Semantic identity

K3 Research Tape is a typed research record, not a general-purpose programming language and not a proof assistant. Its primary object is a mathematical claim with explicit assumptions, derivation references, finite computational witnesses, counterexamples and review state.

The existing K3 number syntax remains canonical. The tape never changes the radix, separator or value of a K3 numeral.

## 2. Example

~~~k3lab
K3-LAB / 1
RADIX K3 = 1000

CLAIM C17
  TEXT "The selected finite carry transformation preserves value."
  STATE conjecture
  DOMAIN natural
  ASSUME n >= 0

DERIVE D17 FROM C17
  RULE positional-expansion
  EQUATION 1k + 1 = 1k1

COMPUTE W17 FOR C17
  RANGE n = 0 .. 999
  METHOD exact-integer-reference
  RESULT finite-pass

COUNTEREXAMPLE SEARCH C17
  RANGE n = 0 .. 999
  RESULT none-found

EVIDENCE E17 FOR C17 RELATION supports
  SOURCE "fixture:k3-carry-v1"
  DIGEST "sha256:..."

REVIEW C17 STATE pending
SEAL C17
~~~

The sample is illustrative. A finite pass or an empty bounded counterexample search is not a mathematical proof.

## 3. Grammar sketch

~~~ebnf
tape        = header, radix, { claim | derivation | computation | evidence | review }, seal ;
header      = "K3-LAB", "/", "1" ;
radix       = "RADIX", "K3", "=", integer ;
claim       = "CLAIM", identifier, claim_fields ;
derivation  = "DERIVE", identifier, "FROM", identifier, derivation_fields ;
computation = "COMPUTE", identifier, "FOR", identifier, computation_fields ;
evidence    = "EVIDENCE", identifier, "FOR", identifier, evidence_fields ;
review      = "REVIEW", identifier, "STATE", review_state ;
seal        = "SEAL", identifier ;
~~~

The complete grammar must specify indentation, record boundaries, exact rational forms, K3 numeral validation, references, comments and source spans. A parser must reject unresolved identifiers and cross-claim evidence leakage.

## 4. Epistemic semantics

Claim states are distinct: `definition`, `postulate`, `conjecture`, `proved`, `refuted`, `reviewed` and `withdrawn`. State transitions require an explicit review event; a computation cannot promote a conjecture to a theorem.

A derivation cites a named rule and records exact symbolic steps. A computation records a bounded input domain, implementation version and result digest. A counterexample search records the searched domain and whether a witness was found. Review records identify the exact claim revision reviewed.

K3 arithmetic remains exact. Floating-point approximations must be typed as approximations and cannot be mixed into exact derivations without an explicit conversion record.

## 5. Types and effects

The proposed value kinds are K3 integer, exact rational, finite set/range, symbolic term, claim reference, rule reference, evidence reference and review state. The tape is declarative and append-only. It has no loops, functions, I/O commands, network operations, mutable variables or instrument control.

The only computation is an explicitly named, bounded local procedure whose result is stored as evidence, never silently treated as proof.

## 6. Distinctiveness rules

K3-Lab is organized around mathematical epistemic status and exact derivation. It is not RIFT's temporal workspace event stream, OPQ's artifact inspection case, PFL's measurement-value DAG or YDL's business-record query language.

## 7. Implementation gate

An executable profile needs exact arithmetic fixtures, canonical K3 round-trip tests, claim-reference validation, counterexample-bound tests, provenance-chain checks and review-transition tests. Until then, `.k3lab` is a research notation proposal, not a Kaskad runtime feature.
