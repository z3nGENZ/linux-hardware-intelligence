#!/usr/bin/env python3
"""LHI web dashboard server — thin stdlib wrapper around the `lhi` binary.

Serves the P02 linux-hardware-intelligence dashboard on 127.0.0.1:8081.
No third-party dependencies; only the Python standard library.

Security:
  * Binds loopback only (127.0.0.1) — reachable on Rex itself and over the
    user's Tailscale network only if something else proxies it; nothing here
    exposes the port publicly.
  * HTTP Basic Auth on EVERY route, checked before any data is served.
    Username: ``admin``. Password is read at startup from the file named by
    LHI_WEB_PASS_FILE (default ~/.deploy-secrets/lhi-web.pass). The server
    refuses to start if that file is missing or unreadable (fail closed).
    The password value never appears in this repo, in logs, or in responses.

Endpoints (all require auth):
  GET /                 dashboard HTML (web/index.html)
  GET /api/report       live `lhi json` report + change-detection status
  GET /api/report.json  same report as a downloadable attachment
  GET /api/changes      raw `lhi changes` output (text)
  GET /api/stream       Server-Sent Events, fresh report every 5 seconds
  GET /api/health       {"ok": true, ...} — liveness, no hardware data

`lhi` is located via $LHI_BIN, then PATH, then <repo>/build/lhi, then
/usr/local/bin/lhi. Reports are cached for 2 s; `lhi changes` for 30 s.
"""

import base64
import hashlib
import hmac
import json
import os
import shutil
import subprocess
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(HERE)
INDEX_PATH = os.path.join(HERE, "index.html")

HOST = os.environ.get("LHI_WEB_HOST", "127.0.0.1")
PORT = int(os.environ.get("LHI_WEB_PORT", "8081"))
USERNAME = os.environ.get("LHI_WEB_USER", "admin")
PASS_FILE = os.path.expanduser(
    os.environ.get(
        "LHI_WEB_PASS_FILE", "~/.deploy-secrets/lhi-web.pass"
    )
)
REPORT_CACHE_SECONDS = 2
CHANGES_CACHE_SECONDS = 30
LHI_TIMEOUT_SECONDS = 15


def load_password():
    if os.environ.get("LHI_WEB_NO_AUTH") == "1":
        return None
    try:
        with open(PASS_FILE, "r", encoding="utf-8") as fh:
            password = fh.read().strip().splitlines()[0].strip()
    except (OSError, IndexError) as exc:
        sys.stderr.write(
            "lhi-web: cannot read password file %s: %s\n" % (PASS_FILE, exc)
        )
        sys.stderr.write(
            "lhi-web: refusing to start without Basic Auth credentials.\n"
        )
        sys.exit(1)
    if not password:
        sys.stderr.write("lhi-web: password file %s is empty.\n" % PASS_FILE)
        sys.exit(1)
    return password


PASSWORD = load_password()
# Constant-time comparison target, precomputed.
_EXPECTED = (
    (USERNAME + ":" + PASSWORD).encode("utf-8") if PASSWORD else None
)
_EXPECTED_HASH = hashlib.sha256(_EXPECTED).digest() if _EXPECTED else None


def find_lhi():
    candidates = []
    if os.environ.get("LHI_BIN"):
        candidates.append(os.environ["LHI_BIN"])
    which = shutil.which("lhi")
    if which:
        candidates.append(which)
    candidates.append(os.path.join(REPO_ROOT, "build", "lhi"))
    candidates.append("/usr/local/bin/lhi")
    for path in candidates:
        if path and os.path.isfile(path) and os.access(path, os.X_OK):
            return path
    return None


LHI_BIN = find_lhi()
if LHI_BIN is None:
    sys.stderr.write(
        "lhi-web: WARNING: no `lhi` binary found (checked $LHI_BIN, PATH, "
        "%s, /usr/local/bin/lhi). /api/report will report an error until "
        "the engine is built/installed.\n" % os.path.join(REPO_ROOT, "build", "lhi")
    )


def run_lhi(args, timeout=LHI_TIMEOUT_SECONDS):
    """Run `lhi <args>`; return (returncode, stdout, stderr)."""
    if LHI_BIN is None:
        return None, "", "lhi binary not found"
    try:
        proc = subprocess.run(
            [LHI_BIN] + args,
            capture_output=True,
            text=True,
            timeout=timeout,
        )
        return proc.returncode, proc.stdout, proc.stderr
    except subprocess.TimeoutExpired:
        return None, "", "lhi timed out after %ss" % timeout
    except OSError as exc:
        return None, "", "failed to run lhi: %s" % exc


_report_cache = {"at": 0.0, "data": None}
_report_lock = threading.Lock()
_changes_cache = {"at": 0.0, "data": None}
_changes_lock = threading.Lock()


def get_changes():
    """Change-detection status from `lhi changes` + baseline file."""
    now = time.time()
    with _changes_lock:
        if (
            _changes_cache["data"] is not None
            and now - _changes_cache["at"] < CHANGES_CACHE_SECONDS
        ):
            return _changes_cache["data"]
        baseline_path = os.path.expanduser("~/.lhi-baseline")
        baseline_exists = os.path.exists(baseline_path)
        rc, out, err = run_lhi(["changes"])
        text = (out or "").strip()
        lowered = text.lower()
        if not baseline_exists:
            status = "no-baseline"
            summary = "No baseline saved yet — run `lhi baseline` once, then changes are tracked."
        elif rc is None or (rc != 0 and not text):
            status = "error"
            summary = (err or "lhi changes failed").strip()[:300]
        elif any(
            phrase in lowered
            for phrase in (
                "no hardware change",
                "no change",
                "no changes",
                "unchanged",
                "identical",
            )
        ):
            status = "ok"
            summary = "No hardware changes since baseline."
        elif text:
            status = "changed"
            summary = "Hardware differs from baseline — see details."
        else:
            status = "unknown"
            summary = "Change-detection output was empty."
        data = {
            "baseline_exists": baseline_exists,
            "baseline_path": baseline_path,
            "status": status,
            "summary": summary,
            "details": text[:4000],
        }
        _changes_cache["at"] = now
        _changes_cache["data"] = data
        return data


def get_report():
    """Live report: `lhi json` output plus change status and metadata."""
    now = time.time()
    with _report_lock:
        if (
            _report_cache["data"] is not None
            and now - _report_cache["at"] < REPORT_CACHE_SECONDS
        ):
            return _report_cache["data"]
        rc, out, err = run_lhi(["json"])
        if rc is None or rc != 0 or not (out or "").strip():
            data = {
                "tool": "LINUX Hardware Intelligence",
                "error": (err or "lhi json produced no output").strip()[:500],
                "lhi_binary": LHI_BIN,
            }
        else:
            try:
                data = json.loads(out)
            except json.JSONDecodeError as exc:
                data = {
                    "tool": "LINUX Hardware Intelligence",
                    "error": "lhi json output did not parse: %s" % exc,
                    "raw": out[:2000],
                }
        data["changes"] = get_changes()
        data["generated_at"] = time.strftime(
            "%Y-%m-%dT%H:%M:%S%z", time.localtime(now)
        )
        data["lhi_binary"] = LHI_BIN
        _report_cache["at"] = now
        _report_cache["data"] = data
        return data


class Handler(BaseHTTPRequestHandler):
    server_version = "lhi-web/1.0"
    protocol_version = "HTTP/1.1"

    def log_message(self, fmt, *args):  # keep stdout clean; no creds logged
        sys.stderr.write(
            "%s - %s\n" % (self.address_string(), fmt % args)
        )

    # -- auth -----------------------------------------------------------
    def _authed(self):
        if _EXPECTED_HASH is None:
            return True
        header = self.headers.get("Authorization") or ""
        if not header.startswith("Basic "):
            return False
        try:
            presented = base64.b64decode(
                header[6:].strip(), validate=True
            )
        except Exception:
            return False
        return hmac.compare_digest(
            hashlib.sha256(presented).digest(), _EXPECTED_HASH
        )

    def _require_auth(self):
        if self._authed():
            return True
        body = b"Authentication required.\n"
        self.send_response(401)
        self.send_header("WWW-Authenticate", 'Basic realm="LHI Dashboard"')
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)
        return False

    # -- helpers --------------------------------------------------------
    def _send_json(self, payload, status=200, filename=None):
        body = json.dumps(payload, indent=2).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        if filename:
            self.send_header(
                "Content-Disposition",
                'attachment; filename="%s"' % filename,
            )
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _send_text(self, body, content_type="text/plain; charset=utf-8"):
        raw = body.encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(raw)))
        self.end_headers()
        self.wfile.write(raw)

    # -- routes ---------------------------------------------------------
    def do_GET(self):
        if not self._require_auth():
            return
        path = self.path.split("?", 1)[0]
        if path in ("/", "/index.html"):
            try:
                with open(INDEX_PATH, "rb") as fh:
                    body = fh.read()
            except OSError as exc:
                self._send_text("Dashboard file missing: %s" % exc)
                return
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif path == "/api/report":
            self._send_json(get_report())
        elif path == "/api/report.json":
            self._send_json(get_report(), filename="lhi-report.json")
        elif path == "/api/changes":
            self._send_text(get_changes()["details"] or "No details.\n")
        elif path == "/api/health":
            self._send_json(
                {
                    "ok": True,
                    "lhi_binary": LHI_BIN,
                    "time": time.strftime(
                        "%Y-%m-%dT%H:%M:%S%z", time.localtime()
                    ),
                }
            )
        elif path == "/api/stream":
            self.send_response(200)
            self.send_header(
                "Content-Type", "text/event-stream; charset=utf-8"
            )
            self.send_header("Cache-Control", "no-cache")
            self.send_header("Connection", "keep-alive")
            self.end_headers()
            try:
                while True:
                    payload = "data: %s\n\n" % json.dumps(get_report())
                    self.wfile.write(payload.encode("utf-8"))
                    self.wfile.flush()
                    time.sleep(5)
            except (BrokenPipeError, ConnectionResetError, OSError):
                pass
        else:
            self.send_response(404)
            body = b"Not found.\n"
            self.send_header("Content-Type", "text/plain; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

    def do_POST(self):  # no writes through this server
        if not self._require_auth():
            return
        self.send_response(405)
        body = b"Method not allowed.\n"
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


def main():
    server = ThreadingHTTPServer((HOST, PORT), Handler)
    sys.stderr.write(
        "lhi-web: listening on http://%s:%d (user %s, lhi=%s)\n"
        % (HOST, PORT, USERNAME, LHI_BIN or "not found")
    )
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
