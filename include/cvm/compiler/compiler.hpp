#pragma once
#include "cvm/ast/ast.hpp"
#include "cvm/common.hpp"
#include <unordered_map>
#include <vector>
#include <string>
#include <ostream>
#include <stdexcept>

namespace cvm {

// ─── CompileError ─────────────────────────────────────────────────────────────
class CompileError : public std::runtime_error {
public:
    explicit CompileError(const std::string& msg) : std::runtime_error(msg) {}
};

// ─── CompileResult ────────────────────────────────────────────────────────────
struct CompileResult {
    std::vector<uint8_t>    code;
    std::vector<std::string> varNames;  // index → variable name (for debug / VM globals)
};

// ─── Compiler ─────────────────────────────────────────────────────────────────
class Compiler {
public:
    /// Optionally seed with an existing variable table (for REPL persistence).
    explicit Compiler(std::unordered_map<std::string, uint32_t> existingVarTable = {});

    CompileResult compile(const ast::Program& program);

    /// Human-readable bytecode listing written to `out`.
    static void disassemble(const CompileResult& result, std::ostream& out);

    /// Expose variable table after compilation (for REPL chaining).
    const std::unordered_map<std::string, uint32_t>& varTable() const { return varTable_; }

private:
    std::unordered_map<std::string, uint32_t> varTable_;
    std::vector<std::string>                  varNames_;
    std::vector<uint8_t>                      code_;

    uint32_t internVar(const std::string& name);

    void emitOp(Opcode op);
    void emitOp_I32(Opcode op, int32_t v);
    void emitOp_U32(Opcode op, uint32_t v);

    // Jump patching: returns index of the 4-byte operand placeholder.
    size_t emitJump(Opcode op);
    void   patchJump(size_t patchPos);   // patches to current code end
    void   emitLoop(size_t loopStart);   // emits back-jump to loopStart

    // AST traversal
    void compileStmt(const ast::Stmt* s);
    void compileExpr(const ast::Expr* e);
    void compileBlock(const ast::BlockStmt* block);
};

} // namespace cvm
