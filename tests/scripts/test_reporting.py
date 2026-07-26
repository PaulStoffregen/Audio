import os
import sys
from dataclasses import dataclass, field
from typing import TextIO


class Ansi:
    CYAN = "\033[36m"
    GREEN = "\033[32m"
    RED = "\033[31m"
    YELLOW = "\033[33m"
    RESET = "\033[0m"


def color_enabled(mode: str, stream: TextIO) -> bool:
    if mode == "always":
        return True
    if mode == "never" or os.environ.get("NO_COLOR") is not None:
        return False
    return stream.isatty()


@dataclass
class FirmwareTestReporter:
    platform: str
    test_type: str
    use_color: bool
    stream: TextIO = sys.stdout
    metrics: dict[str, list[str]] = field(default_factory=dict)
    running: set[str] = field(default_factory=set)
    passed: int = 0
    failed: int = 0
    skipped: int = 0

    def begin(self) -> None:
        self._write("==========", f"{self.platform} | {self.test_type}", Ansi.CYAN)

    def consume(self, line: str) -> bool:
        if line.startswith("TEST_RUN:"):
            self._run(line.split(":", 1)[1])
            return True
        if line.startswith("TEST_CPU:"):
            _, test_name, stage, metric = line.split(":", 3)
            self.metrics.setdefault(test_name, []).append(f"{stage}: {metric}")
            return True
        if line.startswith("TEST_PASS:"):
            self._complete(line.split(":", 1)[1], "OK", Ansi.GREEN)
            self.passed += 1
            return True
        if line.startswith("TEST_FAIL:"):
            _, test_name, reason = line.split(":", 2)
            self._complete(test_name, "FAILED", Ansi.RED, reason)
            self.failed += 1
            return True
        if line.startswith("TEST_SKIP:"):
            _, test_name, reason = line.split(":", 2)
            self._complete(test_name, "SKIPPED", Ansi.YELLOW, reason)
            self.skipped += 1
            return True
        return False

    def finish(self) -> bool:
        total = self.passed + self.failed + self.skipped
        summary = f"{total} tests: {self.passed} passed, {self.skipped} skipped"
        if self.failed:
            summary += f", {self.failed} failed"
        self._write("==========", summary, Ansi.RED if self.failed else Ansi.GREEN)
        return self.failed == 0

    def _run(self, test_name: str) -> None:
        if test_name not in self.running:
            self.running.add(test_name)
            self._write("RUN", test_name, Ansi.CYAN)

    def _complete(
        self,
        test_name: str,
        status: str,
        color: str,
        reason: str | None = None,
    ) -> None:
        self._run(test_name)
        self.running.discard(test_name)
        details = self.metrics.pop(test_name, [])
        if reason:
            details.append(reason)
        suffix = f" ({'; '.join(details)})" if details else ""
        self._write(status, f"{test_name}{suffix}", color)

    def _write(self, status: str, message: str, color: str) -> None:
        marker = f"[ {status:>8} ]" if status in {"OK", "FAILED"} else f"[ {status:<8} ]"
        prefix = color if self.use_color else ""
        suffix = Ansi.RESET if self.use_color else ""
        print(f"{prefix}{marker}{suffix} {message}", file=self.stream)