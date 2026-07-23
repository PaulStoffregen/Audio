import argparse
import os
import time
from pathlib import Path

import serial
from serial.tools import list_ports

from test_runner import build_target, find_pio, load_targets, project_directory


DEFAULT_READY_TIMEOUT_SECONDS = 30.0
DEFAULT_TEST_TIMEOUT_SECONDS = 120.0
SERIAL_RETRY_SECONDS = 0.25


def detect_serial_port(config: dict) -> str:
    vid = int(config["hil_usb_vid"], 0)
    pid = int(config["hil_usb_pid"], 0)
    matches = sorted(
        port.device
        for port in list_ports.comports()
        if port.vid == vid and port.pid == pid
    )
    usb_id = f"{vid:04X}:{pid:04X}"
    if not matches:
        raise RuntimeError(
            f"No USB serial port found for {usb_id}; "
            "use --port or TEENSY_HIL_PORT to override")
    if len(matches) > 1:
        raise RuntimeError(
            f"Multiple USB serial ports found for {usb_id}: "
            f"{', '.join(matches)}; use --port or TEENSY_HIL_PORT to select one")
    print(f"Auto-detected Teensy USB serial port {matches[0]} ({usb_id})")
    return matches[0]


def read_until(serial_port, expected: str, timeout_seconds: float) -> list[str]:
    deadline = time.monotonic() + timeout_seconds
    lines: list[str] = []
    while time.monotonic() < deadline:
        line = serial_port.readline().decode(errors="replace").strip()
        if not line:
            continue
        print(line)
        lines.append(line)
        if line == expected:
            return lines
        if line.startswith("TEST_FAIL:"):
            raise RuntimeError(f"Teensy test failure before {expected}: {line}")
    raise TimeoutError(f"Timed out waiting for {expected!r}; received: {lines!r}")


def open_serial_port(port: str, timeout_seconds: float):
    deadline = time.monotonic() + timeout_seconds
    last_error = None
    while time.monotonic() < deadline:
        try:
            return serial.Serial(port, 115200, timeout=SERIAL_RETRY_SECONDS)
        except serial.SerialException as error:
            last_error = error
            time.sleep(SERIAL_RETRY_SECONDS)
    raise TimeoutError(
        f"Timed out waiting for USB serial port {port!r}: {last_error}")


def run_target(
    name: str,
    config: dict,
    pio: Path,
    project_dir: Path,
    port: str,
    ready_timeout_seconds: float,
    test_timeout_seconds: float,
) -> None:
    environment = config["platformio_environment"]
    build_target(
        pio,
        project_dir,
        environment,
        [
            "-t",
            "upload",
            "--upload-port",
            port,
        ],
    )

    ready_sentinel = config["hil_ready_sentinel"]
    success_sentinel = config["success_sentinel"]
    with open_serial_port(port, ready_timeout_seconds) as serial_port:
        serial_port.reset_input_buffer()
        read_until(serial_port, ready_sentinel, ready_timeout_seconds)
        serial_port.write(b"RUN\n")
        serial_port.flush()
        read_until(serial_port, success_sentinel, test_timeout_seconds)
    print(f"{name}: USB HIL emitted {success_sentinel}")


def main() -> int:
    project_dir = project_directory()
    targets = load_targets(project_dir)

    parser = argparse.ArgumentParser(
        description="Upload and run Teensy tests over USB serial")
    parser.add_argument("--target", choices=targets, default="teensy41")
    parser.add_argument(
        "--port",
        help=(
            "USB serial port override, for example COM3; otherwise uses "
            "TEENSY_HIL_PORT or auto-detects the configured target"
        ),
    )
    parser.add_argument(
        "--ready-timeout",
        type=float,
        default=DEFAULT_READY_TIMEOUT_SECONDS,
        help="Seconds to wait for the firmware readiness sentinel",
    )
    parser.add_argument(
        "--test-timeout",
        type=float,
        default=DEFAULT_TEST_TIMEOUT_SECONDS,
        help="Seconds to wait for the test success sentinel",
    )
    args = parser.parse_args()

    if args.ready_timeout <= 0 or args.test_timeout <= 0:
        parser.error("timeouts must be greater than zero")

    target_config = targets[args.target]
    port = args.port or os.environ.get("TEENSY_HIL_PORT")
    if not port:
        port = detect_serial_port(target_config)

    pio = find_pio()
    run_target(
        args.target,
        target_config,
        pio,
        project_dir,
        port,
        args.ready_timeout,
        args.test_timeout,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
