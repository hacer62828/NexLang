# NexLang

NexLang is a command-oriented programming language with its own source syntax, vocabulary, grammar, and compiler frontend. NexLang source files use the `.nexl` extension.

This README documents the vocabulary the current compiler actually recognizes. It does not list proposed future words as if they were already supported.

## Current compiler vocabulary

The following words and phrases are recognized by the current NexLang compiler. They are grouped by their role in the language.

### Required command prefix

| Word | Purpose |
|---|---|
| `when` | Begins a NexLang statement |
| `local` | Part of the required command prefix |
| `entity` | Completes the required command prefix |

Every executable statement currently begins with:

```nexl
when local entity
```

### General command words

| Word or phrase | Purpose |
|---|---|
| `start action` | Begins a named built-in action |
| `active` | Introduces the action's operation category |
| `result` | Introduces a result operation or destination |
| `prints` | Outputs a value |
| `calculate` | Selects the calculation action |
| `math` | Selects mathematical evaluation |
| `stores` | Indicates that a result is stored |
| `into` | Identifies the destination storage name |
| `create storage` | Declares storage |
| `change storage` | Changes an existing stored value |
| `read storage` | Reads a stored value |
| `delete storage` | Deletes a stored value |
| `kind` | Declares the type of storage |
| `value` | Introduces a value expression |

### Conditions

| Word or phrase | Purpose |
|---|---|
| `check value` | Begins a condition |
| `then` | Ends the condition expression and begins its block |
| `otherwise` | Begins the alternative branch |
| `end condition` | Ends a condition block |
| `equal to` | Equality comparison |
| `equals` | Equality comparison |
| `not equal to` | Inequality comparison |
| `less than` | Less-than comparison |
| `greater than` | Greater-than comparison |
| `less than or equal to` | Less-than-or-equal comparison |
| `greater than or equal to` | Greater-than-or-equal comparison |

### Repetitions

| Word or phrase | Purpose |
|---|---|
| `repeat action` | Begins a repetition block |
| `count` | Selects counted repetition |
| `times` | Ends a repetition count declaration |
| `during` | Selects condition-based repetition |
| `end repetition` | Ends a repetition block |

### Functions

| Word or phrase | Purpose |
|---|---|
| `create function` | Declares a function |
| `inputs` | Introduces function parameters |
| `returns` | Declares the function return type |
| `result returns` | Returns a value from a function |
| `start function` | Calls a function |
| `with values` | Supplies function arguments |
| `end function` | Ends a function block |

### Modules

| Word or phrase | Purpose |
|---|---|
| `import module` | Declares a module import |

The current prototype recognizes the import statement, but module loading and imported module functionality are not implemented yet.

### Built-in value types

| Word | Meaning |
|---|---|
| `text` | Text value |
| `number` | Signed whole-number value |
| `decimal` | Floating-point value |
| `flag` | Boolean value |
| `empty` | No value |

### Built-in values

| Word | Meaning |
|---|---|
| `enabled` | Boolean true |
| `disabled` | Boolean false |
| `empty` | Empty value |

### Expression words

| Word | Meaning |
|---|---|
| `and` | Boolean conjunction |
| `or` | Boolean disjunction |
| `not` | Boolean negation |

### Operators and symbols

| Symbol | Meaning |
|---|---|
| `+` | Addition; also joins two text values |
| `-` | Subtraction or numeric negation |
| `*` | Multiplication |
| `/` | Division |
| `%` | Remainder |
| `^` | Exponentiation |
| `==` | Equal |
| `!=` | Not equal |
| `<` | Less than |
| `>` | Greater than |
| `<=` | Less than or equal |
| `>=` | Greater than or equal |
| `(` `)` | Expression grouping, function inputs, and argument lists |
| `:` | Separates a function parameter name from its type |
| `,` | Separates function parameters or arguments |

### Literal and naming syntax

| Syntax | Purpose |
|---|---|
| `##text##` | Text literal delimiters |
| `"name"` | Quoted storage, function, module, or parameter name |
| `!! comment` | Starts a line comment |
| Integer digits | Whole-number literal |
| Digits with a decimal point | Decimal literal |
| Newline | Ends a simple statement |

Words used as variable values are interpreted as storage references unless they are one of the built-in values `enabled`, `disabled`, or `empty`.

## Example programs

### Print text

```nexl
when local entity start action "print" active text result prints (##"hello sunshine"##)
```

### Create, calculate, and read storage

```nexl
when local entity create storage "score" kind number value (100)
when local entity start action "calculate" active math result stores ("score" + 25) into "updated_score"
when local entity read storage "updated_score" result stores into "final_score"
when local entity start action "print" active text result prints ("final_score")
```

### Condition

```nexl
when local entity check value "score" greater than 100 then
    when local entity start action "print" active text result prints (##"High score"##)
otherwise
    when local entity start action "print" active text result prints (##"Keep going"##)
end condition
```

### Repetition

```nexl
when local entity repeat action "message" count 3 times
    when local entity start action "print" active text result prints (##"NexLang"##)
end repetition
```

### Function

```nexl
when local entity create function "add_values" inputs ("first": number, "second": number) returns number
    when local entity result returns (first + second)
end function

when local entity start function "add_values" with values (12, 30) result stores into "sum"
when local entity start action "print" active text result prints ("sum")
```

## Current implementation

The current standalone compiler prototype supports:

- NexLang-specific tokenization and parsing
- The command vocabulary documented above
- The five built-in types: `text`, `number`, `decimal`, `flag`, and `empty`
- Printing values
- Creating, changing, reading, and deleting storage
- Arithmetic, comparisons, and boolean expressions
- Conditions with an `otherwise` branch
- Counted and condition-based repetition
- Typed function declarations, function calls, and return values
- Basic name and type checking

The compiler emits C11 as an intermediate backend representation and invokes an installed C compiler to produce a native executable. This is a native compilation path, but it is not yet direct machine-code generation.

### Recognized but not fully implemented

The `import module` statement is parsed, but actual module loading is not implemented. The compiler also does not yet implement arrays, file operations, networking, concurrency, classes, native system access, or explicit memory-management statements.

## Build the compiler

### Requirements

- CMake 3.16 or newer
- A C++17 compiler
- An installed C compiler such as GCC or Clang

### Build and test

```sh
cmake -S compiler/nexlang_frontend -B build/nexlang
cmake --build build/nexlang --parallel
ctest --test-dir build/nexlang --output-on-failure
```

### Compile a NexLang file

```sh
./build/nexlang/nexlangc hello.nexl -o hello
./hello
```

Compiler options:

- `--help` — show usage information
- `--version` — show compiler version
- `--check` — parse and type-check without producing an executable
- `--emit-c` — write the generated C backend source
- `-o PATH` — select the output path
- `--cc PATH` — select the C compiler

The C compiler defaults to `cc`. It can also be selected with the `CC` environment variable.

## Project files

- [Language specification](NEXLANG_LANGUAGE_SPEC.md)
- [Formal grammar](NEXLANG_GRAMMAR.ebnf)
- [Compiler build guide](compiler/nexlang_frontend/README.md)
- [Compiler source](compiler/nexlang_frontend/src/main.cpp)
- [Example programs](examples/)
- [VS Code language support](editors/vscode-nexlang/)
- [Compiler CI workflow](.github/workflows/nexlang-frontend.yml)

## Development direction

NexLang's vocabulary and grammar will continue to expand as features are implemented. New words should only be added to the supported vocabulary after the lexer, parser, semantic checks, and compiler behavior have been updated and tested.
