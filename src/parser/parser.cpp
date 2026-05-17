#include "cvm/parser/parser.hpp"
#include <sstream>

namespace cvm {

Parser::Parser(std::vector<Token> tokens)
    : tokens_(std::move(tokens)), pos_(0) {}

// ─── Token helpers ────────────────────────────────────────────────────────────
const Token& Parser::current() const {
    return tokens_[pos_];
}

const Token& Parser::peekAhead(int offset) const {
    size_t idx = pos_ + offset;
    if (idx >= tokens_.size()) return tokens_.back(); // EOF
    return tokens_[idx];
}

bool Parser::check(TokenType type) const {
    return current().type == type;
}

bool Parser::checkAny(std::initializer_list<TokenType> types) const {
    for (auto t : types) if (check(t)) return true;
    return false;
}

Token Parser::consume() {
    Token t = tokens_[pos_];
    if (pos_ < tokens_.size() - 1) ++pos_;
    return t;
}

Token Parser::expect(TokenType type) {
    if (!check(type)) {
        throw error("Expected '" + tokenTypeName(type) +
                    "' but got '" + current().lexeme + "'");
    }
    return consume();
}

bool Parser::match(TokenType type) {
    if (check(type)) { consume(); return true; }
    return false;
}

ParseError Parser::error(const std::string& msg) const {
    const auto& tok = current();
    return ParseError("Parse error at line " + std::to_string(tok.line) +
                      ", col " + std::to_string(tok.col) +
                      ": " + msg);
}

// ─── Program ──────────────────────────────────────────────────────────────────
ast::Program Parser::parseProgram() {
    ast::Program prog;
    while (!check(TokenType::EOF_TOKEN)) {
        prog.stmts.push_back(parseStmt());
    }
    return prog;
}

// ─── Statements ───────────────────────────────────────────────────────────────
ast::StmtPtr Parser::parseStmt() {
    if (check(TokenType::LET))   return parseLetStmt();
    if (check(TokenType::PRINT)) return parsePrintStmt();
    if (check(TokenType::IF))    return parseIfStmt();
    if (check(TokenType::WHILE)) return parseWhileStmt();
    return parseExprStmt();
}

ast::StmtPtr Parser::parseLetStmt() {
    int l = current().line, c = current().col;
    expect(TokenType::LET);
    Token nameToken = expect(TokenType::IDENT);
    expect(TokenType::EQ);
    auto value = parseExpr();
    expect(TokenType::SEMICOLON);
    return std::make_unique<ast::LetStmt>(nameToken.lexeme, std::move(value), l, c);
}

ast::StmtPtr Parser::parsePrintStmt() {
    int l = current().line, c = current().col;
    expect(TokenType::PRINT);
    expect(TokenType::LPAREN);
    auto expr = parseExpr();
    expect(TokenType::RPAREN);
    expect(TokenType::SEMICOLON);
    return std::make_unique<ast::PrintStmt>(std::move(expr), l, c);
}

ast::StmtPtr Parser::parseIfStmt() {
    int l = current().line, c = current().col;
    expect(TokenType::IF);
    expect(TokenType::LPAREN);
    auto cond = parseExpr();
    expect(TokenType::RPAREN);
    auto thenBlock = parseBlock();

    std::unique_ptr<ast::BlockStmt> elseBlock;
    if (match(TokenType::ELSE)) {
        elseBlock = parseBlock();
    }

    return std::make_unique<ast::IfStmt>(
        std::move(cond), std::move(thenBlock), std::move(elseBlock), l, c);
}

ast::StmtPtr Parser::parseWhileStmt() {
    int l = current().line, c = current().col;
    expect(TokenType::WHILE);
    expect(TokenType::LPAREN);
    auto cond = parseExpr();
    expect(TokenType::RPAREN);
    auto body = parseBlock();
    return std::make_unique<ast::WhileStmt>(std::move(cond), std::move(body), l, c);
}

ast::StmtPtr Parser::parseExprStmt() {
    int l = current().line, c = current().col;
    auto expr = parseExpr();
    expect(TokenType::SEMICOLON);
    return std::make_unique<ast::ExprStmt>(std::move(expr), l, c);
}

std::unique_ptr<ast::BlockStmt> Parser::parseBlock() {
    int l = current().line, c = current().col;
    expect(TokenType::LBRACE);
    auto block = std::make_unique<ast::BlockStmt>(l, c);
    while (!check(TokenType::RBRACE) && !check(TokenType::EOF_TOKEN)) {
        block->stmts.push_back(parseStmt());
    }
    expect(TokenType::RBRACE);
    return block;
}

// ─── Expressions (precedence: low → high) ────────────────────────────────────
//
//  parseExpr       → parseEquality
//  parseEquality   → parseComparison  ( "==" parseComparison )*
//  parseComparison → parseTerm        ( "<"  parseTerm        )*
//  parseTerm       → parseFactor      ( ("+" | "-") parseFactor )*
//  parseFactor     → parseUnary       ( ("*" | "/") parseUnary  )*
//  parseUnary      → ("-" | "!") parseUnary  |  parsePrimary
//  parsePrimary    → NUMBER | true | false | IDENT | input() | "(" parseExpr ")"

ast::ExprPtr Parser::parseExpr() { return parseEquality(); }

ast::ExprPtr Parser::parseEquality() {
    auto left = parseComparison();
    while (check(TokenType::EQ_EQ)) {
        int l = current().line, c = current().col;
        consume();
        auto right = parseComparison();
        left = std::make_unique<ast::BinaryExpr>("==", std::move(left), std::move(right), l, c);
    }
    return left;
}

ast::ExprPtr Parser::parseComparison() {
    auto left = parseTerm();
    while (check(TokenType::LESS)) {
        int l = current().line, c = current().col;
        consume();
        auto right = parseTerm();
        left = std::make_unique<ast::BinaryExpr>("<", std::move(left), std::move(right), l, c);
    }
    return left;
}

ast::ExprPtr Parser::parseTerm() {
    auto left = parseFactor();
    while (checkAny({TokenType::PLUS, TokenType::MINUS})) {
        int l = current().line, c = current().col;
        std::string op = consume().lexeme;
        auto right = parseFactor();
        left = std::make_unique<ast::BinaryExpr>(op, std::move(left), std::move(right), l, c);
    }
    return left;
}

ast::ExprPtr Parser::parseFactor() {
    auto left = parseUnary();
    while (checkAny({TokenType::STAR, TokenType::SLASH})) {
        int l = current().line, c = current().col;
        std::string op = consume().lexeme;
        auto right = parseUnary();
        left = std::make_unique<ast::BinaryExpr>(op, std::move(left), std::move(right), l, c);
    }
    return left;
}

ast::ExprPtr Parser::parseUnary() {
    if (checkAny({TokenType::MINUS, TokenType::BANG})) {
        int l = current().line, c = current().col;
        char op = consume().lexeme[0];
        auto operand = parseUnary();
        return std::make_unique<ast::UnaryExpr>(op, std::move(operand), l, c);
    }
    return parsePrimary();
}

ast::ExprPtr Parser::parsePrimary() {
    int l = current().line, c = current().col;

    if (check(TokenType::NUMBER)) {
        int val = std::stoi(consume().lexeme);
        return std::make_unique<ast::NumberExpr>(val, l, c);
    }
    if (check(TokenType::TRUE)) {
        consume();
        return std::make_unique<ast::BoolExpr>(true, l, c);
    }
    if (check(TokenType::FALSE)) {
        consume();
        return std::make_unique<ast::BoolExpr>(false, l, c);
    }
    if (check(TokenType::INPUT)) {
        consume();
        expect(TokenType::LPAREN);
        expect(TokenType::RPAREN);
        return std::make_unique<ast::InputExpr>(l, c);
    }
    if (check(TokenType::IDENT)) {
        std::string name = consume().lexeme;
        return std::make_unique<ast::IdentExpr>(name, l, c);
    }
    if (check(TokenType::LPAREN)) {
        consume();
        auto expr = parseExpr();
        expect(TokenType::RPAREN);
        return expr;
    }
    throw error("Unexpected token '" + current().lexeme + "'");
}

} // namespace cvm
