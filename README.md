# Infix to Postfix and Prefix Converter

A C program and a step-by-step web simulation that validate an infix expression and convert it.

## Files
- `infix.c`: the C program
- `index.html`: the simulation (open it in any browser)

## Run the C program
    gcc -std=c99 -Wall -Wextra -o infix infix.c
    ./infix

## Example
    Enter infix expression: {a+b}*[c-d]
    Valid expression
    Postfix: a b + c d - *
    Prefix : * + a b - c d

## Rules
- Operands are alphanumeric, such as `a`, `x1`, `42`.
- Operators: `+ - * / % ^`. `^` is right associative; the others are left associative.
- Brackets `() {} []` must match by type and order. Any type may nest inside any other.
- Every operator needs an operand on both sides, so unary minus (`-a`) is rejected.
- Implicit multiplication (`2a`, `a(b)`) is not supported. `2a` is read as one operand.

## Method
Postfix uses the shunting-yard algorithm. Prefix scans right to left, swaps the roles of
the brackets, flips the associativity rule, and reverses the output.
Both take O(n) time and O(n) space.

## Publish with GitHub Pages
Settings > Pages > Deploy from a branch > `main` / `(root)`.
