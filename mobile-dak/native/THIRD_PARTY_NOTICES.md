# Native continuum third-party notices

## Pytyliki processor provider

The native continuum builds the public C processor-inspection API from the DAK source copy under \`projects/pytyliki/src/\`:

- \`core.c\`
- \`processor.c\`
- \`core.h\`
- \`processor.h\`

These files remain owned by the Pytyliki project and retain their source repository notices and license terms. The DAK adapter uses \`pl_processor_scan\` without invoking benchmark workloads.

## Kaskad K3 bounded native port

The files under \`third_party/pytyliki-k3/\` are the bounded C11 K3 implementation sourced from \`Ivan-VHS/Pytyliki\`:

- \`k3.c\`
- \`k3.h\`
- \`LICENSE\`

The source identifies Kaskad commit \`4bdd61024e8f719222d1cda4651294b9e16c23ec\` as the mathematical source revision and explicitly bounds the native implementation to checked signed \`int64\` arithmetic. The accompanying Apache-2.0 license text is retained beside the copied source. The full arbitrary-precision Kaskad reference implementation is not included in this mobile native target.
