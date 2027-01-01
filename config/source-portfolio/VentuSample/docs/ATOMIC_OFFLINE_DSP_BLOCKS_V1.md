# Atomic Offline DSP Blocks v1

**Status:** implemented C11 native-kernel improvement; offline-only.

The biquad, FIR and limiter block processors now stage output before publishing it. Biquad delay elements, FIR delay-line/cursor state and limiter envelope are committed only after the entire block has been processed successfully.

- Input, filter state and coefficient finiteness are checked before processing.
- Output allocation size is overflow-checked.
- Allocation failure returns `-3`; invalid input/contract returns `-1`; numerical overflow returns `-2`.
- Numerical or allocation failure does not publish a partial output block or partially advanced DSP state.
- Staged output also makes overlapping input/output buffers safe for these offline kernels.
- These functions allocate temporary storage and are explicitly not real-time callback primitives.

This work improves the existing native compatibility surface. It does not claim that the full Ventu language, DAW host, real-time driver or every planned DSP feature is implemented.
