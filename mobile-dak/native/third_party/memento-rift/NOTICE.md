# Vendored component notice

The files in `mobile-dak/native/third_party/memento-rift/` are sourced from
[ Ivan-VHS/MEMENTO ](https://github.com/Ivan-VHS/MEMENTO), upstream commit
`ce6f4eac4855f04ec2aea53fbaa806858837c113fbb79c1d02c549b0987c630c`
(2026-12-19).

The RIFT C11 API and Capsule persistence implementation are redistributed under
Apache License 2.0. The original license text is included beside the source.

The vendored source files are kept separate from DAK-owned JNI and Kotlin adapter
code. Future upstream changes must be imported deliberately, reviewed, pinned and
covered by both upstream RIFT tests and DAK ANTHEM Android contract tests.
