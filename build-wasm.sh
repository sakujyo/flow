#!/bin/sh
set -eu

CLANG=${CLANG:-clang}
OUT=${1:-my64.wasm}

"$CLANG" --target=wasm32 -std=c11 -O2 \
    -ffreestanding -fno-builtin -nostdlib \
    cpu.c wasm_api.c \
    -Wl,--no-entry \
    -Wl,--export-memory \
    -Wl,--initial-memory=262144 \
    -o "$OUT"
