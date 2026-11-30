#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
LEVEL="${1:-1}"
if [[ "$LEVEL" != 1 && "$LEVEL" != 2 ]]; then echo 'Usage: bash scripts/start.sh 1|2'; exit 2; fi
SOURCE="Node-RED/level-${LEVEL}-flow.json"
[[ -f "$SOURCE" ]] || { echo "Missing $SOURCE"; exit 1; }
mkdir -p .runtime .logs
if [[ ! -x node_modules/.bin/node-red || ! -d .runtime/node_modules/node-red-dashboard ]]; then
  echo '[SETUP] Node-RED not installed; running setup first...'
  bash scripts/setup.sh
fi
python3 scripts/validate.py
if [[ -f .runtime/node-red.pid ]]; then
  OLD_PID="$(cat .runtime/node-red.pid || true)"
  if [[ "$OLD_PID" =~ ^[0-9]+$ ]] && kill -0 "$OLD_PID" 2>/dev/null; then
    echo "[STOP] Previous Node-RED PID=$OLD_PID"
    kill "$OLD_PID" 2>/dev/null || true
    for _ in $(seq 1 20); do
      kill -0 "$OLD_PID" 2>/dev/null || break
      sleep 1
    done
  fi
fi
if command -v fuser >/dev/null 2>&1 && fuser -n tcp 1880 >/dev/null 2>&1; then
  echo '[ERROR] Port 1880 used by another process. Close it before restarting.'
  exit 1
fi
cp "$SOURCE" .runtime/flows.json
printf '%s
' "$LEVEL" > .runtime/level.txt
nohup ./node_modules/.bin/node-red -s "$(pwd)/Node-RED/settings.js" -u "$(pwd)/.runtime" > .logs/node-red.log 2>&1 < /dev/null &
pid=$!
echo "$pid" > .runtime/node-red.pid
for _ in $(seq 1 35); do
  if curl --max-time 2 -fsS http://127.0.0.1:1880/red/ >/dev/null 2>&1; then
    echo "[OK] Node-RED Level $LEVEL is running: port 1880"
    echo '[OPEN] Codespaces PORTS -> port 1880 -> Open in browser -> add /ui'
    echo '[EDITOR] append /red/'
    echo '[LOG] tail -f .logs/node-red.log'
    exit 0
  fi
  if ! kill -0 "$pid" 2>/dev/null; then
    echo '[ERROR] Node-RED process exited. Last 60 log lines:'
    tail -60 .logs/node-red.log
    exit 1
  fi
  sleep 2
done
echo '[WARNING] Node-RED not responding yet. Check: tail -60 .logs/node-red.log'
exit 1
