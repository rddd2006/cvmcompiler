CVM++: Educational Compiler and Stack Virtual Machine
=====================================================

1. Overview
-----------

CVM++ is a small end-to-end language implementation in C++17.
It takes a source program written in a minimal custom language and pushes it
through the full pipeline:

    Source text
      -> Lexer
      -> Parser
      -> AST
      -> Compiler
      -> Bytecode
      -> Stack-based Virtual Machine

The project is designed for learning and demonstrations rather than production
use. The codebase is intentionally compact, readable, and test-driven.

Main goals:

- Show how a programming language implementation is layered.
- Demonstrate compilation to a bytecode instruction set.
- Execute that bytecode on a custom VM.
- Provide a CLI that supports source execution, bytecode compilation, bytecode
  execution, and a REPL.


2. High-Level Architecture
--------------------------

The system is split into clear stages.

2.1 Lexer

File locations:

- include/cvm/lexer/lexer.hpp
- src/lexer/lexer.cpp

Responsibility:

- Reads raw source text character by character.
- Produces a linear stream of tokens.
- Tracks line and column numbers for diagnostics.

Key token categories:

- Literals: integers, true, false
- Identifiers
- Keywords: let, print, if, else, while, input
- Operators: +, -, *, /, ==, <, !, =
- Punctuation: (, ), {, }, ;

Output:

- std::vector<Token>

Errors:

- Throws LexerError on unknown characters or malformed lexical input.


2.2 Parser

File locations:

- include/cvm/parser/parser.hpp
- src/parser/parser.cpp

Responsibility:

- Consumes the token stream from the lexer.
- Builds an abstract syntax tree.
- Enforces the language grammar and precedence rules.

Parsing model:

- Recursive descent parser
- Precedence climbing for expressions

Expression precedence from low to high:

1. Equality: ==
2. Comparison: <
3. Addition/Subtraction: +, -
4. Multiplication/Division: *, /
5. Unary: -, !
6. Primary: literals, identifiers, input(), grouped expressions

Output:

- ast::Program

Errors:

- Throws ParseError on invalid syntax.


2.3 AST

File locations:

- include/cvm/ast/ast.hpp
- src/ast/ast.cpp

Responsibility:

- Represents the parsed program in a structured tree form.
- Preserves source line/column metadata on nodes.
- Supports debug printing via the AST dumper.

Main expression node types:

- NumberExpr
- BoolExpr
- IdentExpr
- InputExpr
- UnaryExpr
- BinaryExpr

Main statement node types:

- LetStmt
- ExprStmt
- PrintStmt
- BlockStmt
- IfStmt
- WhileStmt

Top-level container:

- ast::Program


2.4 Compiler

File locations:

- include/cvm/compiler/compiler.hpp
- src/compiler/compiler.cpp

Responsibility:

- Traverses the AST.
- Emits bytecode for the VM.
- Assigns integer slots to variables.
- Patches jump offsets for if/else and while control flow.

Important compiler behaviors:

- Variables are stored in a global variable table indexed by u32.
- "let" reuses an existing variable slot if the name already exists.
- Control flow uses relative jump offsets.
- Every compiled program ends with OP_HALT.

Compiler output:

- CompileResult
  - code: std::vector<uint8_t>
  - varNames: std::vector<std::string>

Debug support:

- Compiler::disassemble(...) prints readable bytecode listings.


2.5 Bytecode File Format

File locations:

- include/cvm/bytecode/format.hpp
- src/bytecode/format.cpp

Responsibility:

- Serializes compiled bytecode to disk.
- Deserializes bytecode files for later VM execution.

Current file format:

- Magic header: CVMB
- Version: 1
- Variable name table
- Raw instruction stream

Why variable metadata is stored:

- The VM needs the correct global slot count for OP_GET_VAR and OP_SET_VAR.
- Debug disassembly can print variable names rather than only numeric indices.


2.6 Virtual Machine

File locations:

- include/cvm/vm/vm.hpp
- src/vm/vm.cpp

Responsibility:

- Executes bytecode instruction by instruction.
- Maintains:
  - instruction pointer
  - operand stack
  - globals vector
  - input stream
  - output stream

Execution model:

- Stack-based VM
- Most instructions pop operands and push results.
- Globals are addressed by integer slot.
- Jumps are relative to the instruction pointer after reading operands.

Runtime error handling:

- Stack underflow
- Type mismatch
- Division by zero
- Invalid jump target
- Undefined variable slot
- Input parsing failure
- Unknown opcode

Errors are reported through RuntimeError with instruction pointer context.


2.7 CLI Layer

File location:

- src/main.cpp

Responsibilities:

- Implements user-facing commands.
- Connects together lexing, parsing, compilation, bytecode serialization,
  disassembly, execution, and the REPL.

Supported commands:

- cvm compile <input.cvm> <output.cvmb> [--debug]
- cvm run <source.cvm> [--debug]
- cvm runbc <program.cvmb> [--debug]
- cvm repl


3. Language Specification
-------------------------

3.1 Types

Supported runtime types:

- Int
- Bool

3.2 Literals

- Integer literals: 0, 1, 42, -7
- Boolean literals: true, false

3.3 Statements

- let x = expr;
- print(expr);
- if (cond) { ... }
- if (cond) { ... } else { ... }
- while (cond) { ... }
- expr;

3.4 Builtins

- input()    reads one line from stdin and parses it as Int
- print(e)   prints the value followed by a newline

3.5 Operators

Binary:

- +   integer addition
- -   integer subtraction
- *   integer multiplication
- /   integer division
- ==  equality
- <   less-than

Unary:

- -   integer negation
- !   boolean negation


4. VM Instruction Set
---------------------

The bytecode ISA is defined in include/cvm/common.hpp.

Instructions:

- OP_CONST_I32     push 32-bit integer
- OP_CONST_TRUE    push true
- OP_CONST_FALSE   push false
- OP_ADD           pop int, int -> push int
- OP_SUB           pop int, int -> push int
- OP_MUL           pop int, int -> push int
- OP_DIV           pop int, int -> push int
- OP_EQ            pop value, value -> push bool
- OP_LT            pop int, int -> push bool
- OP_NEG           pop int -> push int
- OP_NOT           pop bool -> push bool
- OP_GET_VAR       read slot -> push globals[slot]
- OP_SET_VAR       read slot -> pop into globals[slot]
- OP_JUMP          unconditional relative jump
- OP_JUMP_IF_FALSE pop bool and jump if false
- OP_PRINT         pop value and print it
- OP_INPUT         read integer from stdin and push it
- OP_HALT          stop execution

Operand encoding:

- Opcode is one byte.
- i32 and u32 operands are stored in little-endian form.


5. End-to-End Data Flow
-----------------------

For source execution:

1. User runs `./build/cvm run file.cvm --debug`
2. CLI reads source file
3. Lexer tokenizes source
4. Parser builds AST
5. Compiler emits bytecode
6. Optional debug mode prints AST and disassembly
7. VM executes bytecode
8. Output is written to stdout

For bytecode compilation:

1. User runs `./build/cvm compile file.cvm file.cvmb --debug`
2. CLI reads source file
3. Lexer tokenizes source
4. Parser builds AST
5. Compiler emits bytecode
6. Optional debug mode prints AST and disassembly
7. Bytecode format module writes `.cvmb` file

For bytecode execution:

1. User runs `./build/cvm runbc file.cvmb --debug`
2. CLI reads bytecode file
3. Bytecode format module reconstructs CompileResult
4. Optional debug mode prints disassembly
5. VM executes bytecode


6. Repository Layout
--------------------

Top-level structure:

- CMakeLists.txt                  main build file
- README.md                       shorter markdown overview
- readme.txt                      this full plain-text architecture document
- instructions.txt                step-by-step usage guide
- include/cvm/common.hpp          shared runtime values and opcode helpers
- include/cvm/lexer/lexer.hpp     lexer API
- include/cvm/parser/parser.hpp   parser API
- include/cvm/ast/ast.hpp         AST node definitions
- include/cvm/compiler/compiler.hpp
- include/cvm/bytecode/format.hpp
- include/cvm/vm/vm.hpp
- src/lexer/lexer.cpp
- src/parser/parser.cpp
- src/ast/ast.cpp
- src/compiler/compiler.cpp
- src/bytecode/format.cpp
- src/vm/vm.cpp
- src/main.cpp                    CLI
- samples/                        demo programs
- tests/                          unit and integration tests
- build/                          generated build artifacts


7. Build System
---------------

Build tool:

- CMake

Language standard:

- C++17

Primary targets:

- cvm             command-line executable
- cvm_lexer       lexer library
- cvm_parser      parser library
- cvm_ast         AST printer/library
- cvm_compiler    compiler library
- cvm_bytecode    bytecode file-format library
- cvm_vm          virtual machine library
- cvm_tests       test executable


8. Testing Strategy
-------------------

The project includes automated tests across the full stack.

Test groups:

- Lexer tests
- Parser tests
- Compiler tests
- VM tests
- Bytecode file format tests
- Integration tests

Integration tests validate:

- source -> lexer -> parser -> compiler -> VM
- arithmetic
- variables
- booleans
- conditions
- loops
- input handling
- error propagation


9. Debugging and Demo Features
------------------------------

The `--debug` flag is important for demos and architecture walkthroughs.

Source commands with `--debug`:

- `run`
- `compile`
- `runbc`

Debug output can include:

- AST dump
- bytecode disassembly

This is useful when explaining:

- how expressions are parsed
- how statements map to opcodes
- how jumps implement control flow


10. Sample Programs
-------------------

Useful sample files:

- samples/arith.cvm
- samples/vars.cvm
- samples/conds.cvm
- samples/while.cvm
- samples/input.cvm
- samples/calculator.cvm
- samples/truth_machine.cvm

Recommended demos:

- calculator.cvm for input + arithmetic
- truth_machine.cvm for input + branching + looping


11. Limitations and Design Tradeoffs
------------------------------------

Intentional simplifications:

- Only integers and booleans are supported.
- Variables live in a flat global slot table.
- No functions, local scopes, arrays, strings, or heap allocation.
- Bytecode is custom and minimal.
- No optimizer is present.
- No separate static type-checking pass exists.

Practical implications:

- The project stays easy to understand.
- The implementation is suitable for education and presentations.
- It is not intended as a production compiler or VM.


12. Common Failure Modes
------------------------

Lexing errors:

- unsupported characters

Parsing errors:

- missing semicolons
- malformed if/while syntax
- invalid expressions

Compile/runtime issues:

- division by zero
- boolean/integer type mismatch at runtime
- invalid or truncated bytecode file
- missing stdin input for input()


13. Typical Demo Workflow
-------------------------

1. Build the project.
2. Show a `.cvm` source file.
3. Run `compile ... --debug` to show AST and bytecode.
4. Point out a few important opcodes.
5. Run `runbc` on the generated `.cvmb` file.
6. Show the VM output.

Example:

    ./build/cvm compile samples/calculator.cvm build/calculator.cvmb --debug
    printf '8\n2\n' | ./build/cvm runbc build/calculator.cvmb --debug


14. Extension Ideas
-------------------

Natural next steps if the project grows:

- add OP_POP to clean up expression statements
- add logical operators like && and ||
- add <=, >, >=, !=
- add local scopes or stack frames
- add functions and calls
- add string support
- add a type checker
- add a bytecode verifier
- add tracing mode in the VM


15. Key Files to Read First
---------------------------

If someone wants to understand the project quickly, read in this order:

1. src/main.cpp
2. include/cvm/common.hpp
3. src/compiler/compiler.cpp
4. src/vm/vm.cpp
5. src/parser/parser.cpp
6. src/lexer/lexer.cpp
7. tests/test_integration.cpp


16. Summary
-----------

CVM++ is a compact educational compiler + virtual machine project with a clean
pipeline, readable architecture, disk bytecode support, and a useful debug
mode for demonstrations. It is well suited for class demos, portfolio videos,
and interviews where showing the full compilation and execution path matters.
