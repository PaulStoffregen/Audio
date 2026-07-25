# Teensy Audio tests

The test framework separates behavioral contracts from target integration:

- `common/` owns target-neutral interfaces, assertions, and metrics.
- `native/` adapts contracts to host doubles and runs them as a PlatformIO test program.
- `firmware/<board>/` adapts contracts to production Teensy classes and registers the board suite.
- `renode/` provides board models and scripts for deterministic firmware integration tests.
- `scripts/` contains lane runners and shared target orchestration.

Production and common sources compiled by the test environments are listed in `test_sources.json`. Board metadata, sentinels, and Renode configuration live in `targets.json`.

## Setup

Windows PowerShell:

```powershell
tests/scripts/bootstrap.ps1
```

Linux:

```bash
bash tests/scripts/bootstrap.sh
```

Renode integration uses the pinned local installation created by the bootstrap script. The runner also accepts `--renode`, `RENODE`, or a `renode` executable on `PATH`.

## Test lanes

Run native and Renode tests:

```powershell
tests/scripts/test.ps1 all
```

```bash
bash tests/scripts/test.sh all
```

Replace `all` with `native` or `renode` to run one unattended lane. The Renode runner executes every target in `targets.json` by default; use `--target <name>` to select one.

Hardware-in-the-loop tests are intentionally explicit and excluded from `all` and CI:

```powershell
tests/scripts/test.ps1 hil
```

```bash
bash tests/scripts/test.sh hil
```

The HIL runner detects the target's USB serial port using the VID/PID in `targets.json`, uploads firmware, waits for the configured readiness sentinel, sends `RUN`, and waits for the success sentinel. Detection fails safely when no device or multiple matching devices are present.

Override detection with `-Port COM3` in PowerShell, a second shell argument, `--port` when invoking `run_hil_test.py` directly, or `TEENSY_HIL_PORT`. Explicit command-line values take precedence over the environment.

## Firmware protocol

Firmware suites emit line-oriented records:

- `TEST_PASS:<name>` for a passing test.
- `TEST_FAIL:<name>:<code>` for a failing test.
- `TEST_SKIP:<name>:<reason>` when the execution target lacks a requirement.
- `TEST_CPU:<name>:<stage>:avg=<cycles> [<percent>%]:peak=<cycles> [<percent>%]` for CPU metrics.
- `TEENSY_TESTS_OK` after every eligible test passes.

CPU percentages are relative to one audio block period. Physical firmware uses the Cortex-M cycle counter. Renode reports deterministic one-cycle-per-instruction estimates when configured in `targets.json`; these are regression indicators rather than hardware timing.

## Adding tests

1. Put target-neutral behavior and assertions in `common/test_<unit>.cpp/.h`.
2. Add native and firmware adapters only where the contract needs target-specific behavior.
3. Register native tests in `native/main.cpp` and firmware tests in the board registry.
4. Mark tests with target requirements in the registry instead of creating separate suites.
5. Add required production or common translation units to `test_sources.json`.

## Teensy 4.x targets

The `teensy40` and `teensy41` environments share the firmware suite in
`firmware/teensy41/` because both boards use the same i.MX RT1062 audio path.
Their target metadata keeps board-specific flash capacity and presentation
labels separate. Teensy 4.0 is currently validated through Renode only.

Test-specific inputs, expected values, timing methodology, and fixture lifetime constraints belong in comments beside their implementation. New boards should add a firmware adapter directory, PlatformIO environment, Renode overlay where supported, and one `targets.json` entry.