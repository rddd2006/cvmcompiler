#include "cvm/lexer/lexer.hpp"
#include "cvm/parser/parser.hpp"
#include "cvm/compiler/compiler.hpp"
#include "cvm/bytecode/format.hpp"
#include "cvm/vm/vm.hpp"
#include "cvm/ast/ast.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>

using namespace cvm;

// ─── Helper: compile a source string ─────────────────────────────────────────
static CompileResult compileSource(const std::string& source, bool debug) {
    // Lex
    Lexer lexer(source);
    auto tokens = lexer.tokenize();

    // Parse
    Parser parser(std::move(tokens));
    ast::Program program = parser.parseProgram();

    if (debug) {
        ast::dumpProgram(program);
    }

    // Compile
    Compiler compiler;
    CompileResult result = compiler.compile(program);

    if (debug) {
        Compiler::disassemble(result, std::cout);
    }

    return result;
}

// ─── Helper: run an already-compiled program ─────────────────────────────────
static void runProgram(const CompileResult& program,
                       std::istream& in,
                       std::ostream& out) {
    std::vector<Value> globals(program.varNames.size());
    VM vm(program.code, globals, in, out);
    vm.run();
}

static std::string readTextFile(const char* filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error(std::string("cannot open file '") + filepath + "'");
    }
    std::ostringstream buf;
    buf << file.rdbuf();
    return buf.str();
}

// ─── `cvm run <file.cvm> [--debug]` ──────────────────────────────────────────
static int cmdRunSource(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: cvm run <file.cvm> [--debug]\n";
        return 1;
    }
    const char* filepath = argv[2];
    bool debug = (argc >= 4 && std::strcmp(argv[3], "--debug") == 0);

    try {
        std::string source = readTextFile(filepath);
        CompileResult program = compileSource(source, debug);
        runProgram(program, std::cin, std::cout);
    } catch (const LexerError& e) {
        std::cerr << "[Lexer Error] " << e.what() << "\n";
        return 1;
    } catch (const ParseError& e) {
        std::cerr << "[Parse Error] " << e.what() << "\n";
        return 1;
    } catch (const CompileError& e) {
        std::cerr << "[Compile Error] " << e.what() << "\n";
        return 1;
    } catch (const RuntimeError& e) {
        std::cerr << "[Runtime Error] " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }
    return 0;
}

// ─── `cvm compile <input.cvm> <output.cvmb> [--debug]` ──────────────────────
static int cmdCompile(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage: cvm compile <input.cvm> <output.cvmb> [--debug]\n";
        return 1;
    }

    const char* inputPath = argv[2];
    const char* outputPath = argv[3];
    bool debug = (argc >= 5 && std::strcmp(argv[4], "--debug") == 0);

    try {
        std::string source = readTextFile(inputPath);
        CompileResult program = compileSource(source, debug);
        writeBytecodeFile(program, outputPath);
        std::cout << "Wrote bytecode to " << outputPath << "\n";
    } catch (const LexerError& e) {
        std::cerr << "[Lexer Error] " << e.what() << "\n";
        return 1;
    } catch (const ParseError& e) {
        std::cerr << "[Parse Error] " << e.what() << "\n";
        return 1;
    } catch (const CompileError& e) {
        std::cerr << "[Compile Error] " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    return 0;
}

// ─── `cvm runbc <file.cvmb> [--debug]` ───────────────────────────────────────
static int cmdRunBytecode(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: cvm runbc <file.cvmb> [--debug]\n";
        return 1;
    }

    const char* filepath = argv[2];
    bool debug = (argc >= 4 && std::strcmp(argv[3], "--debug") == 0);

    try {
        BytecodeFile bytecode = readBytecodeFile(filepath);
        if (debug) {
            Compiler::disassemble(bytecode.program, std::cout);
        }
        runProgram(bytecode.program, std::cin, std::cout);
    } catch (const RuntimeError& e) {
        std::cerr << "[Runtime Error] " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    return 0;
}

// ─── `cvm repl` ──────────────────────────────────────────────────────────────
static int cmdRepl() {
    std::unordered_map<std::string, uint32_t> varTable;
    std::vector<Value> globals;

    std::cout << "CVM++ REPL  (type 'exit' to quit)\n";

    std::string input;
    int braceDepth = 0;

    while (true) {
        std::cout << (braceDepth > 0 ? "  ... " : "cvm> ") << std::flush;

        std::string line;
        if (!std::getline(std::cin, line)) break; // EOF

        if (line == "exit" || line == "quit") break;

        input += line + "\n";

        // Track brace depth to detect when a block is complete.
        for (char c : line) {
            if (c == '{') ++braceDepth;
            else if (c == '}') --braceDepth;
        }

        // Execute when: braces are balanced AND last non-whitespace is ';' or '}'
        std::string trimmed = line;
        while (!trimmed.empty() && std::isspace(static_cast<unsigned char>(trimmed.back())))
            trimmed.pop_back();

        bool readyToExec = (braceDepth <= 0) &&
                           !trimmed.empty() &&
                           (trimmed.back() == ';' || trimmed.back() == '}');

        if (readyToExec) {
            try {
                Lexer lexer(input);
                auto tokens = lexer.tokenize();
                Parser parser(std::move(tokens));
                ast::Program program = parser.parseProgram();
                Compiler compiler(varTable);
                CompileResult result = compiler.compile(program);
                varTable = compiler.varTable();

                if (globals.size() < result.varNames.size()) {
                    globals.resize(result.varNames.size());
                }

                VM vm(std::move(result.code), globals, std::cin, std::cout);
                vm.run();
                globals = vm.globals();
            } catch (const std::exception& e) {
                std::cerr << "Error: " << e.what() << "\n";
            }
            input.clear();
            braceDepth = 0;
        }
    }
    std::cout << "\nBye!\n";
    return 0;
}

// ─── Entry point ─────────────────────────────────────────────────────────────
int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage:\n"
                  << "  cvm compile <input.cvm> <output.cvmb> [--debug]\n"
                  << "  cvm run <file.cvm> [--debug]\n"
                  << "  cvm runbc <file.cvmb> [--debug]\n"
                  << "  cvm repl\n";
        return 1;
    }

    std::string cmd = argv[1];
    if (cmd == "compile") return cmdCompile(argc, argv);
    if (cmd == "run")     return cmdRunSource(argc, argv);
    if (cmd == "runbc")   return cmdRunBytecode(argc, argv);
    if (cmd == "repl")    return cmdRepl();

    std::cerr << "Unknown command '" << cmd << "'. Use 'compile', 'run', 'runbc', or 'repl'.\n";
    return 1;
}
