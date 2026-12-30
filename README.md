# NexLang

**NexLang is an independent, command-oriented programming language project.** It has its own source syntax, vocabulary, grammar, compiler frontend, and language specification. Source programs use the `.nexl` extension.

The goal is to make NexLang a distinct language rather than Rust with renamed keywords. The NexLang frontend parses NexLang source directly; it does not send `.nexl` programs through the Rust parser.

> **Language status:** The vocabulary and feature catalogue below describes the language design. Only the implemented subset listed in [Current implementation](#current-implementation) is currently executable by the compiler prototype. Planned vocabulary is not automatically supported by the compiler.

## Language identity

- **Name:** NexLang
- **Source extension:** `.nexl`
- **Compiler frontend:** C++17 prototype
- **Current backend:** generated C11 compiled by an installed native C compiler
- **Design direction:** explicit, descriptive, command-oriented syntax with a large, distinctive vocabulary
- **Grammar:** NexLang-owned; Rust-style source syntax is not accepted

## NexLang vocabulary

This catalogue separates the vocabulary already defined by the language specification from the broader proposed vocabulary areas. A word appearing in the design catalogue does not mean that the current compiler implements it.

### Core command and statement vocabulary

| Word or phrase | Meaning |
|---|---|
| `when` | Begins a conditional or command-context statement |
| `local entity` | Identifies the current local program entity/context |
| `start action` | Starts a named operation |
| `active text` | Selects a text operation |
| `result prints` | Sends a text result to output |
| `create storage` | Declares named storage |
| `change storage` | Changes a stored value |
| `read storage` | Reads a stored value |
| `delete storage` | Removes named storage |
| `kind` | Specifies a value's type |
| `value` | Supplies a value |
| `into` | Names a destination |
| `result stores` | Stores an operation's result |
| `calculate` | Selects a calculation operation |
| `active math` | Selects mathematical evaluation |
| `check value` | Begins a value condition |
| `then` | Begins the body of a condition |
| `otherwise` | Selects the alternative condition branch |
| `during` | Introduces a continuing condition |
| `repeat action` | Begins a repetition operation |
| `count` | Supplies a repetition count |
| `times` | Specifies the number of repetitions |
| `stop repetition` | Ends the current repetition |
| `skip repetition` | Skips to the next repetition |
| `create function` | Declares a function |
| `start function` | Calls a function |
| `inputs` | Declares function parameters |
| `returns` | Declares a function result type |
| `result returns` | Returns a function result |
| `create collection` | Declares a collection |
| `add value` | Adds an item to a collection |
| `read collection` | Reads a collection item |
| `remove collection` | Removes a collection item |
| `import module` | Imports a module |
| `start module action` | Invokes a module operation |
| `attempt operation` | Begins an error-handled operation |
| `detect error` | Selects the error-handling branch |
| `end condition`, `end repetition`, `end function`, `end class`, `end task`, `end attempt`, `end request` | Close their corresponding blocks |

### Value types

| Type | Meaning |
|---|---|
| `text` | UTF-8 text |
| `number` | Signed integer |
| `decimal` | Floating-point number |
| `flag` | Boolean value |
| `letter` | One Unicode scalar value |
| `list` | Ordered collection |
| `object` | Instance of a declared class |
| `empty` | No returned value |

Boolean literals are `enabled` and `disabled`. Text literals use `##...##`. Comments begin with `!!` and continue to the end of the line.

### Mathematical vocabulary

The current specification defines arithmetic and comparison operations using these spellings:

- Arithmetic: `+`, `-`, `*`, `/`, `%`, `^`
- Comparisons: `==`, `!=`, `<`, `>`, `<=`, `>=`
- Boolean logic: `and`, `or`, `not`
- Descriptive comparison phrases: `equal to`, `not equal to`, `less than`, `greater than`, `less than or equal to`, `greater than or equal to`

The expanded vocabulary proposal also reserves word-based names for mathematical concepts, including `inequivalence_operator`, `upperinclusive_operator`, `lowerinclusive_operator`, `conjunctive_operator`, `disjunctive_operator`, `negation_operator`, `exclusive_disjunction_operator`, `cumulative_aggregation_operator`, `multiplicative_aggregation_operator`, `infinite_quantity_operator`, `partial_rate_operator`, `gradient_operator`, and `integral_operator`. These are proposed vocabulary, not currently implemented operators.

### Expanded vocabulary domains

The larger NexLang vocabulary project is intended to define dedicated words and operations across all of these areas:

1. Fundamental instructions
2. Numerical identifiers
3. Mathematical operations and operators
4. Types and representations
5. Data manipulation
6. Logic and predicates
7. Memory and ownership
8. Files and operating systems
9. Networking
10. Concurrency and execution
11. Error and transaction management
12. Compiler and metaprogramming
13. Cryptographic operations
14. Quantum-computing concepts
15. Physics operations and quantities
16. Signal and audio processing
17. Graphics and rendering
18. Database operations
19. Distributed systems
20. Artificial intelligence operations
21. Structural vocabulary and block tokens

The intended complexity should come from explicit grammar, meaningful operations, strict type and state rules, and precise semantics—not random filler words. The language is intended to remain capable of producing efficient native executables even if its source syntax is elaborate.

## Example program

```nexl
when local entity create storage "score" kind number value (100)

when local entity start action "calculate" active math result stores ( "score" + 25 ) into "updated_score"

when local entity check value "updated_score" greater than 100 then
    when local entity start action "print" active text result prints (##"Score increased"##)
otherwise
    when local entity start action "print" active text result prints (##"Score unchanged"##)
end condition
```

## Try the compiler

### Requirements

- CMake 3.16 or newer
- A C++17 compiler
- An installed C compiler such as GCC or Clang

### Build

```sh
cmake -S compiler/nexlang_frontend -B build/nexlang
cmake --build build/nexlang --parallel
ctest --test-dir build/nexlang --output-on-failure
```

### Create and run a program

Create a file named `hello.nexl`:

```nexl
when local entity start action "print" active text result prints (##"hello sunshine"##)
```

Compile and run it:

```sh
./build/nexlang/nexlangc hello.nexl -o hello
./hello
```

Useful compiler options:

- `--help` — display command help
- `--version` — display compiler version
- `--check` — validate a source file
- `--emit-c` — emit the generated C backend source
- `-o` — choose the output executable
- `--cc clang` — select Clang instead of the default `cc`
- `CC` — select the C compiler through the environment

Example programs are available in [examples/](examples/).

## Current implementation

The standalone compiler prototype currently supports:

- Lexing and parsing its NexLang-specific syntax
- Basic type checking and typed internal representation
- `text`, `number`, `decimal`, `flag`, and `empty` values
- Printing and storage creation, modification, reading, and deletion
- Arithmetic, boolean expressions, and numeric comparisons
- Conditions and `otherwise` branches
- Counted and condition-based repetitions
- Typed functions and function calls
- Basic compile-time checks for unknown names, duplicate storage, incompatible types, invalid operators, incorrect function arguments, and missing return paths

The prototype emits C11 as a backend intermediate and invokes a native C compiler to create the executable. This is a native compilation path, but it is not yet a direct machine-code or LLVM backend.

### Planned or incomplete features

Arrays and collections, file I/O, networking, tasks and concurrency, classes and objects, native system access, explicit memory management, full module loading, cryptographic operations, quantum-computing concepts, physics operations, signal/audio processing, graphics, databases, distributed systems, and AI-specific operations are design targets. They must not be treated as working compiler features until implemented and tested.

## Project structure

- [Language specification](NEXLANG_LANGUAGE_SPEC.md)
- [Formal grammar](NEXLANG_GRAMMAR.ebnf)
- [Compiler implementation and build guide](compiler/nexlang_frontend/README.md)
- [Compiler source](compiler/nexlang_frontend/src/main.cpp)
- [Example programs](examples/)
- [VS Code editor support](editors/vscode-nexlang/)
- [Compiler CI workflow](.github/workflows/nexlang-frontend.yml)

## Compiler architecture

The current prototype follows this path:

1. NexLang source reader and lexer
2. NexLang parser and syntax tree
3. Name resolution and type checking
4. Typed NexLang intermediate representation
5. C11 backend emission
6. Native compilation and linking through GCC, Clang, or another compatible C compiler

The C backend is an implementation detail. Users write NexLang in `.nexl` files, not C or Rust.

## Project direction

NexLang is being developed as its own language and toolchain. Its syntax, grammar, vocabulary, type system, and semantics should be owned by the NexLang project. The inherited Rust compiler/toolchain tree still present in this repository is separate from the standalone NexLang frontend; it is not the implementation of NexLang source parsing.

Retained third-party source code remains subject to its applicable license terms.
