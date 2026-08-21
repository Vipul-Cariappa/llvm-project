// A kernel launch written at a clang-repl prompt is a top-level statement, and
// a top-level statement has no enclosing function for IdentifyTarget to read a
// target off. The device pass fell back to the host+device default and built
// the launch as a device-side one, through cudaLaunchDevice. But the
// interpreter runs a top-level statement on the host, so it has to go through
// the ordinary host launch path -- the same one the host pass builds.
//
// RUN: %clang_cc1 -fcuda-is-device -fincremental-extensions -ast-dump %s \
// RUN:   | FileCheck %s
// RUN: %clang_cc1 -fincremental-extensions -ast-dump %s | FileCheck %s

#include "Inputs/cuda.h"

__global__ void kernel(int x) {}

kernel<<<1, 1>>>(42);

// CHECK:      TopLevelStmtDecl
// CHECK-NEXT:   CUDAKernelCallExpr
// CHECK:        DeclRefExpr {{.*}} Function {{.*}} 'cudaConfigureCall'
