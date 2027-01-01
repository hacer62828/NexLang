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

The NexLang frontend now includes:

- Primitive numeric, text and flag kinds, lists, records and explicit memory blocks.
- Bounded borrowed bufferval spans for native interop.
- Typed buffer access: readf32, readf64, readu32, readi64, plus matching write commands.
- Typed functions and C-callable export function declarations.
- File, directory, process, network, task and error-handling commands.
- Type checking, executable native compilation and shared-library output.

The compiler lowers typed NexLang into a C11 intermediate representation and invokes GCC/Clang or another compatible C compiler for final host-native linking. The simulation logic remains .nexl; generated C is an implementation detail.

### Native ABI example

    when local entity export function "buffer_size" inputs ("buffer": bufferval) returns number
        when local entity countbuf "buffer" result stores into "size"
        when local entity result returns (size)
    end function

    ./build/nexlang/nexlangc --shared module.nexl -o libmodule.so

The public header is compiler/nexlang_frontend/include/nexlang_native_abi.h. Exported arguments currently support number, decimal, flag and bufferval; return kinds support these plus empty. Unsupported native signatures fail validation instead of receiving an unstable layout.

A bufferval is a borrowed span containing a data pointer and its byte length. The host owns the memory and must keep it alive for the call. Typed access checks each byte range before reading or writing.

### Verification

The CI suite builds the compiler, runs positive and negative syntax tests, builds a shared library from a .nexl test program, and calls the exported functions through Python ctypes. It also verifies that a too-small span is rejected safely.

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
