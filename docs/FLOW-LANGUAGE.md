# flow language (initial subset)

flow is a small, single-source high-level language compiled to MY64 assembly.
The initial implementation is deliberately narrow: it is a compiler experiment,
not a C implementation or a stable language specification.

## Pipeline

flow source -> lexer -> recursive-descent statement parser with a Pratt
expression parser -> type checking and register-based code generation ->
MY64 assembly -> the existing JavaScript assembler.

The parser uses no parser generator or runtime dependency. Recursive descent
keeps statement grammar explicit; Pratt parsing keeps expression precedence
in one small table and makes new operators straightforward to add.

## Initial syntax

    fn main() -> u64 {
      let i: u64 = 0;
      let sum: u64 = 0;
      while i < 11 {
        sum = sum + i;
        i = i + 1;
      }
      return sum;
    }

Supported types: u64, i64, bool.

Supported statements: typed local declaration, assignment, if/else,
while, and return.

Every function must explicitly return a value on every reachable path.
A path that reaches the closing brace without returning is a compile-time
error. Statements that are structurally unreachable are also compile-time
errors. An if/else statement is considered non-fallthrough only when both
branches are non-fallthrough. A while statement is conservatively considered
capable of terminating, even when its condition is a literal true.

Supported expressions: integer and boolean literals, variable references,
unary - and !, arithmetic + - * /, and comparisons
== != < <= > >=.

The initial compiler accepts one parameterless main function. It assigns
locals to registers r1-r15 and expression temporaries to r16-r31. Programs
must fit this register-only subset; spilling, function calls, arrays, pointers,
memory access, and multiple functions are not implemented yet.

Integer literals are checked against their contextual u64 or i64 type.
Arithmetic follows MY64's 64-bit behavior. Signed comparisons and division
use the signed MY64 instructions; unsigned comparisons and division use the
unsigned forms.

## ABI status

There is no function-call ABI yet because this subset has only main.
The ABI will be specified before adding function calls. It must define argument
and return-value registers, caller/callee-saved registers, stack discipline,
and alignment. MY64's current ISA exposes PUSH/POP/ADJSP but does not provide
a general instruction to read SP into a GPR, so the initial convention should
not assume ordinary SP-relative local-variable addressing.

## Build and test

    node test-flow-compiler.js
    node test-flow-wasm.js my64.wasm
