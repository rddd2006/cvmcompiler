#include "cvm/lexer/lexer.hpp"
#include <cctype>
#include <unordered_map>

namespace cvm {

// ─── Keyword table ────────────────────────────────────────────────────────────
static const std::unordered_map<std::string, TokenType> kKeywords = {
    {"let",   TokenType::LET},
    {"print", TokenType::PRINT},
    {"if",    TokenType::IF},
    {"else",  TokenType::ELSE},
    {"while", TokenType::WHILE},
    {"true",  TokenType::TRUE},
    {"false", TokenType::FALSE},
    {"input", TokenType::INPUT},
};

// ─── Lexer ────────────────────────────────────────────────────────────────────
Lexer::Lexer(std::string source)
    : source_(std::move(source)), pos_(0), line_(1), col_(1) {}

char Lexer::current() const {
    return (pos_ < source_.size()) ? source_[pos_] : '\0';
}

char Lexer::peekAhead(int offset) const {
    size_t p = pos_ + offset;
    return (p < source_.size()) ? source_[p] : '\0';
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') { ++line_; col_ = 1; }
    else            { ++col_; }
    return c;
}

bool Lexer::isAtEnd() const {
    return pos_ >= source_.size();
}

void Lexer::skipWhitespace() {
    while (!isAtEnd() && std::isspace(static_cast<unsigned char>(current())))
        advance();
}

Token Lexer::makeSimple(TokenType type, const std::string& lexeme, int l, int c) const {
    return Token{type, lexeme, l, c};
}

Token Lexer::readNumber() {
    int startLine = line_, startCol = col_;
    std::string num;
    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(current())))
        num += advance();
    return Token{TokenType::NUMBER, num, startLine, startCol};
}

Token Lexer::readIdentOrKeyword() {
    int startLine = line_, startCol = col_;
    std::string ident;
    while (!isAtEnd() &&
           (std::isalnum(static_cast<unsigned char>(current())) || current() == '_'))
        ident += advance();

    auto it = kKeywords.find(ident);
    TokenType type = (it != kKeywords.end()) ? it->second : TokenType::IDENT;
    return Token{type, ident, startLine, startCol};
}

Token Lexer::nextToken() {
    skipWhitespace();
    if (isAtEnd())
        return Token{TokenType::EOF_TOKEN, "", line_, col_};

    int startLine = line_, startCol = col_;
    char c = current();

    if (std::isdigit(static_cast<unsigned char>(c))) return readNumber();
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') return readIdentOrKeyword();

    advance(); // consume the character

    switch (c) {
        case '+': return makeSimple(TokenType::PLUS,      "+", startLine, startCol);
        case '-': return makeSimple(TokenType::MINUS,     "-", startLine, startCol);
        case '*': return makeSimple(TokenType::STAR,      "*", startLine, startCol);
        case '/': return makeSimple(TokenType::SLASH,     "/", startLine, startCol);
        case '<': return makeSimple(TokenType::LESS,      "<", startLine, startCol);
        case '!': return makeSimple(TokenType::BANG,      "!", startLine, startCol);
        case '(': return makeSimple(TokenType::LPAREN,    "(", startLine, startCol);
        case ')': return makeSimple(TokenType::RPAREN,    ")", startLine, startCol);
        case '{': return makeSimple(TokenType::LBRACE,    "{", startLine, startCol);
        case '}': return makeSimple(TokenType::RBRACE,    "}", startLine, startCol);
        case ';': return makeSimple(TokenType::SEMICOLON, ";", startLine, startCol);
        case '=':
            if (current() == '=') {
                advance();
                return makeSimple(TokenType::EQ_EQ, "==", startLine, startCol);
            }
            return makeSimple(TokenType::EQ, "=", startLine, startCol);
        default:
            throw LexerError(
                std::string("Unexpected character '") + c +
                "' at line " + std::to_string(startLine) +
                ", col "     + std::to_string(startCol));
    }
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        Token t = nextToken();
        tokens.push_back(t);
        if (t.type == TokenType::EOF_TOKEN) break;
    }
    return tokens;
}

} // namespace cvm
