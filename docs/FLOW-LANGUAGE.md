# flow language reference (initial subset)

flow is an experimental, statically typed programming language. This document
describes the source-language rules of the initial compiler subset. It does not
define MY64 instructions, registers, or code-generation strategy.

This is an evolving draft, not a stable language specification. Sections marked
**Provisional** describe current behavior that still needs an explicit design
decision before the language semantics are frozen.

## Source files and lexical structure

A source file contains exactly one function definition:

```flow
fn main() -> u64 {
    return 0;
}
```

Whitespace separates tokens and is otherwise insignificant. Both line comments
(`//`) and block comments (`/* ... */`) are supported. Block comments do not
nest. An unterminated block comment is a compile-time error.

Identifiers begin with an ASCII letter or underscore and continue with ASCII
letters, digits, or underscores. The words `fn`, `let`, `if`, `else`,
`while`, `return`, `true`, and `false` are reserved.

Integer literals use decimal, hexadecimal (`0x`), or binary (`0b`)
notation. Underscores may separate digits, but may not lead, trail, or repeat.

## Types and declarations

The supported types are:

- `u64`: 64-bit unsigned integer.
- `i64`: 64-bit signed integer.
- `bool`: boolean value.

A local variable declaration has an explicit type and initializer:

```flow
let count: u64 = 0;
let ready: bool = false;
```

Assignment updates an existing variable:

```flow
count = count + 1;
```

A variable must be declared before it is used. A declaration is visible only
after its initializer has been checked. A nested block introduces a scope.
An inner declaration may shadow an outer variable; duplicate declarations in
the same scope are errors.

Implicit type conversions are not supported. An initializer, assignment,
return expression, or operator operand must have the required type.

## Expressions

The initial subset supports:

- Integer and boolean literals.
- Variable references and parenthesized expressions.
- Unary `-` for integers and `!` for booleans.
- Arithmetic `+`, `-`, `*`, `/`.
- Comparisons `==`, `!=`, `<`, `<=`, `>`, `>=`.

Binary operators are left-associative. From lowest to highest precedence:

1. Comparisons.
2. Addition and subtraction.
3. Multiplication and division.

Comparisons return `bool`. Equality supports values of the same type.
Ordering comparisons and arithmetic require integer operands. The two operands
of a binary operation must have the same type.

Integer literals are interpreted using the expected type supplied by their
context; where no integer type is available, the initial compiler defaults
them to `u64`. A literal outside the range of its selected type is a
compile-time error. There are no literal suffixes.

**Provisional:** The exact rules for literal inference in more complex
expressions, signed overflow, division edge cases, and evaluation order remain
subject to a dedicated semantics decision. The current implementation's
behavior is documented separately in [FLOW-COMPILER.md](FLOW-COMPILER.md)
where it is relevant to implementation and testing.

## Statements and control flow

The supported statements are local declarations, assignments, `if`/`else`,
`while`, and `return`.

An `if` condition must be `bool`:

```flow
if ready {
    return 1;
} else {
    return 0;
}
```

A `while` condition must be `bool`. The loop body is a block:

```flow
while count < 10 {
    count = count + 1;
}
```

The function must explicitly return a value of its declared result type on
every reachable path. Reaching the closing brace is a compile-time error;
the compiler does not synthesize an implicit return.

Statements that are structurally unreachable are compile-time errors. In the
initial conservative analysis, `return` makes following statements in the
same block unreachable. An `if` is considered non-fallthrough only when both
branches are non-fallthrough. A `while` is always considered capable of
terminating, including when its condition is the literal `true`.

## Function form and current limits

The only supported function form is a parameterless `main` with an explicit
result type:

```flow
fn main() -> u64 {
    return 0;
}
```

Additional functions, parameters, calls, arrays, pointers, explicit memory
operations, and other types are not part of the initial subset.

## Compile-time errors

The compiler rejects malformed syntax, unknown names or types, duplicate
same-scope declarations, invalid operands, type mismatches, out-of-range
integer literals, unsupported function forms, missing returns, and
structurally unreachable statements.

Runtime traps are not compile-time errors. Their reporting belongs to the
execution environment, not to the source-language compiler.
