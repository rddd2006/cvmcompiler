#pragma once
#include "cvm/lexer/lexer.hpp"
#include "cvm/ast/ast.hpp"
#include <stdexcept>

namespace cvm {

// ─── ParseError ───────────────────────────────────────────────────────────────
class ParseError : public std::runtime_error {
public:
    explicit ParseError(const std::string& msg) : std::runtime_error(msg) {}
};

// ─── Parser ───────────────────────────────────────────────────────────────────
class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    ast::Program parseProgram();

private:
    std::vector<Token> tokens_;
    size_t             pos_;

    // ── Token helpers ────────────────────────────────────────────────────────
    const Token& current() const;
    const Token& peekAhead(int offset = 1) const;
    bool         check(TokenType type) const;
    bool         checkAny(std::initializer_list<TokenType> types) const;
    Token        consume();
    Token        expect(TokenType type);
    bool         match(TokenType type);

    ParseError error(const std::string& msg) const;

    // ── Statement parsing ────────────────────────────────────────────────────
    ast::StmtPtr                    parseStmt();
    ast::StmtPtr                    parseLetStmt();
    ast::StmtPtr                    parsePrintStmt();
    ast::StmtPtr                    parseIfStmt();
    ast::StmtPtr                    parseWhileStmt();
    ast::StmtPtr                    parseExprStmt();
    std::unique_ptr<ast::BlockStmt> parseBlock();

    // ── Expression parsing (precedence climbing) ─────────────────────────────
    ast::ExprPtr parseExpr();
    ast::ExprPtr parseEquality();
    ast::ExprPtr parseComparison();
    ast::ExprPtr parseTerm();
    ast::ExprPtr parseFactor();
    ast::ExprPtr parseUnary();
    ast::ExprPtr parsePrimary();
};

} // namespace cvm
