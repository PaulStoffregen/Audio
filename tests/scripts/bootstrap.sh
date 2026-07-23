#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
venv="$project_root/.venv"

python3 -m venv "$venv"
"$venv/bin/python" -m pip install --upgrade pip
"$venv/bin/python" -m pip install -r "$project_root/tests/requirements.txt"
"$venv/bin/python" "$project_root/tests/scripts/install_renode.py"

echo "Test environment ready at $venv"