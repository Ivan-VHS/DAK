#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."
printf '%s\n' \
  'FASHN Human Parser inherits the NVIDIA SegFormer licence.' \
  'Its use is limited to permitted research/evaluation purposes; commercial use is not granted.' \
  'Review ai/README.md and the linked licence before continuing.'
printf 'Type YES only if your intended use is permitted: '
read answer
[ "$answer" = "YES" ] || { echo 'Moi AI was not started.'; exit 2; }
python -m ai.server --host 127.0.0.1 --port 8765 --allow-research-evaluation --allow-cpu
