# NexLang Intermediate Representation (IR)

Status: prototype contract for compiler v0.2.

The NexLang IR is an internal representation owned by NexLang. It is not Rust syntax, Rust HIR/MIR, or C source. The compiler builds it only after NexLang parsing and semantic checks succeed.

## Pipeline

1. The lexer creates NexLang tokens.
2. The parser creates a source-level NexLang syntax tree.
3. The type checker resolves storage and function names and checks expression kinds.
4. The IR lowerer copies supported syntax into typed NexLang IR nodes.
5. The backend consumes IR and emits the selected target representation.

## Program shape

The current IR program contains:
- A set of global storage declarations.
- An ordered list of executable top-level statements.
- A list of function definitions.

A function IR node contains its name, return kind, typed parameters, local declaration set, and body.

## Expression nodes

An IR expression carries its operation, value or referenced name, inferred NexLang kind, and optional child expressions.

Implemented expression forms:
- Integer and decimal literals.
- Text, enabled/disabled, and empty values.
- Storage references.
- Unary numeric negation and boolean negation.
- Addition, subtraction, multiplication, division, remainder, exponentiation.
- Equality and numeric ordering comparisons.
- Boolean and/or operations.

The current type checker enforces:
- Arithmetic is numeric, except text + text concatenation.
- and/or/not use flag values.
- Conditions evaluate to flag.
- Ordering comparisons use numeric values.
- Assignments and function arguments match declared kinds, with number-to-decimal widening.
- Every non-empty function returns a compatible value on every recognized path.

## Statement nodes

The current IR includes:
- Print.
- Storage create, set, read, and delete.
- Calculation into a named storage.
- Condition blocks with otherwise blocks.
- Counted and condition-based repetition blocks.
- Function calls and function return.
- A placeholder import node for the built-in math module.

## Backend contract

The first backend consumes typed NexLang IR and emits C11 source with a small tagged-value runtime. The host C compiler then produces the native executable. The C output is only a target implementation detail; user programs remain .nex source.

The current IR is deliberately small. It is not SSA, does not yet include a control-flow graph, explicit memory regions, exception edges, async tasks, module linkage, debug metadata, or optimization passes. Those require separate designs and tests before they are added.
