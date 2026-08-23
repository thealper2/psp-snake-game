#!/bin/bash
# Runs `make` for the PSP project inside WSL with the pspdev toolchain on PATH.
# Usage (from Windows):  wsl -d Ubuntu -- bash tools/wsl-make.sh [make args...]
set -e
export PSPDEV="${PSPDEV:-$HOME/pspdev}"
export PATH="$PSPDEV/bin:$PSPDEV/psp/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin"
cd "$(dirname "$0")/.."
exec make "$@"
