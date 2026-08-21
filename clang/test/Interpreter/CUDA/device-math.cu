// Tests that a kernel can call the libdevice math functions. The bitcode linked
// in by -mlink-builtin-bitcode has to stay available to every PTU, not just the
// first one, or the calls are left unresolved and the kernel silently never
// runs -- so check the computed values, not just that the launch reported no
// error.
// RUN: cat %s | clang-repl --cuda | FileCheck %s

extern "C" int printf(const char*, ...);

__global__ void test_func(float* out) { out[0] = sqrtf(16.0f); out[1] = logf(1.0f); out[2] = powf(2.0f, 10.0f); out[3] = fabsf(-1.5f); }

float var[4] = {-1.0f, -1.0f, -1.0f, -1.0f};
float* devptr = nullptr;
printf("cudaMalloc: %d\n", cudaMalloc((void **) &devptr, sizeof(var)));
// CHECK: cudaMalloc: 0

test_func<<<1,1>>>(devptr);
printf("CUDA Error: %d\n", cudaGetLastError());
// CHECK-NEXT: CUDA Error: 0

printf("cudaMemcpy: %d\n", cudaMemcpy(var, devptr, sizeof(var), cudaMemcpyDeviceToHost));
// CHECK-NEXT: cudaMemcpy: 0

printf("sqrtf(16) = %.1f\n", var[0]);
// CHECK-NEXT: sqrtf(16) = 4.0

printf("logf(1) = %.1f\n", var[1]);
// CHECK-NEXT: logf(1) = 0.0

printf("powf(2, 10) = %.1f\n", var[2]);
// CHECK-NEXT: powf(2, 10) = 1024.0

printf("fabsf(-1.5) = %.1f\n", var[3]);
// CHECK-NEXT: fabsf(-1.5) = 1.5

%quit
