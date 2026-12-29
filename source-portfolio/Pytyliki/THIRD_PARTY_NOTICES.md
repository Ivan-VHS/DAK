# Third-party notices

## Kaskad K3 semantics

The bounded native K3 module in `src/k3.c` and `src/k3.h` is a C11 adaptation of the canonical K3 integer semantics in Ivan-VHS/Kaskad, source revision `4bdd61024e8f719222d1cda4651294b9e16c23ec`.

The upstream reference implementation is in `src/kaskad_k3/syntax.py` and `src/kaskad_k3/arithmetic.py`; the grammar is specified in `docs/K3_CANONICAL_SYNTAX.md`. The source repository is available at https://github.com/Ivan-VHS/Kaskad.

The K3 native source files in this repository are distributed under Apache License 2.0. The implementation is a substantial bounded C11 rewrite: it supports only strict canonical signed integers in the `int64` domain, and does not port Python or claim arbitrary precision. See [the retained license text](licenses/Kaskad-APACHE-2.0.txt) and [the native-engine boundary](docs/KASKAD_K3_BOUNDED_NATIVE_V1.md).

The repository's other original files remain under the licenses stated by their own headers and the repository's MIT license.
