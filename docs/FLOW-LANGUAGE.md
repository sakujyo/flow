# flow language reference (initial subset)

flow is an experimental, statically typed programming language. This document
describes the source-language rules of the initial compiler subset. It does not
define MY64 instructions, registers, or code-generation strategy.

This is an evolving draft, not a stable language specification.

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

A variable must be declared before it is used. Its initializer is evaluated
before the new binding becomes visible. A nested block introduces a scope.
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
context; where no integer type is available, they default to `u64`. A literal
outside the range of its selected type is a compile-time error. There are no
literal suffixes. The special literal magnitude (2^{63}) is accepted as the
operand of unary minus when an `i64` value is expected, allowing the minimum
`i64` value to be written directly as `-9223372036854775808`.

A comparison produces `bool`, so its result type does not determine the
integer type of its operands. If either operand provides an integer type
context (for example, a typed variable), that type is used for the other
operand. If neither operand provides one, integer literals default to `u64`.
Thus, `-1 < 0` is an unsigned comparison and evaluates to `false`; with an
`i64` variable as the other operand, the literal `-1` is interpreted as `i64`.

### Integer arithmetic

Both `u64` and `i64` use 64-bit modular arithmetic for addition,
subtraction, multiplication, and unary negation. Results wrap modulo
\(2^{64}\); these operations do not raise overflow errors.

For example, in `i64`, adding one to the maximum value produces the minimum
value, and negating the minimum value produces the minimum value again.
The underlying 64-bit result is the same for both integer types; the type
determines how that bit pattern is interpreted.

Comparisons and division do depend on signedness. `i64` comparisons use
signed ordering and `i64` division is signed; `u64` comparisons and division
are unsigned. Signed integer division truncates the quotient toward zero
rather than toward negative infinity. For example, `-21 / 4` evaluates to
`-5`. Division by zero is a runtime error. Signed division of the minimum
`i64` value by `-1` is also a runtime error.

### Evaluation order

Expressions are evaluated from left to right. For a binary expression, the
left operand is evaluated before the right operand. A unary operand is
evaluated before its operator is applied.

A declaration's initializer is evaluated before the new variable becomes
visible. An assignment's right-hand side is evaluated before the destination
variable is updated. An `if` condition is evaluated once before selecting a
branch; a `while` condition is evaluated before each iteration.

The current subset has no function calls or other general side-effecting
expressions, but this order is part of the language semantics and will also
govern future constructs such as function arguments.

## Statements and control flow

The supported statements are local declarations, assignments, `if`/`else`,
`while`, and `return`.

Local declarations, assignments, and `return` statements must end with a
semicolon. `if` and `while` statements end with their block and do not take a
trailing semicolon.

An `if` condition must be `bool`. The `else` block is optional:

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
