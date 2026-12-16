# CVM++ 🚀
## Custom Stack-Based Virtual Machine & Bytecode Compiler in C++

A custom programming language compiler and stack-based virtual machine built from scratch in modern C++17.

CVM++ implements an end-to-end language execution pipeline—transforming high-level `.cvm` source code into custom bytecode instructions via a **Lexer**, recursive-descent **Parser**, **AST**, and **Bytecode Compiler**, and executing them on a **Stack-Based Virtual Machine** with call-frame support.

---

## ✨ Key Features

- **Full Compilation Pipeline:** Lexical analysis, precedence-climbing recursive descent parsing, AST generation, bytecode compilation, and stack-based VM execution.
- **Rich Language Constructs:**
  - Static/global & function-scoped local variables (`let x = 10;`)
  - First-class user-defined functions with recursion and isolated call frames (`fn fib(n) { ... }`)
  - Control flow (`if / else`, `while` loops)
  - Data types: Integers, Strings (with escape sequences & concatenation), and Booleans
  - Full operator precedence (`||`, `&&`, `==`, `!=`, `<`, `>`, `<=`, `>=`, `+`, `-`, `*`, `/`, `%`, unary `-` and `!`)
  - Single-line comments (`//`) and interactive I/O (`print()`, `input()`)
- **Developer Tooling & Diagnostics:**
  - Exact **line and column tracking** across lexer, parser, compiler, and runtime errors (e.g., division by zero, undefined variables, stack overflow protection)
  - Bytecode disassembler (`--disassemble`), AST/compiler diagnostics (`--debug`), and execution profiler (`--benchmark`)
  - Interactive multi-line REPL mode
- **Production Build & CI:** Cross-platform **CMake** build system, automated **CTest** unit/integration suite, and **GitHub Actions** CI workflow.

---

## ⚙️ Architecture

```text
Source Code (.cvm)
       │
       ▼
┌──────────────┐
│    Lexer     │  Tokenizes source with line/column tracking
└──────┬───────┘
       ▼
┌──────────────┐
│    Parser    │  Builds AST with full operator precedence
└──────┬───────┘
       ▼
┌──────────────┐
│   Compiler   │  Emits stack-based bytecode & function frames
└──────┬───────┘
       ▼
┌──────────────┐
│  Virtual VM  │  Executes opcodes with operand & call stacks
└──────────────┘
```

---

## 📂 Project Structure

```text
CVMpp/
├── .github/workflows/
│   └── ci.yml              # Automated build & test workflow
├── src/
│   ├── lexer.h / .cpp      # Tokenizer with line/column error tracking
│   ├── parser.h / .cpp     # Precedence-aware recursive descent parser & AST
│   ├── compiler.h / .cpp   # Bytecode generator & disassembler
│   ├── vm.h / .cpp         # Stack-based VM with call stack & runtime checks
│   └── main.cpp            # CLI driver, REPL, disassembler & benchmark flags
├── scripts/
│   ├── hello.cvm           # String output example
│   ├── variables.cvm       # Variable declarations & arithmetic
│   ├── math.cvm            # Operator precedence & modulo arithmetic
│   ├── calculator.cvm      # Interactive user input calculator
│   └── fibonacci.cvm       # Recursive & iterative Fibonacci benchmark
├── tests/
│   └── test_runner.cpp     # Automated unit & integration test suite
├── CMakeLists.txt          # CMake build & CTest configuration
├── LICENSE                 # MIT License
└── README.md
```

---

## 🛠️ How to Build & Test

### Using CMake (Recommended)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### Direct Compilation (`g++`)
```bash
g++ -std=c++17 -O2 -Wall -Wextra src/main.cpp src/lexer.cpp src/parser.cpp src/compiler.cpp src/vm.cpp -o cvm
```

---

## ▶️ Usage

### Run a Script
```bash
./build/cvm scripts/fibonacci.cvm
```

### Disassemble Bytecode & Benchmark Execution
```bash
./build/cvm --disassemble --benchmark scripts/fibonacci.cvm
```

### Launch Interactive REPL
```bash
./build/cvm
```

---

## ⚡ Example Program (`scripts/fibonacci.cvm`)

```c
fn fib(n) {
    if (n <= 1) {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

print("Recursive fib(15):");
print(fib(15));
```

---

## 📄 License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

---

## 👤 Author

**Hardik Jain**
