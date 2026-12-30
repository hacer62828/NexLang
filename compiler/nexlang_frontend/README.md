# NexLang Frontend — v0.1

This directory contains the first independent NexLang source frontend. It is a C++17 lexer and recursive-descent parser with a strict NexLang grammar. It does **not** call the Rust lexer or Rust parser.

## What it does now

- Reads UTF-8 .nex source.
- Recognizes NexLang tokens, ##...## text literals, quoted names, expressions, and command phrases.
- Parses the initial syntax subset: print actions, storage create/change/read/delete, arithmetic calculations, conditions, counted and duration-based repetitions, function declarations/calls, and module imports.
- Rejects Rust keyword spellings as source-language words, including the shared spellings that the old draft had accidentally reused.
- Reports source line and column for syntax errors.

This is currently a **syntax checker/parser prototype**. It does not yet type-check complete programs, generate the production NexLang IR, emit native machine code, or link executables. Features not implemented by this parser are reported as unsupported rather than being sent to a Rust parser.

## Build

Requirements: CMake 3.16 or newer and a C++17 compiler.

From the repository root:

    cmake -S compiler/nexlang_frontend -B build/nexlang
    cmake --build build/nexlang --parallel
    ctest --test-dir build/nexlang --output-on-failure

Check a source file:

    ./build/nexlang/nexlang-check path/to/program.nex

On Windows, run build\nexlang\nexlang-check.exe.

## Small example

    when local entity start action "print" active text result prints (##"hello sunshine"##)

## Source-language rule

NexLang source uses its own commands and vocabulary. The command context is when local entity; storage declarations use kind; duration-based repetition uses during; boolean values are enabled and disabled; condition alternatives use otherwise. Rust-style declarations such as fn main(), let value, and brace-delimited Rust blocks are not NexLang syntax.

See the repository's NEXLANG_LANGUAGE_SPEC.md for the full design and current implementation status.
