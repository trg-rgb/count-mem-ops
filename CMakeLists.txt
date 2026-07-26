cmake_minimum_required(VERSION 3.20)
project(CountMemOps LANGUAGES CXX)

# Locate an installed LLVM via its exported CMake package. Point CMake at a
# specific LLVM with -DLLVM_DIR=$(llvm-config --cmakedir) if you have several.
find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

include_directories(SYSTEM ${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build the pass as a loadable module (a shared object opt can dlopen).
add_library(CountMemOps MODULE CountMemOps.cpp)

# LLVM is usually built without RTTI; a plugin compiled with RTTI can fail to
# load or link. Match whatever this LLVM was built with.
if(NOT LLVM_ENABLE_RTTI)
  target_compile_options(CountMemOps PRIVATE -fno-rtti)
endif()

# macOS: let symbols resolve against opt at load time.
if(APPLE)
  target_link_options(CountMemOps PRIVATE -undefined dynamic_lookup)
endif()
