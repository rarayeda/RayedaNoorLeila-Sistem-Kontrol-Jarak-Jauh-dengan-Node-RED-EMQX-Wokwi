#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
echo '[SETUP] Node-RED runtime (Codespaces only)...'
npm install --no-audit --no-fund
mkdir -p .runtime
if [[ ! -e .runtime/package.json ]]; then
  cat > .runtime/package.json <<'EOF'
{
  "name": "node-red-userdir-challenge",
  "private": true,
  "version": "1.0.0",
  "dependencies": {
    "node-red-dashboard": "3.6.6"
  }
}
EOF
fi
echo '[SETUP] Node-RED Dashboard palette inside the userDir...'
npm install --prefix .runtime --no-audit --no-fund
python3 scripts/validate.py
echo '[OK] Dependencies and static checks completed.'
