#!/bin/sh
# MIT License — Copyright 2025 Artur Iure Vianna Fernandes
set -eu
if [ $# != 1 ]; then echo "usage: bench/compare.sh PATH-TO-ANT-GAME" >&2; exit 2; fi
src=$(cd "$1" && pwd)
cd "$(dirname "$0")/.."
make ant
if ! ./ant opcodes | grep -qx sense; then
  echo "Stage-26 parity requires the Ant 1.x engine; use the pre-radius commit." >&2
  exit 2
fi
node bench/compare.js "$src"
