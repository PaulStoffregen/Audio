# FFT1024 Deferred Optimization Notes

This file records optimization candidates for `AudioAnalyzeFFT1024Deferred`.
They are proposals, not accepted changes. Each candidate must preserve the
existing spectrum golden test and demonstrate an instruction-count improvement
in the Renode CPU metrics before it is retained.

## Current Review

- The lane-zero special case in `combineComplexBin()` avoids a twiddle lookup
  and two packed multiplies for the unity twiddle.
- The current A-only twiddle reconstruction reduces coefficient-table reads,
  but its exact Q15 endpoint behavior must be compared with the original A/B
  table implementation before treating it as an accepted optimization.
- The double capture and spectrum banks are required for overlap between
  capture, sub-FFT processing, and spectrum combination. Removing one changes
  scheduling behavior and is not a low-risk memory reduction.

## Candidates

1. Specialize `combineComplexBin()` for the supported sub-FFT counts 1, 2,
   and 4. The default four-lane case can remove the loop branch, lane
   multiplication, and repeated indexed base calculation.
2. Inspect Cortex-M7 output for the magnitude calculation in `combineSpectra()`.
   Replace the widened component squares only if a packed DSP instruction
   preserves all 32-bit magnitude results.
3. Use incrementing lane pointers in `capture()` for the default four-lane
   layout, avoiding the per-sample lane-base multiplication.
4. Assess whether the coefficient tables can be placed in faster memory on
   supported boards. This is a memory-placement decision, not a size reduction.
5. Do not remove spectrum banks solely to reduce RAM: it risks losing the
   deferred pipeline's capture/process/combine overlap.

## Acceptance Checks

- `tests/scripts/run_renode_test.py --target teensy40`
- `tests/scripts/run_renode_test.py --target teensy41`
- Compare the reported `fft1024_deferred.*` metrics against a recorded baseline.
- Run the FFT1024 golden spectrum comparison on both targets.
- For twiddle changes, use an offline host comparison against the original A/B
  table calculation, including both signed Q15 saturation endpoints.