#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
suite="${1:-all}"
pio="$project_root/.venv/bin/pio"
python="$project_root/.venv/bin/python"

if [[ ! -x "$pio" ]]; then
    echo "Run tests/scripts/bootstrap.sh first." >&2
    exit 1
fi

cd "$project_root"
case "$suite" in
    all|native)
    "$pio" run -e native -t test
        ;;
esac
case "$suite" in
    all|renode)
        "$python" tests/scripts/run_renode_test.py
        ;;
esac

if [[ "$suite" != "all" && "$suite" != "native" && "$suite" != "renode" ]]; then
    echo "Usage: $0 [all|native|renode]" >&2
    exit 2
fi