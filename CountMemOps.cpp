// CountMemOps.cpp - count memory load and store instructions.
//
// An out-of-tree LLVM plugin pass for the New Pass Manager. It walks every
// function in a module, counts the load and store instructions, and prints the
// per-function and module totals.
//
// Loads and stores are reported separately, not as one number, because they map
// to two different Data-Flow Integrity instrumentation actions: a SETDEF at each
// store and a CHECKDEF at each load.
//
#include "llvm/IR/Function.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"
#include "llvm/Support/raw_ostream.h"
using namespace llvm;
namespace {
struct CountMemOpsPass : public PassInfoMixin<CountMemOpsPass> {
  PreservedAnalyses run(Module &M, ModuleAnalysisManager &) {
    uint64_t TotalLoads = 0;
    uint64_t TotalStores = 0;
    outs() << "=== count-mem-ops ===\n";
    for (const Function &F : M) {
      if (F.isDeclaration())
        continue;
      uint64_t FuncLoads = 0;
      uint64_t FuncStores = 0;
      for (const BasicBlock &BB : F) {
        for (const Instruction &I : BB) {
          if (isa<LoadInst>(I))
            FuncLoads++;
          else if (isa<StoreInst>(I))
            FuncStores++;
        }
      }
      TotalLoads += FuncLoads;
      TotalStores += FuncStores;
      outs() << "  " << F.getName() << ": " 
             << FuncLoads << " loads, " 
             << FuncStores << " stores, " 
             << (FuncLoads + FuncStores) << " memory ops\n";
    }
    outs() << "--- module total: " << TotalLoads << " loads, " 
           << TotalStores << " stores, " 
           << (TotalLoads + TotalStores) << " memory ops ---\n";
    return PreservedAnalyses::all();
  }
  static bool isRequired() { return true; }
};
} // namespace
extern "C" LLVM_ATTRIBUTE_WEAK PassPluginLibraryInfo llvmGetPassPluginInfo() {
  return {
    LLVM_PLUGIN_API_VERSION, "CountMemOps", LLVM_VERSION_STRING,
    [](PassBuilder &PB) {
      PB.registerPipelineParsingCallback(
        [](StringRef Name, ModulePassManager &MPM,
           ArrayRef<PassBuilder::PipelineElement>) {
          if (Name == "count-mem-ops") {
            MPM.addPass(CountMemOpsPass());
            return true;
          }
          return false;
        });
    }
  };
}
