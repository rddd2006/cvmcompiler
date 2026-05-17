#include <gtest/gtest.h>
#include "cvm/lexer/lexer.hpp"

using namespace cvm;

// ─── Helpers ─────────────────────────────────────────────────────────────────
static std::vector<Token> lex(const std::string& src) {
    Lexer l(src);
    return l.tokenize();
}

static TokenType type(const std::vector<Token>& toks, size_t i) {
    return toks[i].type;
}

// ─── Empty / whitespace ───────────────────────────────────────────────────────
TEST(LexerTest, EmptySourceGivesEOF) {
    auto toks = lex("");
    ASSERT_EQ(toks.size(), 1u);
    EXPECT_EQ(toks[0].type, TokenType::EOF_TOKEN);
}

TEST(LexerTest, WhitespaceOnlyGivesEOF) {
    auto toks = lex("   \t\n\r\n  ");
    ASSERT_EQ(toks.size(), 1u);
    EXPECT_EQ(toks[0].type, TokenType::EOF_TOKEN);
}

// ─── Integer literals ─────────────────────────────────────────────────────────
TEST(LexerTest, SingleDigit) {
    auto toks = lex("0");
    ASSERT_GE(toks.size(), 1u);
    EXPECT_EQ(toks[0].type, TokenType::NUMBER);
    EXPECT_EQ(toks[0].lexeme, "0");
}

TEST(LexerTest, MultiDigit) {
    auto toks = lex("12345");
    EXPECT_EQ(toks[0].type, TokenType::NUMBER);
    EXPECT_EQ(toks[0].lexeme, "12345");
}

TEST(LexerTest, MultipleNumbers) {
    auto toks = lex("1 2 3");
    ASSERT_GE(toks.size(), 4u);
    EXPECT_EQ(toks[0].lexeme, "1");
    EXPECT_EQ(toks[1].lexeme, "2");
    EXPECT_EQ(toks[2].lexeme, "3");
    EXPECT_EQ(toks[3].type, TokenType::EOF_TOKEN);
}

// ─── Keywords ─────────────────────────────────────────────────────────────────
TEST(LexerTest, Keywords) {
    auto toks = lex("let print if else while true false input");
    EXPECT_EQ(type(toks, 0), TokenType::LET);
    EXPECT_EQ(type(toks, 1), TokenType::PRINT);
    EXPECT_EQ(type(toks, 2), TokenType::IF);
    EXPECT_EQ(type(toks, 3), TokenType::ELSE);
    EXPECT_EQ(type(toks, 4), TokenType::WHILE);
    EXPECT_EQ(type(toks, 5), TokenType::TRUE);
    EXPECT_EQ(type(toks, 6), TokenType::FALSE);
    EXPECT_EQ(type(toks, 7), TokenType::INPUT);
}

TEST(LexerTest, KeywordsAreCaseSensitive) {
    auto toks = lex("Let LET PRINT While");
    EXPECT_EQ(type(toks, 0), TokenType::IDENT);
    EXPECT_EQ(type(toks, 1), TokenType::IDENT);
    EXPECT_EQ(type(toks, 2), TokenType::IDENT);
    EXPECT_EQ(type(toks, 3), TokenType::IDENT);
}

// ─── Identifiers ──────────────────────────────────────────────────────────────
TEST(LexerTest, SimpleIdent) {
    auto toks = lex("foo");
    EXPECT_EQ(toks[0].type, TokenType::IDENT);
    EXPECT_EQ(toks[0].lexeme, "foo");
}

TEST(LexerTest, IdentWithUnderscore) {
    auto toks = lex("_foo_bar");
    EXPECT_EQ(toks[0].type, TokenType::IDENT);
    EXPECT_EQ(toks[0].lexeme, "_foo_bar");
}

TEST(LexerTest, IdentWithDigits) {
    auto toks = lex("x1 y2z");
    EXPECT_EQ(toks[0].type, TokenType::IDENT);
    EXPECT_EQ(toks[0].lexeme, "x1");
    EXPECT_EQ(toks[1].type, TokenType::IDENT);
    EXPECT_EQ(toks[1].lexeme, "y2z");
}

// ─── Operators ────────────────────────────────────────────────────────────────
TEST(LexerTest, ArithmeticOperators) {
    auto toks = lex("+ - * /");
    EXPECT_EQ(type(toks, 0), TokenType::PLUS);
    EXPECT_EQ(type(toks, 1), TokenType::MINUS);
    EXPECT_EQ(type(toks, 2), TokenType::STAR);
    EXPECT_EQ(type(toks, 3), TokenType::SLASH);
}

TEST(LexerTest, EqualityOperator) {
    auto toks = lex("==");
    EXPECT_EQ(toks[0].type, TokenType::EQ_EQ);
    EXPECT_EQ(toks[0].lexeme, "==");
}

TEST(LexerTest, AssignmentVsEquality) {
    auto toks = lex("= ==");
    EXPECT_EQ(type(toks, 0), TokenType::EQ);
    EXPECT_EQ(type(toks, 1), TokenType::EQ_EQ);
}

TEST(LexerTest, LessAndBang) {
    auto toks = lex("< !");
    EXPECT_EQ(type(toks, 0), TokenType::LESS);
    EXPECT_EQ(type(toks, 1), TokenType::BANG);
}

// ─── Punctuation ──────────────────────────────────────────────────────────────
TEST(LexerTest, Punctuation) {
    auto toks = lex("( ) { } ;");
    EXPECT_EQ(type(toks, 0), TokenType::LPAREN);
    EXPECT_EQ(type(toks, 1), TokenType::RPAREN);
    EXPECT_EQ(type(toks, 2), TokenType::LBRACE);
    EXPECT_EQ(type(toks, 3), TokenType::RBRACE);
    EXPECT_EQ(type(toks, 4), TokenType::SEMICOLON);
}

// ─── Line / column tracking ───────────────────────────────────────────────────
TEST(LexerTest, LineTracking) {
    auto toks = lex("a\nb\nc");
    EXPECT_EQ(toks[0].line, 1);
    EXPECT_EQ(toks[1].line, 2);
    EXPECT_EQ(toks[2].line, 3);
}

TEST(LexerTest, ColTracking) {
    auto toks = lex("abc def");
    EXPECT_EQ(toks[0].col, 1);
    EXPECT_EQ(toks[1].col, 5);
}

TEST(LexerTest, LineAndColAfterNewlines) {
    auto toks = lex("x\n  y");
    EXPECT_EQ(toks[0].line, 1); EXPECT_EQ(toks[0].col, 1);
    EXPECT_EQ(toks[1].line, 2); EXPECT_EQ(toks[1].col, 3);
}

// ─── Full statement lexing ────────────────────────────────────────────────────
TEST(LexerTest, LetStatement) {
    auto toks = lex("let x = 42;");
    EXPECT_EQ(type(toks, 0), TokenType::LET);
    EXPECT_EQ(type(toks, 1), TokenType::IDENT);   EXPECT_EQ(toks[1].lexeme, "x");
    EXPECT_EQ(type(toks, 2), TokenType::EQ);
    EXPECT_EQ(type(toks, 3), TokenType::NUMBER);  EXPECT_EQ(toks[3].lexeme, "42");
    EXPECT_EQ(type(toks, 4), TokenType::SEMICOLON);
    EXPECT_EQ(type(toks, 5), TokenType::EOF_TOKEN);
}

TEST(LexerTest, IfStatement) {
    auto toks = lex("if (x < 10) { }");
    EXPECT_EQ(type(toks, 0), TokenType::IF);
    EXPECT_EQ(type(toks, 1), TokenType::LPAREN);
    EXPECT_EQ(type(toks, 2), TokenType::IDENT);
    EXPECT_EQ(type(toks, 3), TokenType::LESS);
    EXPECT_EQ(type(toks, 4), TokenType::NUMBER);
    EXPECT_EQ(type(toks, 5), TokenType::RPAREN);
    EXPECT_EQ(type(toks, 6), TokenType::LBRACE);
    EXPECT_EQ(type(toks, 7), TokenType::RBRACE);
}

TEST(LexerTest, BoolLiterals) {
    auto toks = lex("true false");
    EXPECT_EQ(type(toks, 0), TokenType::TRUE);
    EXPECT_EQ(type(toks, 1), TokenType::FALSE);
}

// ─── Error cases ──────────────────────────────────────────────────────────────
TEST(LexerTest, UnknownCharThrows) {
    EXPECT_THROW(lex("@"), LexerError);
    EXPECT_THROW(lex("#"), LexerError);
    EXPECT_THROW(lex("$"), LexerError);
    EXPECT_THROW(lex("%"), LexerError);
    EXPECT_THROW(lex("^"), LexerError);
    EXPECT_THROW(lex("&"), LexerError);
}

TEST(LexerTest, ErrorMessageContainsLineCol) {
    try {
        lex("x = @");
        FAIL() << "Expected LexerError";
    } catch (const LexerError& e) {
        std::string msg = e.what();
        EXPECT_NE(msg.find("line"), std::string::npos);
        EXPECT_NE(msg.find("col"),  std::string::npos);
    }
}

// ─── Input keyword followed by parens ─────────────────────────────────────────
TEST(LexerTest, InputKeyword) {
    auto toks = lex("input()");
    EXPECT_EQ(type(toks, 0), TokenType::INPUT);
    EXPECT_EQ(type(toks, 1), TokenType::LPAREN);
    EXPECT_EQ(type(toks, 2), TokenType::RPAREN);
}
