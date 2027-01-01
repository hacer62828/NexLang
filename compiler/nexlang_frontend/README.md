# NexLang Compiler — v0.2

This directory contains the first end-to-end NexLang compiler prototype. The frontend is written in C++17 and owns its lexer, parser, typed intermediate representation, and semantic checks. The native backend generates C11 as a compiler intermediate and invokes an installed GCC- or Clang-compatible C compiler to produce a platform-native executable.

NexLang source is **not Rust**. The compiler does not call the Rust lexer or parser, and Rust keyword spellings are rejected as source-language words.

## Implemented language subset

- Text, whole-number, decimal, flag, and empty values.
- Print actions.
- Storage creation, assignment, reading, and deletion.
- Arithmetic, comparisons, and boolean expressions.
- Conditions with otherwise branches.
- Counted and condition-based repetitions.
- Typed functions, parameters, return values, and function calls.
- A placeholder math module import (the built-in math operators are part of the language).
- Compile-time name resolution and basic type checking.

Unsupported syntax is rejected with a source location. Arrays, file I/O, networking, tasks, classes, system access, and explicit memory operations are still design work and are not claimed to compile yet.

## Build the compiler

Requirements: CMake 3.16+, a C++17 compiler, and an installed C11 compiler such as GCC or Clang.

    cmake -S compiler/nexlang_frontend -B build/nexlang
    cmake --build build/nexlang --parallel
    ctest --test-dir build/nexlang --output-on-failure

The compiler executable is:

    ./build/nexlang/nexlangc --version
    ./build/nexlang/nexlangc --help

## Compile and run a NexLang program

Runnable examples are in the repository's examples directory: hello.nexl, math.nexl, and functions.nexl.

Example hello.nexl:

    when local entity start action "print" active text result prints (##"hello sunshine"##)

Compile it:

    ./build/nexlang/nexlangc hello.nexl -o hello

Run the native executable:

    ./hello

The compiler uses cc by default. Choose another installed compiler with:

    ./build/nexlang/nexlangc hello.nexl -o hello --cc clang

Validate without producing an executable:

    ./build/nexlang/nexlangc --check hello.nexl

Inspect the generated C backend source:

    ./build/nexlang/nexlangc --emit-c hello.nexl -o hello.c

## Pipeline

1. NexLang lexer produces NexLang tokens.
2. Recursive-descent parser builds the NexLang syntax tree.
3. Semantic analysis resolves storage and function names and checks expression and function types.
4. The typed NexLang tree is lowered to backend-ready statements and expressions.
5. The C backend emits C11 runtime calls and native program functions.
6. The selected C compiler optimizes and links a native executable.

The C backend is an implementation bridge, not the NexLang source language. Users write .nexl files only.

## Current limitations

This is an early compiler subset, not a finished production language. The current backend uses a small tagged-value runtime, and its behavior and performance need more testing. It is not yet a direct LLVM or machine-code backend. Optimization quality is inherited from the selected C compiler. Cross-platform process launching and toolchain discovery still need dedicated handling.

The repository root still contains the inherited Rust compiler/toolchain tree. The NexLang compiler is now a separate component, but that old tree has not been rewritten or removed by these commits. Third-party source and licensing obligations in retained code remain separate from the NexLang grammar.## Current implementation

The compiler uses a NexLang-specific lexer/parser, semantic checker, typed IR and C11 native backend. Its tested subset includes primitive values, lists, records, managed memory, bounded borrowed buffers, typed functions, file/directory operations, system/process inspection, sockets, tasks, errors and native exports.

For game-engine interop, use bufferval for a borrowed pointer-plus-length span. countbuf returns the declared byte length; readf32, readf64, readu32, readi64 and matching write commands perform bounds-checked access. Exported functions use fixed-width C ABI signatures and only accept the supported native kinds.

Build a shared library with:

    ./build/nexlang/nexlangc --shared module.nexl -o libmodule.so

C11 is generated internally by the compiler; the physics implementation remains NexLang source. This backend is not direct LLVM code generation. Check the language specification for the supported ABI mapping and lifetime rules.

## Implemented language subset

- Text, whole-number, decimal, flag, and empty values.
- Print actions.
- Storage creation, assignment, reading, and deletion.
- Arithmetic, comparisons, and boolean expressions.
- Conditions with otherwise branches.
- Counted and condition-based repetitions.
- Typed functions, parameters, return values, and function calls.
- A placeholder math module import (the built-in math operators are part of the language).
- Compile-time name resolution and basic type checking.

Unsupported syntax is rejected with a source location. Arrays, file I/O, networking, tasks, classes, system access, and explicit memory operations are still design work and are not claimed to compile yet.

## Build the compiler

Requirements: CMake 3.16+, a C++17 compiler, and an installed C11 compiler such as GCC or Clang.

    cmake -S compiler/nexlang_frontend -B build/nexlang
    cmake --build build/nexlang --parallel
    ctest --test-dir build/nexlang --output-on-failure

The compiler executable is:

    ./build/nexlang/nexlangc --version
    ./build/nexlang/nexlangc --help

## Compile and run a NexLang program

Runnable examples are in the repository's examples directory: hello.nexl, math.nexl, and functions.nexl.

Example hello.nexl:

    when local entity start action "print" active text result prints (##"hello sunshine"##)

Compile it:

    ./build/nexlang/nexlangc hello.nexl -o hello

Run the native executable:

    ./hello

The compiler uses cc by default. Choose another installed compiler with:

    ./build/nexlang/nexlangc hello.nexl -o hello --cc clang

Validate without producing an executable:

    ./build/nexlang/nexlangc --check hello.nexl

Inspect the generated C backend source:

    ./build/nexlang/nexlangc --emit-c hello.nexl -o hello.c

## Pipeline

1. NexLang lexer produces NexLang tokens.
2. Recursive-descent parser builds the NexLang syntax tree.
3. Semantic analysis resolves storage and function names and checks expression and function types.
4. The typed NexLang tree is lowered to backend-ready statements and expressions.
5. The C backend emits C11 runtime calls and native program functions.
6. The selected C compiler optimizes and links a native executable.

The C backend is an implementation bridge, not the NexLang source language. Users write .nexl files only.

## Current limitations

This is an early compiler subset, not a finished production language. The current backend uses a small tagged-value runtime, and its behavior and performance need more testing. It is not yet a direct LLVM or machine-code backend. Optimization quality is inherited from the selected C compiler. Cross-platform process launching and toolchain discovery still need dedicated handling.

The repository root still contains the inherited Rust compiler/toolchain tree. The NexLang compiler is now a separate component, but that old tree has not been rewritten or removed by these commits. Third-party source and licensing obligations in retained code remain separate from the NexLang grammar.
