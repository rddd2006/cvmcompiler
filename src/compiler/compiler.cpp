#include "cvm/compiler/compiler.hpp"
#include "cvm/ast/ast.hpp"
#include <cstdio>
#include <stdexcept>

namespace cvm {

// ─── Constructor ──────────────────────────────────────────────────────────────
Compiler::Compiler(std::unordered_map<std::string, uint32_t> existingVarTable)
    : varTable_(std::move(existingVarTable)) {
    // Rebuild varNames_ from existing table so indices stay consistent.
    varNames_.resize(varTable_.size());
    for (auto& [name, idx] : varTable_) {
        varNames_[idx] = name;
    }
}

// ─── Variable internment ─────────────────────────────────────────────────────
uint32_t Compiler::internVar(const std::string& name) {
    auto it = varTable_.find(name);
    if (it != varTable_.end()) return it->second;
    uint32_t idx = static_cast<uint32_t>(varNames_.size());
    varTable_[name] = idx;
    varNames_.push_back(name);
    return idx;
}

// ─── Emit helpers ─────────────────────────────────────────────────────────────
void Compiler::emitOp(Opcode op) {
    code_.push_back(static_cast<uint8_t>(op));
}

void Compiler::emitOp_I32(Opcode op, int32_t v) {
    emitOp(op);
    emitI32(code_, v);
}

void Compiler::emitOp_U32(Opcode op, uint32_t v) {
    emitOp(op);
    emitU32(code_, v);
}

// ─── Jump patching ───────────────────────────────────────────────────────────
// Returns the index of the placeholder operand (4 bytes of zeros).
size_t Compiler::emitJump(Opcode op) {
    emitOp(op);
    size_t patchPos = code_.size(); // index of first operand byte
    emitI32(code_, 0);              // placeholder
    return patchPos;
}

// Patches the placeholder at patchPos so the jump targets the current end of code.
// Offset is relative to the byte immediately after the 4-byte operand.
void Compiler::patchJump(size_t patchPos) {
    // ip after reading operand = patchPos + 4
    int32_t offset = static_cast<int32_t>(code_.size()) -
                     static_cast<int32_t>(patchPos + 4);
    patchI32(code_, patchPos, offset);
}

// Emit an unconditional back-jump to loopStart.
void Compiler::emitLoop(size_t loopStart) {
    emitOp(Opcode::OP_JUMP);
    // ip after reading this operand = code_.size() + 4 (bytes we're about to emit)
    int32_t offset = static_cast<int32_t>(loopStart) -
                     static_cast<int32_t>(code_.size() + 4);
    emitI32(code_, offset);
}

// ─── Compile entry ────────────────────────────────────────────────────────────
CompileResult Compiler::compile(const ast::Program& program) {
    code_.clear();
    for (auto& stmt : program.stmts) {
        compileStmt(stmt.get());
    }
    emitOp(Opcode::OP_HALT);
    return CompileResult{code_, varNames_};
}

// ─── Statement compilation ────────────────────────────────────────────────────
void Compiler::compileStmt(const ast::Stmt* s) {
    if (!s) throw CompileError("Null statement");

    if (auto* ls = dynamic_cast<const ast::LetStmt*>(s)) {
        compileExpr(ls->value.get());
        uint32_t idx = internVar(ls->name);
        emitOp_U32(Opcode::OP_SET_VAR, idx);

    } else if (auto* ps = dynamic_cast<const ast::PrintStmt*>(s)) {
        compileExpr(ps->expr.get());
        emitOp(Opcode::OP_PRINT);

    } else if (auto* es = dynamic_cast<const ast::ExprStmt*>(s)) {
        compileExpr(es->expr.get());
        // Expression result is left on stack; pop it (we don't have OP_POP, so
        // for MVP the spec doesn't require expression statement side-effects to
        // be discarded — the stack will be consumed by OP_HALT implicitly. But
        // to be correct we add a discard via a trick: no OP_POP in ISA, so we
        // need to handle this. The spec doesn't define OP_POP, so we'll leave
        // expression statement results on the stack — acceptable for MVP.)
        // (The alternative: only meaningful expr stmts are assignments, which
        //  the spec doesn't include; `input();` without assignment is edge case.)

    } else if (auto* blk = dynamic_cast<const ast::BlockStmt*>(s)) {
        compileBlock(blk);

    } else if (auto* ifs = dynamic_cast<const ast::IfStmt*>(s)) {
        // Compile condition
        compileExpr(ifs->condition.get());

        // Jump past then-block if false
        size_t jifPatch = emitJump(Opcode::OP_JUMP_IF_FALSE);

        // Then-block
        compileBlock(ifs->thenBlock.get());

        if (ifs->elseBlock) {
            // Jump past else-block at end of then-block
            size_t jmpPatch = emitJump(Opcode::OP_JUMP);
            // Patch JIF to start of else-block
            patchJump(jifPatch);
            // Else-block
            compileBlock(ifs->elseBlock.get());
            // Patch JMP to past else-block
            patchJump(jmpPatch);
        } else {
            // No else: patch JIF to past then-block
            patchJump(jifPatch);
        }

    } else if (auto* ws = dynamic_cast<const ast::WhileStmt*>(s)) {
        size_t loopStart = code_.size();

        compileExpr(ws->condition.get());
        size_t jifPatch = emitJump(Opcode::OP_JUMP_IF_FALSE);

        compileBlock(ws->body.get());

        emitLoop(loopStart);        // back-jump to condition
        patchJump(jifPatch);        // exit when condition is false

    } else {
        throw CompileError("Unknown statement type");
    }
}

void Compiler::compileBlock(const ast::BlockStmt* block) {
    for (auto& stmt : block->stmts) {
        compileStmt(stmt.get());
    }
}

// ─── Expression compilation ───────────────────────────────────────────────────
void Compiler::compileExpr(const ast::Expr* e) {
    if (!e) throw CompileError("Null expression");

    if (auto* n = dynamic_cast<const ast::NumberExpr*>(e)) {
        emitOp_I32(Opcode::OP_CONST_I32, n->value);

    } else if (auto* b = dynamic_cast<const ast::BoolExpr*>(e)) {
        emitOp(b->value ? Opcode::OP_CONST_TRUE : Opcode::OP_CONST_FALSE);

    } else if (auto* id = dynamic_cast<const ast::IdentExpr*>(e)) {
        uint32_t idx = internVar(id->name);
        emitOp_U32(Opcode::OP_GET_VAR, idx);

    } else if (dynamic_cast<const ast::InputExpr*>(e)) {
        emitOp(Opcode::OP_INPUT);

    } else if (auto* u = dynamic_cast<const ast::UnaryExpr*>(e)) {
        compileExpr(u->operand.get());
        if (u->op == '-')      emitOp(Opcode::OP_NEG);
        else if (u->op == '!') emitOp(Opcode::OP_NOT);
        else throw CompileError(std::string("Unknown unary op '") + u->op + "'");

    } else if (auto* bin = dynamic_cast<const ast::BinaryExpr*>(e)) {
        compileExpr(bin->left.get());
        compileExpr(bin->right.get());
        if      (bin->op == "+")  emitOp(Opcode::OP_ADD);
        else if (bin->op == "-")  emitOp(Opcode::OP_SUB);
        else if (bin->op == "*")  emitOp(Opcode::OP_MUL);
        else if (bin->op == "/")  emitOp(Opcode::OP_DIV);
        else if (bin->op == "==") emitOp(Opcode::OP_EQ);
        else if (bin->op == "<")  emitOp(Opcode::OP_LT);
        else throw CompileError("Unknown binary op '" + bin->op + "'");

    } else {
        throw CompileError("Unknown expression type");
    }
}

// ─── Disassembler ─────────────────────────────────────────────────────────────
void Compiler::disassemble(const CompileResult& result, std::ostream& out) {
    const auto& code     = result.code;
    const auto& varNames = result.varNames;

    out << "=== Bytecode disassembly (" << code.size() << " bytes) ===\n";
    size_t i = 0;
    while (i < code.size()) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%04zu: ", i);
        out << buf;

        Opcode op = static_cast<Opcode>(code[i++]);
        switch (op) {
            case Opcode::OP_CONST_I32: {
                int32_t val = readI32(code, i); i += 4;
                snprintf(buf, sizeof(buf), "OP_CONST_I32  %d\n", val);
                out << buf;
                break;
            }
            case Opcode::OP_GET_VAR: {
                uint32_t idx = readU32(code, i); i += 4;
                std::string name = (idx < varNames.size()) ? varNames[idx] : "?";
                out << "OP_GET_VAR    " << idx << " (\"" << name << "\")\n";
                break;
            }
            case Opcode::OP_SET_VAR: {
                uint32_t idx = readU32(code, i); i += 4;
                std::string name = (idx < varNames.size()) ? varNames[idx] : "?";
                out << "OP_SET_VAR    " << idx << " (\"" << name << "\")\n";
                break;
            }
            case Opcode::OP_JUMP: {
                int32_t offset = readI32(code, i); i += 4;
                snprintf(buf, sizeof(buf), "OP_JUMP       %+d  (-> %04zu)\n",
                         offset, i + static_cast<size_t>(offset));
                out << buf;
                break;
            }
            case Opcode::OP_JUMP_IF_FALSE: {
                int32_t offset = readI32(code, i); i += 4;
                snprintf(buf, sizeof(buf), "OP_JUMP_IF_FALSE  %+d  (-> %04zu)\n",
                         offset, i + static_cast<size_t>(offset));
                out << buf;
                break;
            }
            default:
                out << opcodeName(op) << "\n";
                break;
        }
    }
    out << "=== end disassembly ===\n";
}

} // namespace cvm
