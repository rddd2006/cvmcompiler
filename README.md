# CVM++ — Educational Compiler & Stack VM

A minimal end-to-end compiler pipeline in C++17:  
**Source → Lexer → Parser (AST) → Compiler (Bytecode) → Stack VM**

---

## Quick Start (WSL / Linux / macOS)

### Prerequisites
```bash
sudo apt update && sudo apt install -y cmake g++ build-essential   # WSL/Ubuntu
```

### Build
```bash
git clone <repo>   # or unzip the archive
cd cvm-plus-plus

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

If you are starting from a `.zip`, extract it from the parent directory so you end up with exactly one `cvm-plus-plus/` folder:
```bash
cd ..
unzip cvm-plus-plus.zip
cd cvm-plus-plus
```

When creating a zip, run `zip -r cvm-plus-plus.zip cvm-plus-plus` from the parent directory. Do not zip from inside `cvm-plus-plus/`, and do not use malformed brace lists in the input paths.

The `cvm` binary is at `build/cvm`.

### Compile source to bytecode
```bash
./build/cvm compile samples/calculator.cvm build/calculator.cvmb --debug
./build/cvm compile samples/truth_machine.cvm build/truth_machine.cvmb --debug
```

### Run source directly
```bash
./build/cvm run samples/arith.cvm
./build/cvm run samples/while.cvm
./build/cvm run samples/vars.cvm

# Debug mode: prints AST + bytecode disassembly before execution
./build/cvm run samples/arith.cvm --debug
```

### Run bytecode on the VM
```bash
./build/cvm runbc build/calculator.cvmb --debug
./build/cvm runbc build/truth_machine.cvmb
```

### REPL
```bash
./build/cvm repl
cvm> let x = 10;
cvm> print(x + 5);
15
cvm> exit
```

### Run Tests
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
cd build && ctest --output-on-failure
```

Or run the test binary directly for verbose output:
```bash
./build/tests/cvm_tests --gtest_filter="*" -v
```

---

## Language Reference

### Types
| Type   | Literals          |
|--------|-------------------|
| `Int`  | `0`, `42`, `-3`   |
| `Bool` | `true`, `false`   |

### Operators
| Op   | Operands      | Returns |
|------|---------------|---------|
| `+`  | Int × Int     | Int     |
| `-`  | Int × Int     | Int     |
| `*`  | Int × Int     | Int     |
| `/`  | Int × Int     | Int     |
| `<`  | Int × Int     | Bool    |
| `==` | T × T         | Bool    |
| `-`  | Int (unary)   | Int     |
| `!`  | Bool (unary)  | Bool    |

### Statements
```
let x = expr;              // declare/assign variable
print(expr);               // print Int or Bool
if (cond) { ... }
if (cond) { ... } else { ... }
while (cond) { ... }
```

### Builtins
```
input()    // reads a line from stdin, returns Int
print(e)   // prints e followed by newline
```

### Expression Precedence (low → high)
1. Equality:    `==`
2. Comparison:  `<`
3. Addition:    `+`, `-`
4. Multiply:    `*`, `/`
5. Unary:       `-`, `!`
6. Primary:     literals, identifiers, `input()`, `(expr)`

---

## Project Structure

```
cvm-plus-plus/
├── include/cvm/
│   ├── common.hpp          Value type, Opcode enum, encode/decode helpers
│   ├── lexer/lexer.hpp
│   ├── ast/ast.hpp
│   ├── parser/parser.hpp
│   ├── compiler/compiler.hpp
│   ├── bytecode/format.hpp
│   └── vm/vm.hpp
├── src/
│   ├── lexer/lexer.cpp
│   ├── ast/ast.cpp         (AST pretty-printer)
│   ├── parser/parser.cpp
│   ├── compiler/compiler.cpp
│   ├── bytecode/format.cpp
│   ├── vm/vm.cpp
│   └── main.cpp            (CLI: compile / run / runbc / repl)
├── tests/
│   ├── test_bytecode.cpp
│   ├── test_lexer.cpp
│   ├── test_parser.cpp
│   ├── test_compiler.cpp
│   ├── test_vm.cpp
│   └── test_integration.cpp
└── samples/
    ├── arith.cvm
    ├── calculator.cvm
    ├── vars.cvm
    ├── conds.cvm
    ├── truth_machine.cvm
    ├── while.cvm
    └── input.cvm
```

---

## ISA Summary

| Opcode             | Operand      | Effect               |
|--------------------|--------------|----------------------|
| `OP_CONST_I32`     | i32          | push int             |
| `OP_CONST_TRUE`    | —            | push true            |
| `OP_CONST_FALSE`   | —            | push false           |
| `OP_ADD/SUB/MUL/DIV` | —          | int arithmetic       |
| `OP_EQ / OP_LT`    | —            | comparison → bool    |
| `OP_NEG / OP_NOT`  | —            | unary ops            |
| `OP_GET_VAR`       | u32 index    | push global[index]   |
| `OP_SET_VAR`       | u32 index    | pop → global[index]  |
| `OP_JUMP`          | i32 offset   | unconditional jump   |
| `OP_JUMP_IF_FALSE` | i32 offset   | jump if top == false |
| `OP_PRINT`         | —            | pop & print          |
| `OP_INPUT`         | —            | push int from stdin  |
| `OP_HALT`          | —            | stop                 |

Jump offsets are relative to the byte **immediately after** the 4-byte operand.
