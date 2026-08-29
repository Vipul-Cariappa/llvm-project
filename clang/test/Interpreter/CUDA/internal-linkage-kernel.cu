// Tests kernels that have internal linkage in the source: a static one and one
// in an anonymous namespace. The device side gives such a kernel external
// linkage so the host can find it in the fatbinary, but the host stub stayed
// discardable, so it was emitted -- and registered with the CUDA runtime --
// in whichever later PTU first launched the kernel, against that PTU's
// fatbinary, which holds no device code. The launch then failed with
// cudaErrorInvalidResourceHandle (400) and the kernel never ran, so check the
// values written back, not just the launch status.
// RUN: cat %s | clang-repl --cuda | FileCheck %s

extern "C" int printf(const char*, ...);

__global__ void extern_kernel(int* out) { *out = 11; }
static __global__ void static_kernel(int* out) { *out = 22; }
namespace { __global__ void anon_kernel(int* out) { *out = 33; } }

int var = -1;
int* devptr = nullptr;
printf("cudaMalloc: %d\n", cudaMalloc((void **) &devptr, sizeof(int)));
// CHECK: cudaMalloc: 0

extern_kernel<<<1,1>>>(devptr);
printf("extern error: %d\n", (int) cudaGetLastError());
// CHECK-NEXT: extern error: 0
cudaMemcpy(&var, devptr, sizeof(int), cudaMemcpyDeviceToHost);
printf("extern value: %d\n", var);
// CHECK-NEXT: extern value: 11

static_kernel<<<1,1>>>(devptr);
printf("static error: %d\n", (int) cudaGetLastError());
// CHECK-NEXT: static error: 0
cudaMemcpy(&var, devptr, sizeof(int), cudaMemcpyDeviceToHost);
printf("static value: %d\n", var);
// CHECK-NEXT: static value: 22

anon_kernel<<<1,1>>>(devptr);
printf("anonymous error: %d\n", (int) cudaGetLastError());
// CHECK-NEXT: anonymous error: 0
cudaMemcpy(&var, devptr, sizeof(int), cudaMemcpyDeviceToHost);
printf("anonymous value: %d\n", var);
// CHECK-NEXT: anonymous value: 33

%quit
