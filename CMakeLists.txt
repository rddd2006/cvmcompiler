cmake_minimum_required(VERSION 3.14)
project(cvm_plus_plus VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ─── Library: Lexer ──────────────────────────────────────────────────────────
add_library(cvm_lexer src/lexer/lexer.cpp)
target_include_directories(cvm_lexer PUBLIC include)

# ─── Library: AST (header + printer implementation) ─────────────────────────
add_library(cvm_ast src/ast/ast.cpp)
target_include_directories(cvm_ast PUBLIC include)

# ─── Library: Parser ─────────────────────────────────────────────────────────
add_library(cvm_parser src/parser/parser.cpp)
target_include_directories(cvm_parser PUBLIC include)
target_link_libraries(cvm_parser PUBLIC cvm_lexer cvm_ast)

# ─── Library: Compiler ───────────────────────────────────────────────────────
add_library(cvm_compiler src/compiler/compiler.cpp)
target_include_directories(cvm_compiler PUBLIC include)
target_link_libraries(cvm_compiler PUBLIC cvm_parser)

# ─── Library: Bytecode file format ───────────────────────────────────────────
add_library(cvm_bytecode src/bytecode/format.cpp)
target_include_directories(cvm_bytecode PUBLIC include)
target_link_libraries(cvm_bytecode PUBLIC cvm_compiler)

# ─── Library: VM ─────────────────────────────────────────────────────────────
add_library(cvm_vm src/vm/vm.cpp)
target_include_directories(cvm_vm PUBLIC include)

# ─── Executable ──────────────────────────────────────────────────────────────
add_executable(cvm src/main.cpp)
target_link_libraries(cvm
    PRIVATE cvm_lexer cvm_ast cvm_parser cvm_compiler cvm_bytecode cvm_vm)

# ─── Tests ───────────────────────────────────────────────────────────────────
enable_testing()
add_subdirectory(tests)
