# NexLang Language Specification
Version: 0.1-draft
Status: Language design; not yet implemented by the compiler.

## 1. Design goals

NexLang uses descriptive, command-oriented syntax. Programs are written in `.nex` files. Statements use explicit operations, targets, types, and result destinations. The language is designed to compile to native machine code, with performance measured by benchmarks rather than assumed.

This document defines the intended language. It does not claim that the current Rust-derived repository already implements it.

## 2. Lexical conventions

- Keywords are lowercase and case-sensitive.
- Identifiers use letters, digits, and underscores; they cannot begin with a digit.
- Text literals use `##...##`.
- Number literals are decimal integers or floating-point values.
- Boolean literals are `true` and `false`.
- Parentheses group expressions; square brackets delimit collection values.
- A newline ends a simple statement. Block statements end with their matching `end ...` phrase.
- Comments begin with `//` and continue to the end of the line.
- Names in quotation marks identify storage, functions, modules, tasks, files, classes, and objects. Bare identifiers are used for local parameter names in expressions.

## 3. Program and statement structure

Every executable statement begins with the explicit program context:

```nex
if local entity ...
```

A program is a sequence of statements. A block contains statements and ends with a matching terminator.

Examples:

```nex
if local entity start action "print" active text result prints (##"hello sunshine"##)

if local entity create storage "score" type number value (100)
```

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

```nex
if local entity create storage "username" type text value (##"hacer62828"##)
if local entity create storage "count" type number value (12)
if local entity create storage "ratio" type decimal value (2.5)
if local entity create storage "enabled" type flag value (true)
```

## 5. Variables and storage

```nex
if local entity create storage "score" type number value (100)
if local entity change storage "score" value (250)
if local entity read storage "score" result stores into "current_score"
if local entity delete storage "score"
```

Storage names are unique within their scope. Reading an unknown name, assigning an incompatible type, or using a deleted value is a compile-time error where statically detectable.

## 6. Text and output

```nex
if local entity start action "print" active text result prints (##"hello sunshine"##)
if local entity start action "print" active text result prints ("username")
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

```nex
if local entity start action "calculate" active math result stores (20 + 30) into "total"
if local entity start action "calculate" active math result stores (100 / 5) into "answer"
```

Expressions follow conventional precedence: parentheses, exponentiation, multiplication/division/remainder, addition/subtraction, comparisons, `not`, `and`, then `or`. Division by zero produces a runtime error.

## 8. Conditions and logic

```nex
if local entity check value "score" greater than 100 then
    if local entity start action "print" active text result prints (##"High score!"##)
otherwise
    if local entity start action "print" active text result prints (##"Keep going!"##)
end condition
```

Comparison phrases include `equal to`, `not equal to`, `less than`, `greater than`, `less than or equal to`, and `greater than or equal to`. Conditions must evaluate to `flag`.

## 9. Loops

Counted loop:

```nex
if local entity repeat action "print" count 5 times
    if local entity start action "print" active text result prints (##"NexLang!"##)
end repetition
```

Conditional loop:

```nex
if local entity repeat action "monitor" while value "running" equals true
    if local entity start action "print" active text result prints (##"Running"##)
end repetition
```

Loop control:

```nex
if local entity stop repetition
if local entity skip repetition
```

## 10. Functions

```nex
if local entity create function "calculate" inputs ("a": number, "b": number) returns number
    if local entity result returns (a + b)
end function

if local entity start function "calculate" with values (20, 30) result stores into "total"
```

Functions have typed parameters and a declared return type. A function declared as returning `empty` does not return a value. Every reachable path in a non-empty function must return a compatible value.

## 11. Arrays and collections

```nex
if local entity create collection "players" type text values [
    ##"Alex"##,
    ##"Sam"##,
    ##"Jordan"##
]

if local entity add value (##"Taylor"##) into collection "players"
if local entity read collection "players" index (0) result stores into "player"
if local entity remove collection "players" index (1)
```

Collections are ordered and zero-indexed. Indexing outside the collection bounds produces a runtime error. Collection element types are consistent unless an explicitly declared variant type is added in a future version.

## 12. File operations

```nex
if local entity start action "file" active create path (##"notes.txt"##)
if local entity start action "file" active write content (##"Hello!"##) into path (##"notes.txt"##)
if local entity start action "file" active read path (##"notes.txt"##) result stores into "file_content"
if local entity start action "file" active delete path (##"notes.txt"##)
```

File operations can fail due to permissions, missing paths, or I/O errors and therefore participate in error handling. File access is restricted to the permissions granted to the program.

## 13. Error handling

```nex
if local entity attempt operation
    if local entity start action "file" active read path (##"notes.txt"##) result stores into "contents"
if local entity detect error then
    if local entity start action "print" active text result prints (##"File could not be read"##)
end attempt
```

Errors carry a category and message. A future revision will define typed error values, propagation, and cleanup guarantees. An unhandled error terminates the current task safely with a diagnostic.

## 14. Modules and imports

```nex
if local entity import module "math"
if local entity import module "network"
```

Qualified module actions:

```nex
if local entity start module action "math.calculate" with values (10, 20) result stores into "answer"
```

Modules expose explicitly declared public functions, types, and constants. Import cycles and missing modules are diagnosed by the compiler.

## 15. Native system access

```nex
if local entity request system access "process" permission "execute"
if local entity start system action "process" active launch program (##"example"##) result stores into "process"
```

System access is capability-based: a program must request a specific permission, and the runtime or operating system may deny it. Native calls with memory-unsafe behavior require an explicitly marked unsafe block in a future grammar revision. Programs must not gain unrestricted system access by default.

## 16. Concurrency

```nex
if local entity create task "background_work" active concurrent
    if local entity start action "calculate" active math result stores (100 * 200) into "answer"
end task

if local entity wait for task "background_work" result stores into "completed"
```

Tasks execute independently. Shared mutable data requires synchronization. The language will define task cancellation, failure propagation, and memory visibility before concurrency is considered stable.

## 17. Networking

```nex
if local entity start action "network" active request
    method "GET"
    address (##"https://example.com"##)
    result stores into "response"
end request
```

Planned network operations include opening and closing connections, sending and receiving data, setting headers, and request timeouts. Network access requires explicit permission and must validate errors and remote data.

## 18. Memory management

```nex
if local entity allocate memory "buffer" type number size (1024)
if local entity access memory "buffer" index (0) result stores into "value"
if local entity release memory "buffer"
```

The intended default is memory-safe automatic management. Explicit allocation and release are advanced operations with ownership and lifetime checks. Raw pointer access, if supported, will require an explicit unsafe region and documented invariants.

## 19. Classes and objects

```nex
if local entity create class "Player"
    if local entity create property "name" type text
    if local entity create property "score" type number

    if local entity create function "show_score" inputs () returns empty
        if local entity start action "print" active text result prints (##"Player score"##)
        if local entity result returns empty
    end function
end class

if local entity create object "player_one" from class "Player"
if local entity change object "player_one" property "score" value (500)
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

The parser must not accept Rust source grammar as NexLang syntax. The compiler implementation may temporarily use existing tools or components while being replaced, but any retained third-party code remains subject to its applicable license terms.

## 22. Implementation status

All syntax in this document is a design proposal. The existing repository is still largely the Rust compiler and Rust toolchain source tree. This specification does not itself replace those components or make the repository independent of Rust.

Implementation should proceed incrementally: lexer, parser, syntax tests, typed values, expressions, control flow, functions, intermediate representation, and native backend. Each feature must have positive and negative tests before being marked implemented.
