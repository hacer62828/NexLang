# NexLang

NexLang is a command-oriented programming language project. Its source files use the dedicated `.nex` syntax defined in [NEXLANG_LANGUAGE_SPEC.md](NEXLANG_LANGUAGE_SPEC.md).

**NexLang source is not Rust source.** The NexLang frontend has its own lexer and parser, rejects Rust keyword spellings as source-language words, and never falls back to the Rust parser.

## Current frontend

The first frontend prototype is in [compiler/nexlang_frontend](compiler/nexlang_frontend/README.md). It is written in C++17 and currently checks a documented subset of NexLang:

- Print actions and arithmetic expressions
- Storage creation, change, reading, and deletion
- Conditions and repetitions
- Function declarations and calls
- Module imports
- NexLang-specific block endings

The frontend currently validates and parses syntax; it does **not yet** emit native executables. Type checking, the production NexLang intermediate representation, runtime, and native code generation are still planned.

## Build the frontend

Requirements: CMake 3.16+ and a C++17 compiler.

    cmake -S compiler/nexlang_frontend -B build/nexlang
    cmake --build build/nexlang --parallel
    ctest --test-dir build/nexlang --output-on-failure

Run the checker:

    ./build/nexlang/nexlang-check path/to/program.nex

## Language example

    when local entity start action "print" active text result prints (##"hello sunshine"##)

## Project status and repository note

The NexLang frontend is a new, separate component. The repository still contains a large inherited Rust compiler/toolchain source tree while the project transitions toward its own compiler. That tree has not been rewritten by adding the NexLang frontend, and this README does not claim that it has. Retained third-party source remains subject to its applicable license terms.

The immediate development path is to expand the NexLang parser, add semantic/type checks, define the NexLang IR and runtime, and then implement a native backend. Features are marked implemented only when they have passing positive and negative tests.
