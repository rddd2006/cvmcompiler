#pragma once
#include "cvm/common.hpp"
#include <vector>
#include <string>
#include <iostream>
#include <istream>
#include <ostream>
#include <stdexcept>

namespace cvm {

// ─── RuntimeError ─────────────────────────────────────────────────────────────
class RuntimeError : public std::runtime_error {
public:
    explicit RuntimeError(const std::string& msg) : std::runtime_error(msg) {}
};

// ─── VM ───────────────────────────────────────────────────────────────────────
class VM {
public:
    /// @param code      Bytecode produced by Compiler.
    /// @param globals   Pre-seeded globals (for REPL persistence). Resized as needed.
    /// @param in        Input stream (default: stdin).
    /// @param out       Output stream (default: stdout).
    VM(std::vector<uint8_t>   code,
       std::vector<Value>     globals = {},
       std::istream&          in  = std::cin,
       std::ostream&          out = std::cout);

    /// Execute bytecode. Throws RuntimeError on fatal errors.
    void run();

    /// Globals after execution (for REPL chaining).
    const std::vector<Value>& globals() const { return globals_; }
    std::vector<Value>&       globals()       { return globals_; }

    /// Reset IP and clear stack (keep globals). Useful for REPL.
    void reset(std::vector<uint8_t> newCode);

private:
    std::vector<uint8_t>  code_;
    std::vector<Value>    stack_;
    std::vector<Value>    globals_;
    size_t                ip_{0};
    std::istream&         in_;
    std::ostream&         out_;

    // Instruction dispatch helpers
    uint8_t  readByte();
    int32_t  readI32();
    uint32_t readU32();

    void     push(Value v);
    Value    pop();
    Value&   top();

    // Runtime error helpers
    [[noreturn]] void runtimeError(const std::string& msg);

    // Type-check helpers (throw RuntimeError on mismatch)
    int  popInt(const char* context);
    bool popBool(const char* context);
    int  peekInt(const char* context);
};

} // namespace cvm
