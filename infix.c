/*
 * Infix to Postfix and Prefix: validate, convert step by step, evaluate.
 * Operands : alphanumeric (a, x1, 42)
 * Operators: + - * / % ^   (^ is right associative, the rest left)
 * Brackets : () {} []
 * Values   : 64-bit integers (division drops the fraction)
 * Build    : gcc -std=c99 -Wall -Wextra -o infix infix.c
 */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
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

/* Append a word to a space separated line. */
static void add(char *line, const char *word)
{
    if (*line) strcat(line, " ");
    strcat(line, word);
}

static int step;

/* Print one row of the conversion trace. */
static void show(const char *token, const char *action,
                 const int *stack, int top, const char **out, int len)
{
    static char st[3 * MAX], op[3 * MAX];
    st[0] = op[0] = '\0';
    for (int i = 0; i <= top; i++) add(st, tokens[stack[i]].text);
    for (int i = 0; i < len; i++)  add(op, out[i]);
    printf("%-4d | %-6s | %-16s | %-14s | %s\n", ++step, token, action, st, op);
}

/*
 * Shunting-yard. reverse = 0 gives postfix (scan left to right).
 * reverse = 1 gives prefix: scan right to left, swap the bracket roles,
 * flip the associativity rule, then reverse the output.
 */
static void convert(int n, int reverse, const char **result, int *count)
{
    const char *out[MAX];
    int stack[MAX];                 /* indexes into tokens[] */
    int top = -1, len = 0;

    step = 0;
    printf("\n--- %s conversion ---\n", reverse ? "Prefix" : "Postfix");
    printf("Step | Token  | Action           | Stack          | Output\n");

    for (int k = 0; k < n; k++) {
        int i = reverse ? n - 1 - k : k;
        const char *word = tokens[i].text;
        char c = word[0];

        if (isOperand(c)) {
            out[len++] = word;
            show(word, "Output operand", stack, top, out, len);
        } else if (reverse ? isClose(c) : isOpen(c)) {
            stack[++top] = i;
            show(word, "Push bracket", stack, top, out, len);
        } else if (reverse ? isOpen(c) : isClose(c)) {
            while (precedence(tokens[stack[top]].text[0]) > 0) {
                out[len++] = tokens[stack[top--]].text;
                show(word, "Pop", stack, top, out, len);
            }
            top--;                  /* discard the matching bracket */
            show(word, "Discard brackets", stack, top, out, len);
        } else {
            while (top >= 0) {
                int t = precedence(tokens[stack[top]].text[0]);
                int p = precedence(c);
                int popEqual = reverse ? (c == '^') : (c != '^');
                if (t > p || (t == p && popEqual)) {
                    out[len++] = tokens[stack[top--]].text;
                    show(word, "Pop", stack, top, out, len);
                } else {
                    break;
                }
            }
            stack[++top] = i;
            show(word, "Push operator", stack, top, out, len);
        }
    }
    while (top >= 0) {
        out[len++] = tokens[stack[top--]].text;
        show("-", "Pop remaining", stack, top, out, len);
    }

    for (int k = 0; k < len; k++)
        result[k] = out[reverse ? len - 1 - k : k];
    *count = len;

    printf("%s:", reverse ? "Prefix " : "Postfix");
    for (int k = 0; k < len; k++) printf(" %s", result[k]);
    printf("\n");
}

/* ---------------- Evaluation ---------------- */

static const char *names[MAX];      /* distinct variable names */
static long long values[MAX];
static int nameCount;

static int isNumber(const char *s)
{
    while (*s)
        if (!isdigit((unsigned char)*s++)) return 0;
    return 1;
}

static int parseValue(const char *s, long long *v)
{
    char *end;
    errno = 0;
    *v = strtoll(s, &end, 10);
    if (end == s || errno == ERANGE) return 0;
    while (isspace((unsigned char)*end)) end++;
    return *end == '\0';
}

/* Ask the user for the value of every variable, once each. */
static int readValues(int n)
{
    char line[MAX];
    for (int i = 0; i < n; i++) {
        const char *w = tokens[i].text;
        if (!isOperand(w[0]) || isNumber(w)) continue;
        int j = 0;
        while (j < nameCount && strcmp(names[j], w) != 0) j++;
        if (j < nameCount) continue;
        for (;;) {
            printf("Enter value of %s: ", w);
            if (!fgets(line, sizeof line, stdin)) return 0;
            if (parseValue(line, &values[nameCount])) break;
            printf("\nPlease enter a whole number.\n");
        }
        printf("\n");
        names[nameCount++] = w;
    }
    return 1;
}

/* Compute a op b. Returns an error message, or NULL on success. */
static const char *apply(long long a, char op, long long b, long long *r)
{
    const char *big = "result is too large";
    switch (op) {
    case '+': return __builtin_add_overflow(a, b, r) ? big : NULL;
    case '-': return __builtin_sub_overflow(a, b, r) ? big : NULL;
    case '*': return __builtin_mul_overflow(a, b, r) ? big : NULL;
    case '/':
    case '%':
        if (b == 0) return "division by zero";
        if (a == LLONG_MIN && b == -1) return big;
        *r = op == '/' ? a / b : a % b;
        return NULL;
    default:                        /* '^' by repeated squaring */
        if (b < 0) return "negative exponent";
        *r = 1;
        while (b > 0) {
            if (b % 2 && __builtin_mul_overflow(*r, a, r)) return big;
            b /= 2;
            if (b && __builtin_mul_overflow(a, a, &a)) return big;
        }
        return NULL;
    }
}

/* Postfix is read left to right, prefix right to left. */
static void evaluate(const char **expr, int len, int prefix)
{
    long long stack[MAX];
    int top = -1;

    printf("\n--- %s evaluation ---\n", prefix ? "Prefix" : "Postfix");
    for (int k = 0; k < len; k++) {
        const char *w = expr[prefix ? len - 1 - k : k];
        printf("%-4d | %-6s | ", k + 1, w);

        if (isOperand(w[0])) {
            long long v = 0;
            if (isNumber(w)) {
                if (!parseValue(w, &v)) { printf("Error: number is too large\n"); return; }
            } else {
                for (int j = 0; j < nameCount; j++)
                    if (strcmp(names[j], w) == 0) v = values[j];
            }
            stack[++top] = v;
            printf("push %lld", v);
        } else {
            long long first = stack[top--];
            long long second = stack[top--];
            long long a = prefix ? first : second;      /* left operand  */
            long long b = prefix ? second : first;      /* right operand */
            long long r;
            const char *error = apply(a, w[0], b, &r);
            if (error) { printf("Error: %s\n", error); return; }
            stack[++top] = r;
            printf("%lld %c %lld = %lld", a, w[0], b, r);
        }

        printf(" | stack:");
        for (int i = 0; i <= top; i++) printf(" %lld", stack[i]);
        printf("\n");
    }
    printf("Value: %lld\n", stack[top]);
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

    static const char *postfix[MAX], *prefix[MAX];
    int postLen, preLen;
    convert(n, 0, postfix, &postLen);
    convert(n, 1, prefix, &preLen);

    printf("\n");
    if (!readValues(n)) return 1;
    evaluate(postfix, postLen, 0);
    evaluate(prefix, preLen, 1);
    return 0;
}
