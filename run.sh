#!/usr/bin/env bash
# Compile the test program to LLVM IR and run the count-mem-ops pass on it.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"

# The plugin filename carries a "lib" prefix on Linux and not always on macOS;
# accept either.
PLUGIN="${HERE}/build/libCountMemOps.so"
[ -f "${PLUGIN}" ] || PLUGIN="${HERE}/build/CountMemOps.so"
if [ ! -f "${PLUGIN}" ]; then
  echo "Plugin not found. Run ./build.sh first." >&2
  exit 1
fi

# 1. C -> LLVM IR at -O0 so every source-level memory access is an explicit
#    load/store (see the note in test.c).
clang -O0 -g0 -emit-llvm -S "${HERE}/test.c" -o "${HERE}/test.ll"

# 2. Run our pass through opt's New Pass Manager. -disable-output because the
#    pass only prints; we are not writing a transformed module.
opt -load-pass-plugin="${PLUGIN}" -passes=count-mem-ops -disable-output "${HERE}/test.ll"
