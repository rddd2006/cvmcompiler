#include "cvm/ast/ast.hpp"
#include <iostream>
#include <string>

namespace cvm {
namespace ast {

static std::string indent(int depth) {
    return std::string(depth * 2, ' ');
}

// ─── Expression dump ─────────────────────────────────────────────────────────
void dumpExpr(const Expr* e, int depth) {
    if (!e) { std::cout << indent(depth) << "<null>\n"; return; }

    if (auto* n = dynamic_cast<const NumberExpr*>(e)) {
        std::cout << indent(depth) << "NumberExpr(" << n->value
                  << ") @" << n->line << ":" << n->col << "\n";
    } else if (auto* b = dynamic_cast<const BoolExpr*>(e)) {
        std::cout << indent(depth) << "BoolExpr(" << (b->value ? "true" : "false")
                  << ") @" << b->line << ":" << b->col << "\n";
    } else if (auto* id = dynamic_cast<const IdentExpr*>(e)) {
        std::cout << indent(depth) << "IdentExpr(\"" << id->name << "\")"
                  << " @" << id->line << ":" << id->col << "\n";
    } else if (dynamic_cast<const InputExpr*>(e)) {
        std::cout << indent(depth) << "InputExpr()\n";
    } else if (auto* u = dynamic_cast<const UnaryExpr*>(e)) {
        std::cout << indent(depth) << "UnaryExpr('" << u->op << "')"
                  << " @" << u->line << ":" << u->col << "\n";
        dumpExpr(u->operand.get(), depth + 1);
    } else if (auto* bin = dynamic_cast<const BinaryExpr*>(e)) {
        std::cout << indent(depth) << "BinaryExpr(\"" << bin->op << "\")"
                  << " @" << bin->line << ":" << bin->col << "\n";
        dumpExpr(bin->left.get(),  depth + 1);
        dumpExpr(bin->right.get(), depth + 1);
    } else {
        std::cout << indent(depth) << "<unknown expr>\n";
    }
}

// ─── Statement dump ───────────────────────────────────────────────────────────
void dumpStmt(const Stmt* s, int depth) {
    if (!s) { std::cout << indent(depth) << "<null stmt>\n"; return; }

    if (auto* ls = dynamic_cast<const LetStmt*>(s)) {
        std::cout << indent(depth) << "LetStmt(\"" << ls->name << "\")"
                  << " @" << ls->line << ":" << ls->col << "\n";
        dumpExpr(ls->value.get(), depth + 1);
    } else if (auto* ps = dynamic_cast<const PrintStmt*>(s)) {
        std::cout << indent(depth) << "PrintStmt @" << ps->line << ":" << ps->col << "\n";
        dumpExpr(ps->expr.get(), depth + 1);
    } else if (auto* es = dynamic_cast<const ExprStmt*>(s)) {
        std::cout << indent(depth) << "ExprStmt @" << es->line << ":" << es->col << "\n";
        dumpExpr(es->expr.get(), depth + 1);
    } else if (auto* blk = dynamic_cast<const BlockStmt*>(s)) {
        std::cout << indent(depth) << "BlockStmt (" << blk->stmts.size() << " stmts)\n";
        for (auto& st : blk->stmts) dumpStmt(st.get(), depth + 1);
    } else if (auto* ifs = dynamic_cast<const IfStmt*>(s)) {
        std::cout << indent(depth) << "IfStmt @" << ifs->line << ":" << ifs->col << "\n";
        std::cout << indent(depth + 1) << "[condition]\n";
        dumpExpr(ifs->condition.get(), depth + 2);
        std::cout << indent(depth + 1) << "[then]\n";
        dumpStmt(ifs->thenBlock.get(), depth + 2);
        if (ifs->elseBlock) {
            std::cout << indent(depth + 1) << "[else]\n";
            dumpStmt(ifs->elseBlock.get(), depth + 2);
        }
    } else if (auto* ws = dynamic_cast<const WhileStmt*>(s)) {
        std::cout << indent(depth) << "WhileStmt @" << ws->line << ":" << ws->col << "\n";
        std::cout << indent(depth + 1) << "[condition]\n";
        dumpExpr(ws->condition.get(), depth + 2);
        std::cout << indent(depth + 1) << "[body]\n";
        dumpStmt(ws->body.get(), depth + 2);
    } else {
        std::cout << indent(depth) << "<unknown stmt>\n";
    }
}

// ─── Program dump ─────────────────────────────────────────────────────────────
void dumpProgram(const Program& p) {
    std::cout << "=== AST (" << p.stmts.size() << " top-level statements) ===\n";
    for (auto& s : p.stmts) dumpStmt(s.get(), 0);
    std::cout << "=== end AST ===\n";
}

} // namespace ast
} // namespace cvm
