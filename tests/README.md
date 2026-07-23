# Teensy Audio tests

This directory contains two complementary test lanes:

- `common/` owns target-neutral `test_<unit>.cpp/.h` implementations and all behavioral assertions.
- `native/` provides `main.cpp`, flat `test_<unit>.cpp/.h` adapters, and host doubles.
- Each directory under `firmware/` provides its own `test_<unit>.cpp/.h` adapters; `renode/` runs the registered board suite on a narrow Teensy 4.x surrogate.

## Local setup

On Windows PowerShell:

```powershell
tests/scripts/bootstrap.ps1
tests/scripts/test.ps1 all
```

On Linux:

```bash
bash tests/scripts/bootstrap.sh
bash tests/scripts/test.sh all
```

Integration tests require Renode on `PATH`. Set `RENODE` or pass `--renode` to `run_renode_test.py` to use another executable.

Run one lane with `native` or `renode` in place of `all`. The Renode runner builds and executes every target in `targets.json` by default; pass `--target teensy41` to select one.

The native lane is a regular PlatformIO program, like the Teensy firmware lane. `pio run -e native -t test` builds the flat sources under `native/` and executes their `main.cpp`; it does not require PlatformIO test-suite discovery or a dummy runner directory.

## Fade test contract

`common/test_effect_fade.h` declares the target adapter interface and test entry point. `common/test_effect_fade.cpp` contains the single implementation of the fade assertions and failure codes. It covers pass-through, quantized fade progression, endpoints, zero-duration fades, block ownership, and progression when no input block is available.

`native/test_effect_fade.cpp/.h` adapts the host `AudioStream` double to that test. `firmware/teensy41/test_effect_fade.cpp/.h` adapts it to source and sink classes derived from the real Teensy `AudioStream`, using the production block pool, `AudioConnection`, and `AudioEffectFade`. PlatformIO compiles `effect_fade.cpp`, `data_waveforms.c`, `common/test_effect_fade.cpp`, and each target adapter as separate translation units. No implementation source is included textually and no fade assertion is duplicated between targets.

`firmware/teensy41/test_smoke.cpp/.h` owns the Teensy-only serial smoke test. `test_registry.cpp/.h` registers embedded tests in the board suite. The suite emits `TEST_PASS:<name>` for each passing test, `TEST_FAIL:<name>:<code>` for a failure, and `TEENSY_TESTS_OK` only after every registered test passes. Adding another unit requires a `test_<unit>.cpp/.h` pair and one registry or native `main.cpp` entry, not another PlatformIO environment, Renode script, or CI step. Add production or common sources needed by tests to `test_sources.json`.

## FFT tests

`common/test_fft.cpp/.h` owns waveform generation and spectral assertions shared by FFT256 and FFT1024. Each analyzer is exercised with bin-centered sine, three-tone multisine, and sawtooth inputs. The contract checks the dominant sine bin, all multisine bins and leakage, and the sawtooth fundamental plus its ordered second and third harmonics.

The adapters in `firmware/teensy41/test_fft256.cpp/.h` and `test_fft1024.cpp/.h` feed audio blocks through the production `AudioAnalyzeFFT256` and `AudioAnalyzeFFT1024` classes. These tests intentionally run on the Teensy target because the production analyzer implementations compile their FFT paths only for ARM DSP targets; a host reference FFT would not exercise the production code.

Each waveform reports `TEST_CYCLES:<fft>:<waveform>:<count>`. Physical Teensy runs use the Cortex-M7 DWT cycle counter. Renode does not emulate DWT `CYCCNT`, so the target runner installs hooks at the same measurement boundaries and reports executed instructions as a one-cycle-per-instruction estimate. These surrogate values are stable regression indicators, not hardware latency measurements.

`test_fft1024_golden.cpp` additionally feeds four continuous 1024-sample maximal-length Q15 sequences through both FFT1024 analyzers. Every positive-frequency complex bin has at least 20 raw counts of magnitude, and both signed components of bins 1 through 511 are nonzero. The normal analyzer's 50%-overlapped intermediate outputs are consumed but skipped; frame-aligned outputs are compared component-by-component with the delayed deferred outputs and with fixed Python CMSIS-DSP Q15 spectra in `fft1024_golden_data.cpp`.

Regenerate the text fixture explicitly with `python tests/scripts/generate_fft1024_golden.py`. The generator uses integer LFSR input and `arm_rfft_q15`; normal tests never rewrite the checked-in fixture. The analyzer API scales one full-scale magnitude to 16384 raw counts, so one nonzero component count is already -84.3 dB relative to that scale and a per-component -96 dB tolerance cannot be represented. The test therefore uses raw signed-component limits: 4 counts between analyzers, 3 counts for normal versus Python CMSIS-DSP, and 6 counts for deferred versus Python CMSIS-DSP.

## Teensy 4.1 surrogate

The common model in `renode/platforms/teensy4-common.repl` provides Cortex-M7, NVIC, ITCM, DTCM, OCRAM, register-backed CCM/IOMUXC regions, and LPUART6. `teensy41.repl` adds Teensy 4.1 flash and optional PSRAM address space.

The board suite calls the real Teensy core `Serial1.begin(115200)`, verifies LPUART6 output, and then runs every registered embedded test. The generic runner loads the ELF for symbols, overlays ITCM and initialized data at their runtime addresses, and enables the FPU normally configured by PJRC startup. It synchronizes each monitor command with the Renode prompt and always sends `quit`, with a timeout and process-kill fallback.

This first surrogate intentionally does not model the PJRC boot ROM, complete startup sequence, USB, SAI/I2S, audio DMA, SD, Ethernet, ADC, watchdog, or power subsystem. It is proof of CPU/memory placement and hardware UART access, not a complete i.MX RT1062 model.

Target metadata lives in `targets.json`; `renode/teensy.resc` and `scripts/run_renode_test.py` are shared by all boards. To add Teensy 4.0 support, add a board overlay beside `teensy41.repl`, a matching firmware directory and PlatformIO environment, and one target manifest entry. Local `all` runs and CI then include it automatically.