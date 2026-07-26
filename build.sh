#!/usr/bin/env bash
# Build the CountMemOps pass plugin out-of-tree against an installed LLVM.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"

# Pin to the LLVM whose llvm-config is on PATH (override LLVM_DIR if you have
# multiple LLVM installs).
LLVM_CMAKE_DIR="$(llvm-config --cmakedir)"

cmake -S "${HERE}" -B "${HERE}/build" \
      -DCMAKE_BUILD_TYPE=Release \
      -DLLVM_DIR="${LLVM_CMAKE_DIR}"

cmake --build "${HERE}/build" -j"$(getconf _NPROCESSORS_ONLN)"

echo
echo "Built: $(ls "${HERE}"/build/*CountMemOps*.so 2>/dev/null || true)"
