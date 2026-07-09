# v2 — Full Language Spec

## Pipeline

```
source → Lexer → Tokens → Parser → AST → Codegen → ARM64 asm → clang → exe
```

---

## Language

### Literals

| Type | Example | Notes |
|------|---------|-------|
| Integer | `42`, `-5` | 64-bit signed |
| String | `"hello"` | Double-quoted, no escapes yet |

### Variables

No declaration — created on first assignment. All variables are 64-bit integers.
String variables store a pointer (integer address). Top-level variables are
global (.data); function variables are stack-allocated with proper scoping.

```
x = 42
name = "alice"
```

### Operators (precedence high → low)

| Level | Operators | Associativity |
|-------|-----------|---------------|
| 1 (highest) | `+` `-` (unary) | right |
| 2 | `*` `/` | left |
| 3 | `+` `-` (binary) | left |
| 4 | `==` `!=` `<` `>` `<=` `>=` | left |

Comparisons produce 1 (true) or 0 (false).

### Statements

```
stmt ::= print expr
       | read ident
       | ident = expr
       | if expr block (else block)?
       | while expr block
       | return expr?
       | block

block ::= { stmt* }
```

`print` with an integer prints the number. `print` with a string prints the text.
`read x` reads a 64-bit integer from stdin into `x`.

### Functions

```
fn name(params) { stmt* }

params ::= ident (, ident)*
```

Functions return the value of `return expr`, or 0 if no return.
Function calls are expressions: `name(args)`.
Recursion is NOT supported (variables are global; each call overwrites them).

### Comments

```
// to end of line
```

### Example

```
fn fib(n) {
    if n <= 1 {
        return 1
    }
    return fib(n - 1) + fib(n - 2)   // won't work — no recursion
}

// Iterative version
fn fib_iter(n) {
    a = 0
    b = 1
    while n > 0 {
        tmp = a + b
        a = b
        b = tmp
        n = n - 1
    }
    return a
}

n = 10
print "fib("
print n
print ") = "
print fib_iter(n)
```

---

## Files

### `src/ast.h` — AST node definitions

New types beyond v1:
- `StringExpr` — string literal `"hello"`
- `ComparisonExpr` — `== != < > <= >=`
- `CallExpr` — function call `name(args)`
- `IfStmt` — `if (cond) thenBlock [elseBlock]`
- `WhileStmt` — `while (cond) body`
- `BlockStmt` — `{ stmts }`
- `ReturnStmt` — `return [expr]`
- `ReadStmt` — `read var`
- `FnDef` — `fn name(params) body`

`Program` now holds `functions` + `topLevel` statements.

### `src/lexer.h`, `src/lexer.cpp` — Lexer

New tokens: `IF ELSE WHILE FN RETURN READ STRING EQ NE LT GT LE GE LBRACE RBRACE COMMA`

String literals: when `"` is seen, read until closing `"`, produce a STRING token.

### `src/parser.h`, `src/parser.cpp` — Parser

Grammar additions (recursive descent):

```
program ::= (fn_def | stmt)*
fn_def ::= FN IDENT LPAREN params? RPAREN block
params ::= IDENT (COMMA IDENT)*

stmt ::= IF expr block (ELSE block)?
       | WHILE expr block
       | READ IDENT
       | RETURN expr?
       | PRINT expr
       | IDENT EQUALS expr
       | block

block ::= LBRACE stmt* RBRACE

expr ::= comparison
comparison ::= addition ((EQ|NE|LT|GT|LE|GE) addition)*
addition ::= term ((PLUS|MINUS) term)*
term ::= factor ((STAR|SLASH) factor)*
factor ::= NUMBER | STRING | IDENT | IDENT LPAREN args RPAREN
         | LPAREN expr RPAREN | (PLUS|MINUS) factor
args ::= expr (COMMA expr)*
```

### `src/codegen.h`, `src/codegen.cpp` — Code Generator

**Symbol table:** two-tier
- Global scope: names → `.data` labels (like v1)
- Function scope: names → stack offsets from `fp` (x29)

**Function prologue:**
```
stp  x29, x30, [sp, #-16]!
mov  x29, sp
// (params saved to stack, locals allocated incrementally)
```

**Function epilogue:**
```
mov  sp, x29
ldp  x29, x30, [sp], #16
ret
```

**If/while** use ARM64 conditional branches with unique labels (.L0, .L1, …).
Comparisons use `cmp` + `cset`.

**Print of string** uses `printf("%s\n", str_addr)` — string in `__TEXT,__cstring`.

**Read** uses `scanf("%lld", &var)`.

**Variadic args** follow the macOS ARM64 ABI: on the stack (not in registers).

### `src/main.cpp` — Driver

Unchanged structure, but iterates over functions + top-level statements.

### `Makefile`, `test.calc`

Minimal updates.

---

## Build & Run

```
make
./calc test.calc
./out
```
