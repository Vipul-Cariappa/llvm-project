// REQUIRES: host-supports-jit
// RUN: cat %s | clang-repl 2>&1 | FileCheck %s

// A failed input must not take earlier declarations down with it, and must not
// leave anything of its own behind for a later input to trip over.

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
// CHECK-NOT: error: call to 'bar' is ambiguous

namespace N { void baz() { printf("baz\n"); } }
N::baz();
// CHECK-DAG: baz

// A name that only ever existed in a failed input stays gone.
namespace M { int m = undeclared_thing; }
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
int probe = M::m;
// CHECK-DAG: error: use of undeclared identifier 'M'

// A class survives a failed redefinition, and the failed definition does not
// become the one everybody sees.
struct T;
struct T { int a; }; int e1 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
T *tp = nullptr; printf("T reachable %d\n", tp == nullptr);
// CHECK-DAG: T reachable 1
struct T { int a; int b; };
printf("sizeof(T) = %d\n", (int)sizeof(T));
// CHECK-DAG: sizeof(T) = 

enum E : int;
enum E : int { A = 1 }; int e2 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
enum E : int { A = 1, B = 2 };
printf("B = %d\n", (int)B);
// CHECK-DAG: B = 2

// The body a failed input got as far as emitting must not be what gets called.
void f();
void f() { printf("f discarded\n"); } int e3 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
void f() { printf("f kept\n"); }
f();
// CHECK-DAG: f kept
// CHECK-NOT: f discarded

// Same for one overload of a set whose other overloads survive.
void g(int) { printf("g int\n"); }
void g(double) { printf("g discarded\n"); } int e4 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
g(1);
// CHECK-DAG: g int
void g(double) { printf("g kept\n"); }
g(1.5);
// CHECK-DAG: g kept
// CHECK-NOT: g discarded
g(1);
// CHECK-DAG: g int

// A template's pattern has a redeclaration chain of its own.
template <class X> struct Box;
template <class X> struct Box { X v; }; int e5 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
template <class X> struct Box { X v; int tag; };
Box<int> b; b.v = 5; b.tag = 6; printf("box %d %d\n", b.v, b.tag);
// CHECK-DAG: box 5 6

// So does a partial specialization, which the primary template keeps in its
// specialization list rather than in name lookup.
template <class X, class Y> struct Sel { int v = 0; };
template <class X> struct Sel<X, int>;
template <class X> struct Sel<X, int> { int v = 1; }; int e8 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
template <class X> struct Sel<X, int> { int v = 2; };
Sel<char, int> sp; printf("sel = %d\n", sp.v);
// CHECK-DAG: sel = 2
// The primary template is none the worse for it.
Sel<char, char> sg; printf("sel primary = %d\n", sg.v);
// CHECK-DAG: sel primary = 0

template <class X> X twice(X x, int y) { return x * y; }
template <class X> X twice(X x) { return x + x; } int e6 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
printf("twice = %d\n", twice(21, 2));
// CHECK-DAG: twice = 42
template <class X> X twice(X x) { return x * 2; }
printf("twice = %d\n", twice(21));
// CHECK-DAG: twice = 42

extern int gv;
int gv = 1; int e7 = undeclared_thing;
// CHECK-DAG: error: use of undeclared identifier 'undeclared_thing'
int gv = 9;
printf("gv = %d\n", gv);
// CHECK-DAG: gv = 9

%quit
