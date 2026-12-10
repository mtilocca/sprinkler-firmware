"""Starts the real firmware (native_sim build, host TCP stack) and gives tests its HTTP port."""
from __future__ import annotations

import os
import socket
import subprocess
import time
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]
PORT = 18100  # CONFIG_SPRINKLER_HTTP_PORT in native_sim.conf


class Firmware:
    def __init__(self, exe: Path, log: Path):
        self.log_path = log
        self.logfile = open(log, "wb")
        self.proc = subprocess.Popen(
            [str(exe), "-no-color"], stdout=self.logfile, stderr=subprocess.STDOUT
        )

    def wait_for_port(self, timeout: float = 15.0) -> None:
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            if self.proc.poll() is not None:
                raise RuntimeError(f"firmware exited early:\n{self.log()}")
            try:
                socket.create_connection(("127.0.0.1", PORT), timeout=0.5).close()
                return
            except OSError:
                time.sleep(0.2)
        raise TimeoutError(f"port {PORT} never opened:\n{self.log()}")

    def log(self) -> str:
        self.logfile.flush()
        return self.log_path.read_text(errors="replace")

    def stop(self) -> None:
        self.proc.terminate()
        try:
            self.proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            self.proc.kill()
        self.logfile.close()


@pytest.fixture(scope="session")
def firmware(tmp_path_factory):
    exe = Path(os.environ.get("APP_EXE", ROOT / "build/test/app-e2e/zephyr/zephyr.exe"))
    if not exe.exists():
        pytest.fail(f"{exe} missing: run scripts/test.sh integration app")
    fw = Firmware(exe, tmp_path_factory.mktemp("fw") / "firmware.log")
    try:
        fw.wait_for_port()
        yield fw
    finally:
        fw.stop()
