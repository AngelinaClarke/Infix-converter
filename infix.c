/*
 * Infix to Postfix and Prefix converter with validation.
 * Operands : alphanumeric (a, x1, 42)
 * Operators: + - * / % ^   (^ is right associative, the rest left)
 * Brackets : () {} []
 * Build    : gcc -std=c99 -Wall -Wextra -o infix infix.c
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MAX 1000

typedef struct {
    char text[MAX];   /* operand, operator or bracket */
    int  pos;         /* 1-based column in the input  */
} Token;

static Token tokens[MAX];

static int isOpen(char c)     { return c == '(' || c == '{' || c == '['; }
static int isClose(char c)    { return c == ')' || c == '}' || c == ']'; }
static int isOperator(char c) { return c != '\0' && strchr("+-*/%^", c) != NULL; }
static int isOperand(char c)  { return isalnum((unsigned char)c); }

static char matching(char close)
{
    return close == ')' ? '(' : close == '}' ? '{' : '[';
}

static int precedence(char op)
{
    if (op == '^') return 3;
    if (op == '*' || op == '/' || op == '%') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;                                   /* bracket */
}

/* Split the input into tokens. Returns the count, or -1 on a bad character. */
static int tokenize(const char *s)
{
    int n = 0, i = 0;
    while (s[i]) {
        if (isspace((unsigned char)s[i])) { i++; continue; }
        int len = 0;
        tokens[n].pos = i + 1;
        if (isOperand(s[i])) {
            while (isOperand(s[i])) tokens[n].text[len++] = s[i++];
        } else if (isOperator(s[i]) || isOpen(s[i]) || isClose(s[i])) {
            tokens[n].text[len++] = s[i++];
        } else {
            printf("Invalid: unknown character at column %d\n", i + 1);
            return -1;
        }
        tokens[n++].text[len] = '\0';
    }
    return n;
}

/* Check bracket nesting and operand/operator order. Returns 1 if valid. */
static int validate(int n)
{
    char stack[MAX];
    int  where[MAX];
    int  top = -1;
    int  needOperand = 1;   /* 1: expect operand or open   0: expect operator or close */

    if (n == 0) { printf("Invalid: empty expression\n"); return 0; }

    for (int i = 0; i < n; i++) {
        char c = tokens[i].text[0];
        int  p = tokens[i].pos;

        if (isOperand(c) || isOpen(c)) {
            if (!needOperand) {
                printf("Invalid: missing operator before column %d\n", p);
                return 0;
            }
            if (isOpen(c)) { stack[++top] = c; where[top] = p; }
            else needOperand = 0;
        } else if (isOperator(c)) {
            if (needOperand) {
                printf("Invalid: operator '%c' at column %d has no left operand\n", c, p);
                return 0;
            }
            needOperand = 1;
        } else {                                  /* closing bracket */
            if (top < 0) {
                printf("Invalid: '%c' at column %d has no opening bracket\n", c, p);
                return 0;
            }
            if (stack[top] != matching(c)) {
                printf("Invalid: '%c' at column %d does not match '%c' at column %d\n",
                       c, p, stack[top], where[top]);
                return 0;
            }
            if (needOperand) {
                printf("Invalid: operand expected before '%c' at column %d\n", c, p);
                return 0;
            }
            top--;
        }
    }
    if (needOperand && isOperator(tokens[n - 1].text[0])) {
        printf("Invalid: operator '%c' at column %d has no right operand\n",
               tokens[n - 1].text[0], tokens[n - 1].pos);
        return 0;
    }
    if (top >= 0) {
        printf("Invalid: '%c' at column %d is never closed\n", stack[top], where[top]);
        return 0;
    }
    return 1;
}

/*
 * Shunting-yard. reverse = 0 gives postfix (scan left to right).
 * reverse = 1 gives prefix: scan right to left, swap the bracket roles,
 * flip the associativity rule, then print the output backwards.
 */
static void convert(int n, int reverse)
{
    const char *out[MAX];
    int stack[MAX];                 /* indexes into tokens[] */
    int top = -1, len = 0;

    for (int k = 0; k < n; k++) {
        int i = reverse ? n - 1 - k : k;
        char c = tokens[i].text[0];

        if (isOperand(c)) {
            out[len++] = tokens[i].text;
        } else if (reverse ? isClose(c) : isOpen(c)) {
            stack[++top] = i;
        } else if (reverse ? isOpen(c) : isClose(c)) {
            while (precedence(tokens[stack[top]].text[0]) > 0)
                out[len++] = tokens[stack[top--]].text;
            top--;                  /* discard the matching bracket */
        } else {
            while (top >= 0) {
                int t = precedence(tokens[stack[top]].text[0]);
                int p = precedence(c);
                int popEqual = reverse ? (c == '^') : (c != '^');
                if (t > p || (t == p && popEqual))
                    out[len++] = tokens[stack[top--]].text;
                else
                    break;
            }
            stack[++top] = i;
        }
    }
    while (top >= 0) out[len++] = tokens[stack[top--]].text;

    printf("%s:", reverse ? "Prefix " : "Postfix");
    for (int k = 0; k < len; k++)
        printf(" %s", out[reverse ? len - 1 - k : k]);
    printf("\n");
}

int main(void)
{
    char line[MAX];

    printf("Enter infix expression: ");
    if (!fgets(line, sizeof line, stdin)) return 1;
    printf("\n");
    if (!strchr(line, '\n') && strlen(line) == MAX - 1) {
        printf("Invalid: expression is too long\n");
        return 1;
    }
    line[strcspn(line, "\r\n")] = '\0';

    int n = tokenize(line);
    if (n < 0 || !validate(n)) return 1;

    printf("Valid expression\n");
    convert(n, 0);
    convert(n, 1);
    return 0;
}
