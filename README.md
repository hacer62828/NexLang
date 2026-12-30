# NexLang

NexLang is a command-oriented programming language with its own .nexl source syntax. The project now includes a separate C++17 compiler prototype with a lexer, parser, type checker, and native compilation path.

**NexLang source is not Rust source.** The NexLang frontend owns its grammar and parser. Rust keyword spellings are rejected as source-language words, and .nexl files are never sent through the Rust parser.

## Try the compiler

Requirements: CMake 3.16+, a C++17 compiler, and an installed C compiler such as GCC or Clang.

    cmake -S compiler/nexlang_frontend -B build/nexlang
    cmake --build build/nexlang --parallel

Create hello.nexl:

    when local entity start action "print" active text result prints (##"hello sunshine"##)

Compile it into a native executable:

    ./build/nexlang/nexlangc hello.nexl -o hello

Run it:

    ./hello

Ready-to-run programs are in the [examples folder](examples/): hello, math, and functions.

The compiler supports --help, --check for validation, and --emit-c to inspect the generated C backend source. The C compiler can be selected with --cc clang or the CC environment variable; by default the command is cc.

## Current implemented subset

Print output, typed storage, arithmetic and boolean expressions, comparisons, conditions, repetitions, typed functions, function calls, and basic compile-time name/type checks are implemented in the prototype. The backend emits C11 and invokes a native C compiler to build the executable.

Arrays, file I/O, networking, tasks, classes, system access, and explicit memory-management statements remain planned features. The compiler reports unsupported forms rather than accepting them as if they worked.

## Project files

- [Language specification](NEXLANG_LANGUAGE_SPEC.md)
- [Compiler implementation and build guide](compiler/nexlang_frontend/README.md)
- [Compiler source](compiler/nexlang_frontend/src/main.cpp)
- [Frontend CI](.github/workflows/nexlang-frontend.yml)

## Repository transition

The NexLang compiler is a separate implementation path. The repository still contains the inherited Rust compiler/toolchain source tree; it has not been transformed or removed by this compiler work. The generated C is only a backend intermediate used to produce native executables. It does not make C or Rust the source language users write in .nexl files. Retained third-party code remains subject to its applicable license terms.
