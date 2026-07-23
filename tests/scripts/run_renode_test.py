import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path


PROMPT = re.compile(r"\([^)]+\) ")
RENODE_VERSION = "1.16.1"


class RenodeMonitor:
    def __init__(self, executable: Path, project_dir: Path):
        self.output = ""
        self.condition = threading.Condition()
        self.process = subprocess.Popen(
            [str(executable), "--console"],
            cwd=project_dir,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
        )
        self.reader = threading.Thread(target=self._read_output, daemon=True)
        self.reader.start()

    def _read_output(self):
        while True:
            chunk = self.process.stdout.read(1)
            if not chunk:
                return
            text = chunk.decode(errors="replace")
            with self.condition:
                self.output += text
                self.condition.notify_all()

    def wait_for_prompt(self, start: int = 0, timeout: float = 15.0):
        deadline = time.monotonic() + timeout
        with self.condition:
            while not PROMPT.search(self.output[start:]):
                if self.process.poll() is not None:
                    raise RuntimeError(
                        f"Renode exited unexpectedly:\n{self.output[start:]}")
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise TimeoutError(
                        f"Renode prompt timed out:\n{self.output[start:]}")
                self.condition.wait(remaining)

    def command(self, command: str, timeout: float = 15.0):
        start = len(self.output)
        self.process.stdin.write(f"{command}\n".encode())
        self.process.stdin.flush()
        self.wait_for_prompt(start, timeout)
        response = self.output[start:]
        if "There was an error executing command" in response or "No such command" in response:
            raise RuntimeError(f"Renode command failed: {command}\n{response}")
        return response

    def close(self):
        if self.process.poll() is not None:
            return
        try:
            self.process.stdin.write(b"quit\n")
            self.process.stdin.flush()
            self.process.wait(timeout=10)
        except (BrokenPipeError, subprocess.TimeoutExpired):
            self.process.kill()
            self.process.wait(timeout=5)


def find_renode(explicit_path: str | None, project_dir: Path) -> Path:
    local_install = project_dir / ".tools" / "renode" / RENODE_VERSION
    local_executables = [
        local_install / "Renode.exe",
        local_install / "renode",
    ]
    candidates = [
        explicit_path,
        #os.environ.get("RENODE"),
        *local_executables,
        #shutil.which("renode"),
    ]
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return Path(candidate)
    raise FileNotFoundError(
        "Renode executable not found; pass --renode, set RENODE or run `tests/scripts/install_renode.py`")

def require_renode_version(executable: Path) -> None:
    try:
        output = subprocess.check_output([str(executable), "--version"], text=True)
    except (subprocess.CalledProcessError, FileNotFoundError) as e:
        raise RuntimeError(f"Failed to run Renode: {e}")
    match = re.search(r"\s+(\d+\.\d+\.\d+)", output)
    if not match:
        raise RuntimeError(f"Could not parse Renode version from output:\n{output}")
    version = match.group(1)
    if version != RENODE_VERSION:
        raise RuntimeError(
            f"Renode version mismatch: expected {RENODE_VERSION}, got {version}. "
            "Run `tests/scripts/install_renode.py` to install the correct version.")

def find_pio() -> Path:
    candidates = [
        Path(sys.executable).with_name("pio.exe"),
        Path(sys.executable).with_name("pio"),
        shutil.which("pio"),
    ]
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return Path(candidate)
    raise FileNotFoundError(
        "PlatformIO executable not found next to Python or on PATH")


def monitor_path(path: Path) -> str:
    return f"@{path.resolve().as_posix()}"


def symbol_address(monitor: RenodeMonitor, symbol: str) -> int:
    response = monitor.command(f'sysbus GetSymbolAddress "{symbol}"')
    addresses = re.findall(r"0x[0-9a-fA-F]+", response)
    if not addresses:
        raise RuntimeError(
            f"Renode did not return an address for {symbol!r}:\n{response}")
    return int(addresses[-1], 16)


def install_instruction_cycle_fallback(monitor: RenodeMonitor) -> None:
    begin = symbol_address(monitor, "begin_cycle_measurement")
    end = symbol_address(monitor, "end_cycle_measurement")
    start = symbol_address(monitor, "renode_cycle_count_start")
    override = symbol_address(monitor, "renode_cycle_count_override")
    monitor.command(
        "sysbus.cpu AddHook "
        f"0x{begin:x} \"machine.SystemBus.WriteDoubleWord(0x{start:x}, "
        "self.GetCurrentInstructionsCount() & 0xFFFFFFFF)\""
    )
    monitor.command(
        "sysbus.cpu AddHook "
        f"0x{end:x} \"start = machine.SystemBus.ReadDoubleWord(0x{start:x}); "
        f"machine.SystemBus.WriteDoubleWord(0x{override:x}, "
        "(self.GetCurrentInstructionsCount() - start) & 0xFFFFFFFF)\""
    )


def run_target(name: str, config: dict, renode: Path, pio: Path, project_dir: Path) -> None:
    environment = config["platformio_environment"]
    subprocess.run([str(pio), "run", "-e", environment],
                   cwd=project_dir, check=True)

    build_dir = project_dir / ".pio" / "build" / environment
    uart_log = build_dir / "renode-uart.log"
    uart_log.unlink(missing_ok=True)
    uart_monitor_path = f"@{uart_log.as_posix()}"

    monitor = RenodeMonitor(renode, project_dir)
    diagnostics = ""
    try:
        monitor.wait_for_prompt()
        monitor.command(f"$elf={monitor_path(build_dir / 'firmware.elf')}")
        monitor.command(
            f"$itcm={monitor_path(build_dir / 'firmware.itcm.bin')}")
        monitor.command(
            f"$data={monitor_path(build_dir / 'firmware.data.bin')}")
        monitor.command(
            f"$commonPlatform={monitor_path(project_dir / config['common_platform'])}")
        monitor.command(
            f"$boardPlatform={monitor_path(project_dir / config['board_platform'])}")
        monitor.command(f"$entrySymbol=\"{config['entry_symbol']}\"")
        monitor.command(
            f"include {monitor_path(project_dir / config['renode_script'])}", timeout=30)
        if config.get("instruction_cycle_fallback"):
            install_instruction_cycle_fallback(monitor)
        monitor.command(
            f"sysbus.lpuart6 CreateFileBackend {uart_monitor_path}")
        monitor.command('emulation RunFor "0.01"', timeout=30)
        diagnostics += monitor.command("sysbus.cpu PC")
        diagnostics += monitor.command("sysbus.lpuart6 ReadDoubleWord 0x14")
        diagnostics += monitor.command("sysbus.lpuart6 ReadDoubleWord 0x18")
        diagnostics += monitor.command("sysbus.lpuart6 ReadDoubleWord 0x1C")
        monitor.command(f"sysbus.lpuart6 CloseFileBackend {uart_monitor_path}")
    finally:
        monitor.close()

    output = uart_log.read_text(errors="replace") if uart_log.is_file() else ""
    sentinel = config["success_sentinel"]
    if sentinel not in output:
        print(monitor.output, file=sys.stderr)
        print(f"Post-run diagnostics:\n{diagnostics}", file=sys.stderr)
        raise RuntimeError(
            f"Expected {sentinel!r} in {uart_log}, got {output!r}")

    for line in output.splitlines():
        if line.startswith("TEST_CYCLES:"):
            _, test, stage, cycles = line.split(":", 3)
            suffix = " (Renode 1-CPI instruction estimate)" if config.get(
                "instruction_cycle_fallback"
            ) else ""
            print(f"{name}: {test} {stage}: {cycles} cycles{suffix}")
    print(f"{name}: Renode LPUART6 emitted {sentinel}")


def main() -> int:
    project_dir = Path(__file__).resolve().parents[2]
    manifest = json.loads((project_dir / "tests" / "targets.json").read_text())
    targets = manifest["targets"]

    parser = argparse.ArgumentParser(
        description="Build and run configured Teensy Renode targets")
    parser.add_argument("--renode", help="Path to the Renode executable")
    parser.add_argument("--target", action="append",
                        choices=targets, help="Target to run; defaults to all")
    args = parser.parse_args()

    selected_targets = args.target or list(targets)
    renode = find_renode(args.renode, project_dir)
    require_renode_version(renode)
    pio = find_pio()
    for name in selected_targets:
        run_target(name, targets[name], renode, pio, project_dir)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
