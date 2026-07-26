import json
import shutil
import subprocess
import sys
from pathlib import Path


def project_directory() -> Path:
    return Path(__file__).resolve().parents[2]


def load_targets(project_dir: Path) -> dict:
    manifest_path = project_dir / "tests" / "targets.json"
    return json.loads(manifest_path.read_text())["targets"]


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


def build_target(
    pio: Path,
    project_dir: Path,
    environment: str,
    extra_arguments: list[str] | None = None,
) -> None:
    command = [str(pio), "run", "-e", environment]
    if extra_arguments:
        command.extend(extra_arguments)
    subprocess.run(command, cwd=project_dir, check=True)