#!/usr/bin/env sh
set -eu
SOURCE=${1:-.}
OUTPUT=${2:-./dist}
NAME=${3:-Builder-UPT}
VERSION=${4:-1.0.0}
python -m pytest
python -m builder_upt.cli package "$SOURCE" --output "$OUTPUT" --name "$NAME" --version "$VERSION"
printf 'Portable package created in %s\n' "$OUTPUT"
