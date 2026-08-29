// Tests launching a kernel from the same input that defines it. Both the
// launch and the constructor that registers the kernel with the CUDA runtime
// end up in one module, and a top-level statement is itself a global
// initializer, so the launch used to run before the registration did and fail
// with cudaErrorInvalidResourceHandle. This is the shape every device-side
// Thrust/CUB algorithm has: the kernel template is instantiated by the same
// input that launches it.
// RUN: cat %s | clang-repl --cuda | FileCheck %s

extern "C" int printf(const char*, ...);

int var = -1;
int* devptr = nullptr;
printf("cudaMalloc: %d\n", cudaMalloc((void **) &devptr, sizeof(int)));
// CHECK: cudaMalloc: 0

__global__ void test_func(int* out) { *out = 42; } test_func<<<1,1>>>(devptr);
printf("CUDA Error: %d\n", (int) cudaGetLastError());
// CHECK-NEXT: CUDA Error: 0

printf("cudaMemcpy: %d\n", cudaMemcpy(&var, devptr, sizeof(int), cudaMemcpyDeviceToHost));
// CHECK-NEXT: cudaMemcpy: 0

printf("Value: %d\n", var);
// CHECK-NEXT: Value: 42

%quit
