"""The whole firmware on native_sim <-> an HTTP client (standard library only).

What this covers: boot, the embedded gzip frontend, the /api/info contract and the
server's behaviour under several clients. What it cannot cover (no radio on the host):
the Wi-Fi access point itself, which is checked on the board.
"""
from __future__ import annotations

import gzip
import http.client
import json
import threading
import time
from pathlib import Path

from conftest import PORT, ROOT

SCHEMA = json.loads((ROOT / "docs/api/info.schema.json").read_text())
TYPES = {"string": str, "integer": int}


def get(path: str, headers: dict | None = None):
    conn = http.client.HTTPConnection("127.0.0.1", PORT, timeout=5)
    conn.request("GET", path, headers=headers or {})
    resp = conn.getresponse()
    body = resp.read()
    conn.close()
    return resp, body


def test_boot_log(firmware):
    log = firmware.log()
    assert "sprinkler firmware" in log
    # No Wi-Fi interface exists on the host: this error is expected here and only here.
    errors = [l for l in log.splitlines() if "<err>" in l]
    assert all(("wifi_ap: no Wi-Fi AP interface" in l) or ("app: Wi-Fi AP failed" in l) for l in errors), errors


def test_index_is_gzip_html(firmware):
    resp, body = get("/")
    assert resp.status == 200
    assert resp.getheader("Content-Encoding") == "gzip"
    assert "text/html" in resp.getheader("Content-Type")
    html = gzip.decompress(body).decode()
    assert '<div id="app">' in html
    assert "/app.js" in html


def test_assets_are_served(firmware):
    for path, mime in (("/app.js", "javascript"), ("/app.css", "css")):
        resp, body = get(path)
        assert resp.status == 200, path
        assert mime in resp.getheader("Content-Type"), path
        assert len(gzip.decompress(body)) > 0, path


def test_assets_match_the_built_frontend(firmware):
    dist = ROOT / "code/webui/dist"
    if not (dist / "app.js").exists():
        return  # the firmware embedded the fallback page
    _, body = get("/app.js")
    assert gzip.decompress(body) == (dist / "app.js").read_bytes()


def test_info_matches_schema(firmware):
    resp, body = get("/api/info")
    assert resp.status == 200
    assert "application/json" in resp.getheader("Content-Type")
    info = json.loads(body)
    assert set(info) == set(SCHEMA["required"])
    for key, spec in SCHEMA["properties"].items():
        assert isinstance(info[key], TYPES[spec["type"]]), key
        if "minimum" in spec:
            assert info[key] >= spec["minimum"], key


def test_info_values(firmware):
    info = json.loads(get("/api/info")[1])
    assert info["ssid"] == "sprinkler"
    assert info["ip"] == "192.168.1.1"
    assert info["valves"] == 4
    assert info["soc"].startswith("ESP32-S3")


def test_uptime_advances(firmware):
    first = json.loads(get("/api/info")[1])["uptime_s"]
    time.sleep(2.2)
    assert json.loads(get("/api/info")[1])["uptime_s"] >= first + 2


def test_unknown_path_is_404(firmware):
    assert get("/nope")[0].status == 404


def test_post_is_not_allowed_on_info(firmware):
    conn = http.client.HTTPConnection("127.0.0.1", PORT, timeout=5)
    conn.request("POST", "/api/info", body="x")
    assert conn.getresponse().status in (404, 405)
    conn.close()


def test_parallel_clients_all_get_answers(firmware):
    results: list[int] = []

    def worker():
        for _ in range(5):
            results.append(get("/api/info")[0].status)

    threads = [threading.Thread(target=worker) for _ in range(4)]
    [t.start() for t in threads]
    [t.join(30) for t in threads]
    assert results == [200] * 20


def test_still_healthy_afterwards(firmware):
    assert firmware.proc.poll() is None, firmware.log()
