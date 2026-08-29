// Tests that an expression's value comes back when CUDA is enabled. Value
// printing rewrites the expression a top-level statement holds using the
// interpreter's Sema, which belongs to the host instance -- but the device
// instance parses every input too, and it was handed the same value-printing
// consumer. The host Sema then built a cast over a device-side expression and
// looked its location up in the host's SourceManager, tripping
// "Invalid SLocOffset or bad function choice" in SourceManager::getFileIDLoaded.
// RUN: cat %s | clang-repl --cuda | FileCheck %s

int x = 42;

x
// CHECK: (int) 42

x + 1
// CHECK: (int) 43

%quit
