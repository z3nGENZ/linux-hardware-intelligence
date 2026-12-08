#!/bin/bash
# Deploy the LHI web dashboard on Rex (run ON Rex, from the repo root).
# Idempotent: re-running it re-installs the unit and restarts the service.
# It NEVER prints the password. The password lives only in
# ~/.deploy-secrets/lhi-web.pass (dir 700, file 600) and is generated here
# on Rex if it does not exist yet.
set -euo pipefail

REPO="$HOME/muse-home/z3n/linux-hardware-intelligence"
SECRETS_DIR="$HOME/.deploy-secrets"
PASS_FILE="$SECRETS_DIR/lhi-web.pass"
UNIT_SRC="$REPO/web/lhi-web.service"
UNIT_DST="$HOME/.config/systemd/user/lhi-web.service"

cd "$REPO"

# 1. Build the C engine if needed (server falls back gracefully without it,
#    but the dashboard needs a real `lhi` binary for live data).
if ! command -v lhi >/dev/null 2>&1 && [ ! -x "$REPO/build/lhi" ]; then
  echo "==> Building lhi (cmake)..."
  cmake -B build -DCMAKE_BUILD_TYPE=Release
  cmake --build build
fi

# 2. Basic Auth password — generate once on Rex, never print, never commit.
mkdir -p -m 700 "$SECRETS_DIR"
if [ ! -s "$PASS_FILE" ]; then
  echo "==> Generating dashboard password..."
  openssl rand -base64 24 | tr -d '\n' > "$PASS_FILE"
  chmod 600 "$PASS_FILE"
  echo "==> Password generated (stored only in $PASS_FILE)."
else
  chmod 600 "$PASS_FILE"
  echo "==> Password file already exists; keeping it."
fi

# 3. Install + enable + start the systemd user service.
mkdir -p "$HOME/.config/systemd/user"
cp "$UNIT_SRC" "$UNIT_DST"
systemctl --user daemon-reload
systemctl --user enable --now lhi-web.service

# 4. Smoke test with auth (password read from the file, never echoed).
sleep 2
echo "==> Service status:"
systemctl --user is-active lhi-web.service
echo "==> HTTP smoke test:"
curl -s -o /dev/null -w "dashboard: %{http_code}\n" \
  -u "admin:$(cat "$PASS_FILE")" http://127.0.0.1:8081/
curl -s -o /dev/null -w "api/report: %{http_code}\n" \
  -u "admin:$(cat "$PASS_FILE")" http://127.0.0.1:8081/api/report
curl -s -o /dev/null -w "no-auth (expect 401): %{http_code}\n" \
  http://127.0.0.1:8081/api/report
echo "==> Dashboard live at http://rex:8081 (user: admin)"
