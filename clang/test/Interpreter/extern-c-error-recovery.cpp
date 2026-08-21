// REQUIRES: host-supports-jit
// RUN: cat %s | clang-repl 2>&1 | FileCheck %s

// An error inside an `extern "C"` definition must not take the interpreter down
// with it: the failed PTU's cleanup used to drop the extern-C decl from the
// IdResolver that Sema::ActOnPopScope then drops again, asserting on the next
// input. See the extern-C loop in IncrementalParser::CleanUpPTU.
//
// CHECK-DAG is used throughout because the JIT'd stdout writes and the driver's
// stderr diagnostics reach the pipe in a buffering-dependent order.

extern "C" void f() { undeclared_thing; }
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'

extern "C" int printf(const char *, ...);
printf("alive %d\n", 1);
// CHECK-DAG: alive 1

// A deleted destructor reached through a wrapper is the same shape of failure,
// and the shape CppInterOp's generated destructor wrappers hit.
class D { public: ~D() = delete; };
extern "C" void g(D *p) { delete p; }
// CHECK-DAG: error: attempt to use a deleted function

printf("alive %d\n", 2);
// CHECK-DAG: alive 2

%quit
