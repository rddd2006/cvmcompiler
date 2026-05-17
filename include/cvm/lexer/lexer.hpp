#pragma once
#include <string>
#include <vector>
#include <stdexcept>

namespace cvm {

// ─── Token types ──────────────────────────────────────────────────────────────
enum class TokenType {
    // Literals
    NUMBER, TRUE, FALSE,
    // Identifier
    IDENT,
    // Keywords
    LET, PRINT, IF, ELSE, WHILE, INPUT,
    // Operators
    PLUS,       // +
    MINUS,      // -
    STAR,       // *
    SLASH,      // /
    EQ_EQ,      // ==
    LESS,       // <
    BANG,       // !
    EQ,         // =  (assignment)
    // Punctuation
    LPAREN, RPAREN, LBRACE, RBRACE, SEMICOLON,
    // End of file
    EOF_TOKEN
};

inline std::string tokenTypeName(TokenType t) {
    switch (t) {
        case TokenType::NUMBER:    return "NUMBER";
        case TokenType::TRUE:      return "true";
        case TokenType::FALSE:     return "false";
        case TokenType::IDENT:     return "IDENT";
        case TokenType::LET:       return "let";
        case TokenType::PRINT:     return "print";
        case TokenType::IF:        return "if";
        case TokenType::ELSE:      return "else";
        case TokenType::WHILE:     return "while";
        case TokenType::INPUT:     return "input";
        case TokenType::PLUS:      return "+";
        case TokenType::MINUS:     return "-";
        case TokenType::STAR:      return "*";
        case TokenType::SLASH:     return "/";
        case TokenType::EQ_EQ:     return "==";
        case TokenType::LESS:      return "<";
        case TokenType::BANG:      return "!";
        case TokenType::EQ:        return "=";
        case TokenType::LPAREN:    return "(";
        case TokenType::RPAREN:    return ")";
        case TokenType::LBRACE:    return "{";
        case TokenType::RBRACE:    return "}";
        case TokenType::SEMICOLON: return ";";
        case TokenType::EOF_TOKEN: return "<EOF>";
        default:                   return "?";
    }
}

// ─── Token ────────────────────────────────────────────────────────────────────
struct Token {
    TokenType   type;
    std::string lexeme;
    int         line;
    int         col;
};

// ─── LexerError ───────────────────────────────────────────────────────────────
class LexerError : public std::runtime_error {
public:
    explicit LexerError(const std::string& msg) : std::runtime_error(msg) {}
};

// ─── Lexer ────────────────────────────────────────────────────────────────────
class Lexer {
public:
    explicit Lexer(std::string source);

    /// Tokenize the entire source and return all tokens (including EOF).
    std::vector<Token> tokenize();

private:
    std::string source_;
    size_t      pos_;
    int         line_;
    int         col_;

    char   current() const;
    char   peekAhead(int offset = 1) const;
    char   advance();
    bool   isAtEnd() const;
    void   skipWhitespace();
    Token  readNumber();
    Token  readIdentOrKeyword();
    Token  nextToken();
    Token  makeSimple(TokenType type, const std::string& lexeme, int line, int col) const;
};

} // namespace cvm
