# TinyCalc Compiler

## What Is a Compiler? (For a 5-Year-Old)

Imagine you speak only English, but your friend only understands robot language.
You write: `"x = 5 + 3, print x"` on a piece of paper.
Your friend needs: `"MOV X0, #5; ADD X0, X0, #3; BL _PRINTF"`.

A **compiler** is the translator between you and the robot.
It takes your human-readable code and turns it into something the computer can execute.

Every compiler you've ever used — GCC, Clang, LLVM, Rustc, Go, Java, Python — does
**exactly this same job**. They just handle bigger languages and produce better output.

---

## The Pipeline (How the Magic Happens)

```
  myprog.calc           out.s                out
  ┌──────────┐  Tokens   ┌────────┐  ARM64    ┌────────┐
  │ x = 5    │ ────────→ │ mov x0 │ ────────→ │  exec- │
  │ print x  │  Lexer &  │ #5     │  clang    │ utable │
  │          │  Parser   │ str x0 │  (assem-  │  binary│
  └──────────┘           │ ,[x8]  │  bler +   └────────┘
       ↑                 └────────┘  linker)
       │  source text       ↑
       │  (you write        ↑ ARM64 assembly
       │   this)            ↑ (machine words
       │                    ↑  in text form)
  ┌────┴───────────────────────────────┐
  │   THE COMPILER (this project)      │
  │   ┌───────┐  ┌───────┐  ┌──────┐   │
  │   │LEXER  │→ │PARSER │→ │CODE  │   │
  │   │.h/.cpp│  │.h/.cpp│  │GEN   │   │
  │   └───────┘  └───────┘  │.h/   │   │
  │                         │.cpp  │   │
  │                         └──────┘   │
  └────────────────────────────────────┘
```

**Step-by-step, what happens when you run `./calc myprog.calc`:**

1.  **main.cpp** reads your file into a string — the whole source code is now in memory.

2.  **Lexer** (`lexer.h`, `lexer.cpp`) chews through the string character by character
    and spits out **tokens**. A token is a labeled chunk like `NUMBER(42)`, `PLUS`,
    `IDENTIFIER("x")`, `PRINT`. The lexer groups characters into meaningful words.

3.  **Parser** (`parser.h`, `parser.cpp`) takes the flat list of tokens and builds a
    **tree** — the Abstract Syntax Tree (AST). This tree captures structure:
    `AssignStmt("x", BinaryExpr(Number(5), PLUS, Number(3)))` means "store 5+3 into x".
    The parser knows that `*` binds tighter than `+` (precedence) and that
    parentheses override that (grouping).

4.  **Codegen** (`codegen.h`, `codegen.cpp`) walks the AST and writes ARM64 assembly
    text into a string: `movz x0, #5`, `str x0, [x9]`, `bl _printf`, etc. Every
    node in the tree becomes one or more assembly instructions.

5.  **main.cpp** writes the assembly string to `out.s`, then runs `clang out.s -o out`
    which assembles and links it into a real, runnable executable.

The end result: a native ARM64 binary that runs directly on your Mac.

---

## Project Structure (Every File Explained)

```
calc/
│
├── Makefile            The build recipe. Tells `make` how to compile the C++
│                       compiler itself. Runs clang++ on all src/*.cpp files
│                       and links them into the `calc` executable.
│
├── test.calc           Our test program. Exercises: variables, + - * /, 
│                       precedence, parentheses, unary minus, division.
│                       Expected output: 42 50 11 16 33 -5
│
├── src/                All compiler source code lives here.
│   │
│   ├── main.cpp        THE DRIVER. Reads the input .calc file, hands it to
│   │                   the lexer → parser → codegen chain, writes out.s,
│   │                   and runs clang to produce the final binary.
│   │                   This is the "conductor" that orchestrates everything.
│   │
│   ├── lexer.h         HEADER for the Lexer. Declares the Token type (what
│   │                   kinds of words the lexer recognizes: NUMBER, PLUS,
│   │                   IDENTIFIER, PRINT, etc.) and the Lexer class with
│   │                   its peek/advance/readNumber/readIdent methods.
│   │
│   ├── lexer.cpp       THE LEXER BODY. Scans the source char by char.
│   │                   Skips whitespace, skips comments (//), reads numbers
│   │                   digit-by-digit, reads identifiers letter-by-letter,
│   │                   recognizes the keyword "print", produces a flat list
│   │                   of Tokens. Like sorting LEGO bricks by shape and color.
│   │
│   ├── ast.h           THE AST TYPES. Defines every kind of node in the
│   │                   tree the parser builds:
│   │                     - NumberExpr: a number like 42
│   │                     - VarExpr: a variable like x
│   │                     - UnaryExpr: -5 or +3
│   │                     - BinaryExpr: a + b, x * y, etc.
│   │                     - AssignStmt: x = expr
│   │                     - PrintStmt: print expr
│   │                   Also defines Program (a list of statements).
│   │                   This file is the "blueprint" for all program structure.
│   │
│   ├── parser.h        HEADER for the Parser. Declares the recursive-descent
│   │                   parser methods: parseExpr, parseTerm, parseFactor.
│   │
│   ├── parser.cpp      THE PARSER BODY. Takes the flat token list from the
│   │                   lexer and builds the AST tree. Uses a technique called
│   │                   "recursive descent" — each grammar rule (expr → term,
│   │                   term → factor, factor → number/ident/paren) is a
│   │                   function that calls the others. This is exactly how
│   │                   GCC and Clang parse C++, just with more rules.
│   │
│   ├── codegen.h       HEADER for the Codegen. Declares the generate()
│   │                   function and helpers like genExpr, genStmt, emitMov.
│   │
│   └── codegen.cpp     THE CODE GENERATOR. Walks the AST and writes ARM64
│                       assembly instructions. For each node type, it emits
│                       the right instructions:
│                         - Number 42 → "movz x0, #42"
│                         - Var x    → "adrp x9, _x@PAGE / ldr x0, [x9]"
│                         - a + b    → evaluate a, push to stack, eval b,
│                                       pop a, "add x0, x1, x0"
│                         - print x  → eval x, push to stack (variadic args
│                                       go on stack on ARM64 macOS!), call printf
│
├── obj/                Compiled .o files (created by make). Intermediate
│                       build artifacts for the C++ compiler itself.
│
├── out.s               The generated ARM64 assembly from the last compile.
│                       Read this to see what your .calc program looks like
│                       in machine-word form. This is "the robot language."
│
└── out                 The final executable. Run it with ./out.
```

---

## The Language (Full Spec)

Our language is a tiny arithmetic calculator. Everything is an integer (64-bit).

### Statements

| Syntax | Meaning | Example |
|--------|---------|---------|
| `print <expr>` | Evaluate and print | `print 42` |
| `var = <expr>` | Store result in variable | `x = 5 + 3` |

### Expressions (in order of precedence)

| Rule | What it matches | Example |
|------|----------------|---------|
| `factor` | single number, variable, `(expr)`, or `+expr` / `-expr` | `42`, `x`, `(5+3)`, `-10` |
| `term` | `factor (* / factor)*` | `3 * 2`, `100 / 3` |
| `expr` | `term (+ - term)*` | `5 + 3`, `x - y` |

### Comments

`//` to end of line — ignored.

### Example

```
// Fahrenheit to Celsius
f = 212
c = (f - 32) * 5 / 9
print c
```

Prints: `100`

---

## Building and Running

### Build the compiler itself (C++ → `calc` executable)

```bash
cd calc
make
```

This compiles all `src/*.cpp` files with clang++ and produces the `calc` binary.

### Write a program

```bash
cat > myprog.calc << 'EOF'
x = 5
y = x * 3
print y
EOF
```

### Compile it

```bash
./calc myprog.calc
```

This produces `out.s` (ARM64 assembly) and `out` (executable).

### Run it

```bash
./out
```

### See the generated assembly

```bash
cat out.s
```

You'll see exactly what ARM64 instructions your program became.

### One-command test

```bash
make test   # compiles test.calc
make check  # runs the result (./out)
```

### Clean

```bash
make clean
```

---

## How Real Compilers Compare

| Feature | TinyCalc | GCC / Clang |
|---------|----------|-------------|
| **Lexer** | Hand-written, ~70 lines | Auto-generated from .l/.ll files (flex, lex), thousands of rules |
| **Parser** | Recursive descent, ~100 lines | LALR(1) or recursive descent, thousands of grammar rules |
| **AST** | 6 node types | Hundreds of node types (if, while, for, class, template, etc.) |
| **Intermediate Representation** | None — goes straight to assembly | LLVM IR / GIMPLE — multi-stage IR with dozens of optimization passes |
| **Optimization** | None | Constant folding, dead code elimination, inlining, loop unrolling, vectorization, etc. |
| **Backend** | Writes ARM64 text directly | Targets x86, ARM, RISC-V, WebAssembly, GPU, etc. |
| **Error handling** | First error stops | Reports multiple errors, suggests fixes |
| **Linking** | Single file, calls clang | Handles .o files, archives, shared libs, symbol resolution across thousands of files |
| **Self-hosting** | No | GCC compiles itself, Clang compiles itself |

The **architecture is identical** — the pipeline is the same. GCC and Clang just
have infinitely more nodes in each stage.

---

## The ARM64 Printf Gotcha

During debugging we discovered something critical:

On **macOS ARM64**, variadic functions like `printf` receive their extra arguments
**on the stack**, not in registers `x1`-`x7`. This is different from how normal
functions pass arguments.

```asm
// WRONG — passes value in x1, prints garbage
mov  x1, #42
bl   _printf

// CORRECT — stores value on stack
mov  x9, #42
str  x9, [sp]    // variadic arg on the stack
bl   _printf
add  sp, sp, #8  // clean up
```

This is specific to the ARM64 macOS ABI (Application Binary Interface). The
AAPCS (ARM Architecture Procedure Call Standard) specifies that for variadic
calls, arguments may need to be on the stack. Different OSes handle this
differently — on Linux ARM64, variadic args also go on the stack, but the
exact mechanism varies. Our codegen correctly handles this by doing:

```cpp
genExpr(*p->expr);           // compute value → x0
emit("str  x0, [sp, #-16]!"); // push to stack (variadic slot)
emit("adrp x0, _fmt@PAGE");   // format string → x0
emit("add  x0, x0, _fmt@PAGEOFF");
emit("bl   _printf");          // call printf
emit("add  sp, sp, #16");      // pop stack
```

---

## How to Rebuild This Entire Project From Scratch

You need: macOS with Xcode command line tools (`clang++`).

```bash
# 1. Create the project directory
mkdir -p ~/mycompiler/src
cd ~/mycompiler

# 2. Write each file (copy from the source above — every file is in src/)
#    You need these files:
#      src/lexer.h   src/lexer.cpp
#      src/ast.h
#      src/parser.h  src/parser.cpp
#      src/codegen.h src/codegen.cpp
#      src/main.cpp
#      Makefile
#      test.calc

# 3. Build
make

# 4. Test
make test && make check
# Expected: 42 50 11 16 33 -5

# 5. Write your own program
echo 'n = 1 + 1
print n' > hello.calc

# 6. Compile and run
./calc hello.calc && ./out
# Expected: 2

# 7. Read the generated assembly
cat out.s

# 8. Celebrate — you just built a compiler
```

---

## Suggested Next Steps (To Make It Your Own)

1. **Add `read` statement** — `read x` reads a number from stdin and stores it.
   Needs: new token, new AST node, new parser rule, syscall or scanf in codegen.

2. **Add `if` / `goto`** — conditionals and jumps. Needs: comparison operators,
   labels in assembly (like `.L0:`), conditional branch instructions (`b.eq`, `b.gt`).

3. **Add while loops** — `while (cond) { stmts }`. Builds on if/goto.

4. **Add string type** — variables could hold text too. Store pointers, print with `%s`.

5. **Add proper error messages** — show line numbers, highlight the problem area.

6. **Add an optimization pass** — constant folding: `3 + 5` becomes `8` at compile time.

7. **Target x86-64 too** — add a second backend. The frontend stays the same,
   only codegen changes. This is how LLVM works — one frontend, many backends.

8. **Self-host** — write a TinyCalc compiler in TinyCalc itself. The ultimate
   "eating your own dogfood" moment.

---

## The Big Picture

Every compiler, from this 500-line calculator to Clang's 5-million-line C++
compiler, works the same way:

```
TEXT  →  TOKENS  →  TREE  →  IR  →  MACHINE CODE
(lex)    (parse)    (semantics)  (codegen)
```

You now understand this pipeline because you built every piece of it.

GCC and Clang? They just have more tokens, more tree nodes, more optimization
passes, and target more CPUs. The skeleton is identical.

You've built a compiler. Really.
