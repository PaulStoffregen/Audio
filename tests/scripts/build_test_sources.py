import argparse
import json
import subprocess
from pathlib import Path
from typing import TYPE_CHECKING, Any

if TYPE_CHECKING:
    def Import(name: str) -> None: ...

    env: Any = None


def configure_sources(env: Any) -> None:
    project_dir = Path(env.subst("$PROJECT_DIR"))
    manifest_path = project_dir / "tests" / "test_sources.json"
    manifest = json.loads(manifest_path.read_text())
    sources = list(manifest["shared"])
    if env.subst("$PIOENV") != "native":
        sources.extend(manifest.get("firmware", []))
        env.Append(CPPPATH=[str(project_dir / "utility")])
    source_filter = [f"+<{source}>" for source in sources]

    env.BuildSources(
        "$BUILD_DIR/test_shared",
        str(project_dir),
        src_filter=source_filter,
    )

    if env.subst("$PIOENV") != "native":
        return

    unity_include = (
        Path(env.subst("$PROJECT_LIBDEPS_DIR"))
        / env.subst("$PIOENV")
        / "Unity"
        / "src"
    )
    env.Append(CPPPATH=[str(unity_include)])
    env.BuildSources(
        "$BUILD_DIR/test_native",
        str(project_dir / "tests" / "native"),
        src_filter=["+<*.cpp>"],
    )

    def run_native_tests(target, source, env):
        subprocess.run(
            [env.subst("$PROGPATH")],
            cwd=project_dir,
            check=True,
        )

    env.AddCustomTarget(
        name="test",
        dependencies="$PROGPATH",
        actions=[env.VerboseAction(run_native_tests, "Running native tests")],
        title="Native tests",
        description="Build and execute the native test program",
    )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Build test sources through the configured PlatformIO environment")
    parser.add_argument("--environment", default="teensy41")
    parser.add_argument(
        "--test",
        action="store_true",
        help="Run the PlatformIO test target after building",
    )
    args = parser.parse_args()

    from test_runner import build_target, find_pio, project_directory

    extra_arguments = ["-t", "test"] if args.test else None
    build_target(
        find_pio(),
        project_directory(),
        args.environment,
        extra_arguments,
    )
    return 0


if "Import" in globals():
    Import("env")
    configure_sources(env)
elif __name__ == "__main__":
    raise SystemExit(main())
