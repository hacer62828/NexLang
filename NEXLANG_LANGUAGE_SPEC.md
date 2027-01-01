# NexLang Language Specification
Version: 0.3-draft
Status: NexLang language design with a compiler prototype for a documented subset.

## 1. Design goals

NexLang uses descriptive, command-oriented syntax. Programs are written in `.nexl` files. Statements use explicit operations, targets, types, and result destinations. The language is designed to compile to native machine code, with performance measured by benchmarks rather than assumed.

This document defines the intended language. It does not claim that the current Rust-derived repository already implements it.

## 2. Formal grammar

The formal EBNF grammar is maintained in [`NEXLANG_GRAMMAR.ebnf`](NEXLANG_GRAMMAR.ebnf). That file defines the syntax contract; this document explains the language design and semantics. When they disagree, the grammar must be revised explicitly rather than silently changing parser behavior.

## 3. Lexical conventions

- Keywords are lowercase and case-sensitive.
- Identifiers use letters, digits, and underscores; they cannot begin with a digit.
- Text literals use `##...##`.
- Number literals are decimal integers or floating-point values.
- Boolean literals are `enabled` and `disabled`.
- Parentheses group expressions; square brackets delimit collection values.
- A newline ends a simple statement. Block statements end with their matching `end ...` phrase.
- Comments begin with `!!` and continue to the end of the line.
- Names in quotation marks identify storage, functions, modules, tasks, files, classes, and objects. Bare identifiers are used for local parameter names in expressions.

## 3. Program and statement structure

Every executable statement begins with the NexLang-specific command context:

```nexl
when local entity ...
```

A program is a sequence of statements. A block contains statements and ends with a matching terminator.

Examples:

```nexl
when local entity start action "print" active text result prints (##"hello sunshine"##)

when local entity create storage "score" kind number value (100)
```



## 3.1 Strict NexLang source boundary

A `.nexl` file is parsed only as NexLang. The frontend does not fall back to Rust parsing, translate Rust source automatically, or accept Rust-style declarations.

The command prefix is `when local entity`, not a Rust-style conditional. The previous draft's overlapping words have been replaced:

| Earlier draft spelling | NexLang spelling |
|---|---|
| `if` | `when` |
| `type` | `kind` |
| `while` | `during` |
| `true` | `enabled` |
| `false` | `disabled` |
| `else` | `otherwise` |

Rust keyword spellings are rejected as source-language words, including strict, reserved, and weak keyword spellings documented by the Rust Reference. This includes `fn`, `let`, `mut`, `pub`, `struct`, `enum`, `impl`, `trait`, `use`, `mod`, `crate`, `match`, `loop`, `return`, `unsafe`, and the overlapping words listed above. NexLang commands and values use their own spellings instead.

A matching spelling inside a quoted name or a `##...##` text literal is data, not a command or keyword. For example, a text literal may contain the characters `fn` without becoming a function declaration.

The standalone frontend introduced for v0.1 enforces this boundary while parsing its implemented subset. Unsupported NexLang features are reported as unsupported; they are not delegated to another language parser.

## 4. Types and values

Built-in types:

| Type | Meaning |
|---|---|
| `text` | UTF-8 text |
| `number` | Signed integer |
| `decimal` | Floating-point number |
| `flag` | `true` or `false` |
| `letter` | One Unicode scalar value |
| `list` | Ordered collection |
| `object` | Instance of a declared class |
| `empty` | No returned value |

Examples:

```nexl
when local entity create storage "username" kind text value (##"hacer62828"##)
when local entity create storage "count" kind number value (12)
when local entity create storage "ratio" kind decimal value (2.5)
when local entity create storage "enabled" kind flag value (enabled)
```

## 5. Variables and storage

```nexl
when local entity create storage "score" kind number value (100)
when local entity change storage "score" value (250)
when local entity read storage "score" result stores into "current_score"
when local entity delete storage "score"
```

Storage names are unique within their scope. Reading an unknown name, assigning an incompatible type, or using a deleted value is a compile-time error where statically detectable.

## 6. Text and output

```nexl
when local entity start action "print" active text result prints (##"hello sunshine"##)
when local entity start action "print" active text result prints ("username")
```

The first example prints a text literal. The second prints the value stored under the name `username`. Implementations must distinguish literals from storage references unambiguously; the compiler specification will reserve quoted names for storage references in expression positions.

## 7. Expressions and mathematics

Supported operators:

| Operator | Meaning |
|---|---|
| `+` | Addition; text concatenation when both operands are text |
| `-` | Subtraction |
| `*` | Multiplication |
| `/` | Division |
| `%` | Remainder |
| `^` | Exponentiation |
| `==` | Equality |
| `!=` | Inequality |
| `<`, `>` | Less than, greater than |
| `<=`, `>=` | Less/greater than or equal |
| `and`, `or`, `not` | Boolean logic |

```nexl
when local entity start action "calculate" active math result stores (20 + 30) into "total"
when local entity start action "calculate" active math result stores (100 / 5) into "answer"
```

Expressions follow conventional precedence: parentheses, exponentiation, multiplication/division/remainder, addition/subtraction, comparisons, `not`, `and`, then `or`. Division by zero produces a runtime error.

## 8. Conditions and logic

```nexl
when local entity check value "score" greater than 100 then
    when local entity start action "print" active text result prints (##"High score!"##)
otherwise
    when local entity start action "print" active text result prints (##"Keep going!"##)
end condition
```

Comparison phrases include `equal to`, `not equal to`, `less than`, `greater than`, `less than or equal to`, and `greater than or equal to`. Conditions must evaluate to `flag`.

## 9. Loops

Counted loop:

```nexl
when local entity repeat action "print" count 5 times
    when local entity start action "print" active text result prints (##"NexLang!"##)
end repetition
```

Conditional loop:

```nexl
when local entity repeat action "monitor" during value "running" equals enabled
    when local entity start action "print" active text result prints (##"Running"##)
end repetition
```

Loop control:

```nexl
when local entity stop repetition
when local entity skip repetition
```

## 10. Functions

```nexl
when local entity create function "calculate" inputs ("a": number, "b": number) returns number
    when local entity result returns (a + b)
end function

when local entity start function "calculate" with values (20, 30) result stores into "total"
```

Functions have typed parameters and a declared return type. A function declared as returning `empty` does not return a value. Every reachable path in a non-empty function must return a compatible value.

## 11. Arrays and collections

```nexl
when local entity create collection "players" kind text values [
    ##"Alex"##,
    ##"Sam"##,
    ##"Jordan"##
]

when local entity add value (##"Taylor"##) into collection "players"
when local entity read collection "players" index (0) result stores into "player"
when local entity remove collection "players" index (1)
```

Collections are ordered and zero-indexed. Indexing outside the collection bounds produces a runtime error. Collection element types are consistent unless an explicitly declared variant type is added in a future version.

## 12. File operations

```nexl
when local entity start action "file" active create path (##"notes.txt"##)
when local entity start action "file" active write content (##"Hello!"##) into path (##"notes.txt"##)
when local entity start action "file" active read path (##"notes.txt"##) result stores into "file_content"
when local entity start action "file" active delete path (##"notes.txt"##)
```

File operations can fail due to permissions, missing paths, or I/O errors and therefore participate in error handling. File access is restricted to the permissions granted to the program.

## 13. Error handling

```nexl
when local entity attempt operation
    when local entity start action "file" active read path (##"notes.txt"##) result stores into "contents"
when local entity detect error then
    when local entity start action "print" active text result prints (##"File could not be read"##)
end attempt
```

Errors carry a category and message. A future revision will define typed error values, propagation, and cleanup guarantees. An unhandled error terminates the current task safely with a diagnostic.

## 14. Modules and imports

```nexl
when local entity import module "math"
when local entity import module "network"
```

Qualified module actions:

```nexl
when local entity start module action "math.calculate" with values (10, 20) result stores into "answer"
```

Modules expose explicitly declared public functions, types, and constants. Import cycles and missing modules are diagnosed by the compiler.

## 15. Native system access

```nexl
when local entity request system access "process" permission "execute"
when local entity start system action "process" active launch program (##"example"##) result stores into "process"
```

System access is capability-based: a program must request a specific permission, and the runtime or operating system may deny it. Native calls with memory-unsafe behavior require an explicitly marked unsafe block in a future grammar revision. Programs must not gain unrestricted system access by default.

## 16. Concurrency

```nexl
when local entity create task "background_work" active concurrent
    when local entity start action "calculate" active math result stores (100 * 200) into "answer"
end task

when local entity wait for task "background_work" result stores into "completed"
```

Tasks execute independently. Shared mutable data requires synchronization. The language will define task cancellation, failure propagation, and memory visibility before concurrency is considered stable.

## 17. Networking

```nexl
when local entity start action "network" active request
    method "GET"
    address (##"https://example.com"##)
    result stores into "response"
end request
```

Planned network operations include opening and closing connections, sending and receiving data, setting headers, and request timeouts. Network access requires explicit permission and must validate errors and remote data.

## 18. Memory management

```nexl
when local entity allocate memory "buffer" kind number size (1024)
when local entity access memory "buffer" index (0) result stores into "value"
when local entity release memory "buffer"
```

The intended default is memory-safe automatic management. Explicit allocation and release are advanced operations with ownership and lifetime checks. Raw pointer access, if supported, will require an explicit unsafe region and documented invariants.

## 19. Classes and objects

```nexl
when local entity create class "Player"
    when local entity create property "name" kind text
    when local entity create property "score" kind number

    when local entity create function "show_score" inputs () returns empty
        when local entity start action "print" active text result prints (##"Player score"##)
        when local entity result returns empty
    end function
end class

when local entity create object "player_one" from class "Player"
when local entity change object "player_one" property "score" value (500)
```

Classes define properties and functions. Objects are instances of classes. Visibility, inheritance, interfaces, constructors, and method dispatch require further specification before implementation.

## 20. Block terminators

| Block opener | Required terminator |
|---|---|
| `check ... then` | `end condition` |
| `repeat ...` | `end repetition` |
| `create function ...` | `end function` |
| `create class ...` | `end class` |
| `create task ...` | `end task` |
| `attempt operation` | `end attempt` |
| `network ... request` | `end request` |

## 21. Compiler architecture

The intended NexLang compiler pipeline is:

1. Source reader and lexer for NexLang tokens.
2. NexLang parser producing a NexLang-specific syntax tree.
3. Name resolution and type checking.
4. Lowering into a NexLang-owned intermediate representation.
5. Optimization passes over that representation.
6. Native code generation through a documented backend interface.
7. Linking and executable production.

The parser must not accept Rust source grammar as NexLang syntax. The NexLang frontend owns its lexer and parser; it does not call the Rust lexer or parser. The compiler implementation language is separate from the language users write. Any retained third-party implementation code remains subject to its applicable license terms.

## 22. Compiler prototype architecture

The current prototype is a separate C++17 compiler under `compiler/nexlang_frontend/`. It does not call the Rust lexer or parser.

The compilation pipeline is:

1. **Lexing:** source text becomes NexLang-specific tokens. Rust keyword spellings are rejected as source words.
2. **Parsing:** the recursive-descent parser builds a NexLang syntax tree with typed expression forms and nested statement blocks.
3. **Semantic analysis:** names and functions are resolved; storage operations, function arguments, return values, arithmetic, comparisons, and conditions receive basic type checks.
4. **Typed IR lowering:** the checked syntax tree is lowered into NexLang-owned IR expressions, statements, and function nodes. IR expressions carry their inferred NexLang kind.
5. **Native backend:** the backend consumes typed NexLang IR and emits a small C11 tagged-value runtime plus program code. An installed C compiler such as GCC or Clang then optimizes, links, and produces the host-native executable.

The C source is an implementation intermediate only. It is not accepted as NexLang source and does not change the syntax of `.nexl` files.

## 23. Implemented compiler subset and native ABI

The standalone compiler implements the following in its current tested frontend/runtime subset:

- Primitive text, letter, number, byte, decimal, flag and empty values.
- Lists and records, including field updates and indexed list operations.
- Managed byte memory with allocation, bounds-checked reads/writes and release.
- Borrowed native byte spans (bufferval) with an explicit data pointer and byte length.
- File operations, directory listing, process/system inspection, network sockets, tasks and error-handling blocks.
- Arithmetic, boolean expressions, comparisons, conditions, counted/conditional repetitions, typed functions, module loading and semantic checks.
- Exported native functions with stable C-callable scalar and buffer argument types.
- Host-native shared-library output through the compiler's C11 backend.

### Native function export

An exported function is declared with the NexLang command syntax:

    when local entity export function "dme_buffer_check" inputs ("buffer": bufferval) returns number
        when local entity countbuf "buffer" result stores into "byte_count"
        when local entity result returns (byte_count)
    end function

The current C ABI mapping is fixed-width: number maps to int64_t, decimal to double, flag to int32_t, bufferval to a pointer to nexlang_buffer, and empty to void. Other exported parameter or return kinds are rejected by semantic analysis. The native header is in compiler/nexlang_frontend/include/nexlang_native_abi.h.

A nexlang_buffer is a borrowed byte span. The host owns the data and must keep it alive throughout each call. Every typed operation checks the requested byte range against the declared span length. Typed operations currently include readf32, readf64, readu32, readi64 and their write counterparts. These operations use the host machine's native byte order; applications exchanging serialized files must convert their data to the agreed format before calling the engine.

### Shared libraries

Build a library with:

    ./build/nexlang/nexlangc --shared module.nexl -o libmodule.so

The source remains NexLang. C11 is an internal compiler-generated representation, and an installed C compiler performs the final host link. This is not a direct LLVM or handwritten C++ physics implementation.

The native ABI tests compile a shared library, load it from Python ctypes, call exported symbols and test that undersized buffers are rejected before typed data is accessed. A C ABI test is not a substitute for testing the full simulation engine or its game integration.

Every feature is considered implemented only after positive examples, negative examples, semantic checks, and native compilation/runtime tests are added.

## 24. Build and use the prototype

With CMake 3.16+, a C++17 compiler, and an installed C compiler:

```sh
cmake -S compiler/nexlang_frontend -B build/nexlang
cmake --build build/nexlang --parallel
ctest --test-dir build/nexlang --output-on-failure
```

Check a source file:

```sh
./build/nexlang/nexlangc --check hello.nexl
```

Compile it into a native executable:

```sh
./build/nexlang/nexlangc hello.nexl -o hello
./hello
```

Emit the C backend intermediate for inspection:

```sh
./build/nexlang/nexlangc --emit-c hello.nexl -o hello.c
```

The C compiler defaults to `cc`; choose another compatible compiler with `--cc clang`.

## 25. Repository transition and implementation status

NexLang now has a separate compiler path for its implemented subset, but the repository root still contains the inherited Rust compiler/toolchain tree. That tree has not been rewritten or removed by these commits. The existence of the independent NexLang frontend does not erase the licensing obligations attached to any retained third-party code.

Every feature is considered implemented only after positive examples, negative examples, semantic checks, and native compilation/runtime tests are added.
