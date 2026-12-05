# Infix to Postfix and Prefix Converter

A C program and an animated rail-yard simulation that validate an infix expression, convert it
to postfix and prefix step by step, and evaluate it with your values.

## Files
- `infix.c`: the C program
- `index.html`: the website (shows the C code with the active line highlighted)

## Run the C program
    gcc -std=c99 -Wall -Wextra -o infix infix.c
    ./infix

## What it does
1. Validates the expression.
2. Prints every stack step for postfix and prefix.
3. Asks for a value for each variable and evaluates both forms step by step.

Evaluation uses 64-bit integers, so `7/2` is `3`. Division by zero, negative exponents
and overflow are reported as errors. The program needs GCC or Clang.

The website runs the same logic in JavaScript and highlights the matching C line.
It does not compile or run the C code in the browser.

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

