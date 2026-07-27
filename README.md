# count-mem-ops

[![build and run](https://github.com/trg-rgb/count-mem-ops/actions/workflows/build.yml/badge.svg)](https://github.com/trg-rgb/count-mem-ops/actions/workflows/build.yml)

An out-of-tree LLVM pass that walks every function in a module, counts the load
and store instructions, and prints per-function and module totals. Written for
the New Pass Manager, built and verified against LLVM 18.1.3.

Submitted for the LFX Mentorship coding challenge (software track) for
"Implementation of Tightly-Coupled Data-Flow Integrity in RISC-V". The load and
store sites this pass identifies are exactly the sites a Data-Flow Integrity pass
instruments, which is the connection the closing section explains.

## What is here

- `CountMemOps.cpp` — the pass, written for LLVM's New Pass Manager as an
  out-of-tree plugin.
- `test.c` — a small C program with two functions chosen to have different
  memory profiles (one load-heavy, one store-heavy).
- `CMakeLists.txt`, `build.sh` — build the plugin against an installed LLVM.
- `run.sh` — compile `test.c` to LLVM IR and run the pass on it.

## Requirements

LLVM and Clang 14 or newer with development files, and CMake 3.20+. The pass uses
only stable New-Pass-Manager APIs, so it builds unchanged across LLVM 14 to 18.
It was developed and verified on LLVM 18.1.3.

On Debian or Ubuntu: `sudo apt-get install llvm-18-dev clang-18 cmake`.

## Build and run

```
./build.sh      # configures with CMake and builds build/libCountMemOps.so
./run.sh        # emits test.ll at -O0 and runs the pass through opt
```

`run.sh` runs the pass directly through `opt`:

```
opt -load-pass-plugin=./build/libCountMemOps.so -passes=count-mem-ops \
    -disable-output test.ll
```

## Verified output

Running on `test.c` compiled at `-O0`:

```
=== count-mem-ops ===
  sum_array: 8 loads, 6 stores, 14 memory ops
  fill: 7 loads, 6 stores, 13 memory ops
  main: 3 loads, 2 stores, 5 memory ops
--- module total: 18 loads, 14 stores, 32 memory ops ---
```

I cross-checked these numbers against the raw IR rather than trusting the pass
blindly. Counting the actual `load` and `store` instructions in `test.ll` gives
18 loads and 14 stores, matching the pass exactly, per function and in total.

Reproduced on two independent machines, Windows/WSL2 and an x86-64 Ubuntu 24.04
container, both LLVM 18.1.3, with identical output. CI rebuilds the pass on every
push and asserts that the module total still matches a raw count of the `load`
and `store` instructions in the IR, so the badge above going green means the code
actually built and ran, not just that it compiled.

## Why `-O0`

At `-O0` every source-level memory access stays an explicit `load` or `store` in
the IR. At `-O2` the `mem2reg` pass promotes most of these locals into SSA
registers, which removes the corresponding loads and stores and lowers the
counts. That is worth being explicit about: what counts as a memory operation
depends on where in the pipeline you look. A pass that needs to see real memory
accesses has to run at a point where they still exist.

## Connection to the project

This challenge is the first step of Data-Flow Integrity instrumentation. DFI
records the identity of the last writer of each memory location at every store
(a SETDEF), and at every load checks the recorded writer against the statically
allowed set for that read (a CHECKDEF). So the load and store sites this pass
counts are exactly the sites a DFI pass would later instrument, which is why the
pass reports loads and stores separately rather than as one number: they map to
two different instrumentation actions. Extending this pass from counting those
sites to inserting instrumentation at them is the shape of the Phase 2 work.

I have since done exactly that. `riscv-dfi` takes this pass forward into a
working DFI implementation: it inserts SETDEF at every store and CHECKDEF at
every load against a shadow reaching-definition table, and catches a
non-control-data memory corruption that Control-Flow Integrity structurally
cannot see. It also carries a file-level map for porting the matching hardware
extension onto the BSC Sargantana core.
https://github.com/trg-rgb/riscv-dfi

## Design notes

- It is a module pass so it can walk every function; it only reads the IR and
  prints, so it returns `PreservedAnalyses::all()` and modifies nothing.
- Function declarations with no body (an external `printf`, for example) are
  skipped, since there is nothing to scan.
- Only first-class `load` and `store` instructions are counted. A fuller
  accounting for DFI would also consider memory-touching intrinsics such as
  `llvm.memcpy` and atomic read-modify-write instructions; those are called out
  here deliberately rather than silently ignored.

## License

MIT, see `LICENSE`.

Author: Tanmay Gulhane (github.com/trg-rgb).
