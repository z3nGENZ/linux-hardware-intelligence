# LHI web dashboard

Premium minimal light dashboard for linux-hardware-intelligence, in the same
visual language as the P01 devh-devicelab dashboard (light, clean, sticky
glass header, rounded cards). Rex-local only.

## What it is

A thin Python-stdlib server (`server.py`, no third-party dependencies) that
runs the `lhi` C engine and serves its JSON. It does not modify the engine.

- `server.py` — HTTP server on `127.0.0.1:8081`, Basic Auth on every route.
  - `GET /` — dashboard
  - `GET /api/report` — live `lhi json` + change-detection status
  - `GET /api/report.json` — same report as a downloadable file
  - `GET /api/changes` — raw `lhi changes` output
  - `GET /api/stream` — Server-Sent Events, fresh report every 5 s
  - `GET /api/health` — liveness
- `index.html` — dashboard UI: CPU, memory, GPU(s), storage + SMART,
  network, thermal, PCI/USB counts, change-detection status, live refresh
  (SSE with polling fallback), JSON download.
- `lhi-web.service` — systemd user unit (modelled on P01's
  `devicelab-web.service`).
- `deploy.sh` — one-command deploy on Rex (build, password, service, smoke
  test). Run it on Rex from the repo root: `bash web/deploy.sh`.

## Security

- Binds loopback only (`127.0.0.1:8081`); no tunnel, DNS, port-forwarding or
  public exposure.
- HTTP Basic Auth (`admin` + a strong random password) is required before any
  route serves data; unauthenticated requests get `401`. The server refuses
  to start without the password file.
- Password lives **only** in `~/.deploy-secrets/lhi-web.pass` on Rex
  (dir `700`, file `600`), generated on Rex by `deploy.sh`. It is never
  committed, never logged, never printed.

## Run it manually

```bash
bash web/deploy.sh        # on Rex, from the repo root
# or, for a one-off test (needs the password file to exist):
python3 web/server.py
```

Then open http://rex:8081 and sign in as `admin`.
