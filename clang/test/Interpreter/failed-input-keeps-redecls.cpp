// REQUIRES: host-supports-jit
// RUN: cat %s | clang-repl 2>&1 | FileCheck %s

// A failed input must not take earlier declarations down with it.
// See llvm/llvm-project#201844.
//
// Re-opening a namespace creates a redeclaration that replaces its predecessor
// in the enclosing lookup list, so discarding the failed PTU used to erase the
// name outright and make every earlier declaration of N unreachable. What the
// failed input put *inside* N has to go, though, or a later correct definition
// of the same member collides with the half-parsed one.
//
// CHECK-DAG is used throughout: the JIT'd stdout writes and the driver's
// stderr diagnostics reach the pipe in a buffering-dependent order.

extern "C" int printf(const char *, ...);

namespace N { struct S { int v; }; void foo() { printf("foo\n"); } }

namespace N { void bar() { printf("bar\n" } }
// CHECK-DAG: error: expected ')'

// Everything N held before the failed input is still reachable.
N::foo();
// CHECK-DAG: foo
N::S s; s.v = 7; printf("s.v = %d\n", s.v);
// CHECK-DAG: s.v = 7

// N is still open for business, and bar is free to be defined properly.
namespace N { void bar() { printf("bar\n"); } }
N::bar();
// CHECK-DAG: bar

namespace N { void baz() { printf("baz\n"); } }
N::baz();
// CHECK-DAG: baz

// A name that only ever existed in a failed input stays gone.
namespace M { int m = undeclared_thing; }
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
int probe = M::m;
// CHECK-DAG: error: use of undeclared identifier 'M'

// A class, likewise, survives a failed redefinition.
struct T;
struct T { int v = undeclared_thing; };
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
T *tp = nullptr; printf("T reachable %d\n", tp == nullptr);
// CHECK-DAG: T reachable 1

%quit
