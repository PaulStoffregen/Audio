import hashlib
import os
import platform
from glob import glob
import shutil
import tarfile
import urllib.request
import zipfile
from pathlib import Path

RENODE_VERSION = "1.16.1"
RELEASE_BASE_URL = (
    f"https://github.com/renode/renode/releases/download/v{RENODE_VERSION}"
)
ASSETS = {
    ("Windows", "AMD64"): f"renode-{RENODE_VERSION}.windows-portable-dotnet.zip",
    ("Linux", "x86_64"): f"renode-{RENODE_VERSION}.linux-portable-dotnet.tar.gz",
}

def executable_name() -> str:
    system = platform.system()
    if system == "Windows":
        return "renode.exe"
    else:
        return "renode"

def find_executable(directory: Path) -> Path | None:
    matches = sorted(directory.rglob(executable_name()))
    return matches[0] if matches else None

def extract(archive: Path, destination: Path) -> None:
    if archive.suffix == ".zip":
        with zipfile.ZipFile(archive, "r") as zip_ref:
            zip_ref.extractall(destination)
    elif archive.suffixes[-2:] == [".tar", ".gz"]:
        with tarfile.open(archive, "r:gz") as tar_ref:
            tar_ref.extractall(destination)
    else:
        raise ValueError(f"Unsupported archive format: {archive}")

def install(project_root: Path) -> Path:
    asset = ASSETS.get((platform.system(), platform.machine()))
    if not asset:
        raise RuntimeError(
            f"No Renode release available for {platform.system()} {platform.machine()}"
        )
    destination = project_root / ".tools" / "renode" / RENODE_VERSION
    if destination.exists():
        shutil.rmtree(destination)
    destination.mkdir(parents=True, exist_ok=True)
    archive_path = destination / asset
    if not archive_path.is_file():
        urllib.request.urlretrieve(f"{RELEASE_BASE_URL}/{asset}", archive_path)
    # extract all, flatten and remove the archive afterwards
    extract(archive_path, destination)
    executable = find_executable(destination)
    par = executable.parent
    for item in par.iterdir():
        shutil.move(str(item), str(destination))
    shutil.rmtree(par)
    archive_path.unlink()
    
    executable = find_executable(destination)
    if not executable:
        raise RuntimeError(f"Failed to find Renode executable in {destination}")
    return executable

def main() -> None:
    project_root = Path(__file__).resolve().parents[2]
    executable = install(project_root)
    print(f"Renode installed at {executable}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())