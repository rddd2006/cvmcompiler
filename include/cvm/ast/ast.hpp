#pragma once
#include <string>
#include <vector>
#include <memory>

namespace cvm {
namespace ast {

// ─── Forward declarations ─────────────────────────────────────────────────────
struct Expr;
struct Stmt;
using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

// ─── Expression base ─────────────────────────────────────────────────────────
struct Expr {
    virtual ~Expr() = default;
    int line{0}, col{0};
};

// ─── Statement base ───────────────────────────────────────────────────────────
struct Stmt {
    virtual ~Stmt() = default;
    int line{0}, col{0};
};

// ═════════════════════════════════════════════════════════════════════════════
// Expression nodes
// ═════════════════════════════════════════════════════════════════════════════

struct NumberExpr : Expr {
    int value;
    NumberExpr(int v, int l, int c) { value = v; line = l; col = c; }
};

struct BoolExpr : Expr {
    bool value;
    BoolExpr(bool v, int l, int c) { value = v; line = l; col = c; }
};

struct IdentExpr : Expr {
    std::string name;
    IdentExpr(std::string n, int l, int c) { name = std::move(n); line = l; col = c; }
};

struct InputExpr : Expr {
    InputExpr(int l, int c) { line = l; col = c; }
};

/// Unary expression: op ∈ {'-', '!'}
struct UnaryExpr : Expr {
    char    op;
    ExprPtr operand;
    UnaryExpr(char o, ExprPtr e, int l, int c)
        : op(o), operand(std::move(e)) { line = l; col = c; }
};

/// Binary expression: op ∈ {"+","-","*","/","==","<"}
struct BinaryExpr : Expr {
    std::string op;
    ExprPtr     left;
    ExprPtr     right;
    BinaryExpr(std::string o, ExprPtr l, ExprPtr r, int ln, int cn)
        : op(std::move(o)), left(std::move(l)), right(std::move(r)) { line = ln; col = cn; }
};

// ═════════════════════════════════════════════════════════════════════════════
// Statement nodes
// ═════════════════════════════════════════════════════════════════════════════

struct LetStmt : Stmt {
    std::string name;
    ExprPtr     value;
    LetStmt(std::string n, ExprPtr v, int l, int c)
        : name(std::move(n)), value(std::move(v)) { line = l; col = c; }
};

struct ExprStmt : Stmt {
    ExprPtr expr;
    ExprStmt(ExprPtr e, int l, int c) : expr(std::move(e)) { line = l; col = c; }
};

struct PrintStmt : Stmt {
    ExprPtr expr;
    PrintStmt(ExprPtr e, int l, int c) : expr(std::move(e)) { line = l; col = c; }
};

struct BlockStmt : Stmt {
    std::vector<StmtPtr> stmts;
    BlockStmt(int l, int c) { line = l; col = c; }
};

struct IfStmt : Stmt {
    ExprPtr                    condition;
    std::unique_ptr<BlockStmt> thenBlock;
    std::unique_ptr<BlockStmt> elseBlock;  // may be null
    IfStmt(ExprPtr cond,
           std::unique_ptr<BlockStmt> thenB,
           std::unique_ptr<BlockStmt> elseB,
           int l, int c)
        : condition(std::move(cond))
        , thenBlock(std::move(thenB))
        , elseBlock(std::move(elseB)) { line = l; col = c; }
};

struct WhileStmt : Stmt {
    ExprPtr                    condition;
    std::unique_ptr<BlockStmt> body;
    WhileStmt(ExprPtr cond, std::unique_ptr<BlockStmt> b, int l, int c)
        : condition(std::move(cond)), body(std::move(b)) { line = l; col = c; }
};

// ─── Top-level program ────────────────────────────────────────────────────────
struct Program {
    std::vector<StmtPtr> stmts;
};

// ─── AST pretty-printer (used by --debug) ────────────────────────────────────
void dumpExpr(const Expr* e, int depth = 0);
void dumpStmt(const Stmt* s, int depth = 0);
void dumpProgram(const Program& p);

} // namespace ast
} // namespace cvm
