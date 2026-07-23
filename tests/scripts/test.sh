#!/usr/bin/env bash
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
suite="${1:-all}"
port="${2:-${TEENSY_HIL_PORT:-}}"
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

case "$suite" in
    hil)
        hil_arguments=(tests/scripts/run_hil_test.py)
        if [[ -n "$port" ]]; then
            hil_arguments+=(--port "$port")
        fi
        "$python" "${hil_arguments[@]}"
        ;;
esac

if [[ "$suite" != "all" && "$suite" != "native" && "$suite" != "renode" && "$suite" != "hil" ]]; then
    echo "Usage: $0 [all|native|renode|hil [port override]]" >&2
    exit 2
fi