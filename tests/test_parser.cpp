#include <gtest/gtest.h>
#include "cvm/lexer/lexer.hpp"
#include "cvm/parser/parser.hpp"
#include "cvm/ast/ast.hpp"

using namespace cvm;
using namespace cvm::ast;

// ─── Helper: parse source to Program ─────────────────────────────────────────
static Program parse(const std::string& src) {
    Lexer lexer(src);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    return parser.parseProgram();
}

// ─── Helper: cast or fail ─────────────────────────────────────────────────────
template<typename T>
static T* as(Stmt* s) {
    auto* p = dynamic_cast<T*>(s);
    EXPECT_NE(p, nullptr) << "Expected " << typeid(T).name();
    return p;
}

template<typename T>
static T* as(Expr* e) {
    auto* p = dynamic_cast<T*>(e);
    EXPECT_NE(p, nullptr) << "Expected " << typeid(T).name();
    return p;
}

// ─── Literal expressions ──────────────────────────────────────────────────────
TEST(ParserTest, NumberLiteral) {
    auto prog = parse("42;");
    ASSERT_EQ(prog.stmts.size(), 1u);
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    ASSERT_NE(es, nullptr);
    auto* n = as<NumberExpr>(es->expr.get());
    ASSERT_NE(n, nullptr);
    EXPECT_EQ(n->value, 42);
}

TEST(ParserTest, TrueLiteral) {
    auto prog = parse("true;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* b = as<BoolExpr>(es->expr.get());
    ASSERT_NE(b, nullptr);
    EXPECT_EQ(b->value, true);
}

TEST(ParserTest, FalseLiteral) {
    auto prog = parse("false;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* b = as<BoolExpr>(es->expr.get());
    ASSERT_NE(b, nullptr);
    EXPECT_EQ(b->value, false);
}

TEST(ParserTest, IdentExpr) {
    auto prog = parse("myVar;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* id = as<IdentExpr>(es->expr.get());
    ASSERT_NE(id, nullptr);
    EXPECT_EQ(id->name, "myVar");
}

TEST(ParserTest, InputExpr) {
    auto prog = parse("input();");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* inp = dynamic_cast<InputExpr*>(es->expr.get());
    EXPECT_NE(inp, nullptr);
}

// ─── Unary expressions ────────────────────────────────────────────────────────
TEST(ParserTest, UnaryMinus) {
    auto prog = parse("-5;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* u = as<UnaryExpr>(es->expr.get());
    ASSERT_NE(u, nullptr);
    EXPECT_EQ(u->op, '-');
    auto* n = as<NumberExpr>(u->operand.get());
    ASSERT_NE(n, nullptr);
    EXPECT_EQ(n->value, 5);
}

TEST(ParserTest, UnaryNot) {
    auto prog = parse("!true;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* u = as<UnaryExpr>(es->expr.get());
    ASSERT_NE(u, nullptr);
    EXPECT_EQ(u->op, '!');
    auto* b = as<BoolExpr>(u->operand.get());
    ASSERT_NE(b, nullptr);
    EXPECT_EQ(b->value, true);
}

TEST(ParserTest, DoubleUnary) {
    // --5  → UnaryMinus(UnaryMinus(5))
    auto prog = parse("--5;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* u1 = as<UnaryExpr>(es->expr.get());
    ASSERT_NE(u1, nullptr);
    EXPECT_EQ(u1->op, '-');
    auto* u2 = as<UnaryExpr>(u1->operand.get());
    ASSERT_NE(u2, nullptr);
    EXPECT_EQ(u2->op, '-');
}

// ─── Binary expressions ───────────────────────────────────────────────────────
TEST(ParserTest, AddTwoNumbers) {
    auto prog = parse("1 + 2;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* bin = as<BinaryExpr>(es->expr.get());
    ASSERT_NE(bin, nullptr);
    EXPECT_EQ(bin->op, "+");
    EXPECT_EQ(as<NumberExpr>(bin->left.get())->value,  1);
    EXPECT_EQ(as<NumberExpr>(bin->right.get())->value, 2);
}

TEST(ParserTest, AllBinaryOps) {
    for (auto op : {"+", "-", "*", "/", "<", "=="}) {
        std::string src = std::string("1 ") + op + " 2;";
        auto prog = parse(src);
        auto* es = as<ExprStmt>(prog.stmts[0].get());
        auto* bin = as<BinaryExpr>(es->expr.get());
        ASSERT_NE(bin, nullptr) << "op=" << op;
        EXPECT_EQ(bin->op, op) << "op=" << op;
    }
}

// ─── Precedence tests ─────────────────────────────────────────────────────────
// 1 + 2 * 3  →  BinaryExpr("+", 1, BinaryExpr("*", 2, 3))
TEST(ParserTest, MulBeforeAdd) {
    auto prog = parse("1 + 2 * 3;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* add = as<BinaryExpr>(es->expr.get());
    ASSERT_NE(add, nullptr);
    EXPECT_EQ(add->op, "+");
    EXPECT_EQ(as<NumberExpr>(add->left.get())->value, 1);
    auto* mul = as<BinaryExpr>(add->right.get());
    ASSERT_NE(mul, nullptr);
    EXPECT_EQ(mul->op, "*");
    EXPECT_EQ(as<NumberExpr>(mul->left.get())->value,  2);
    EXPECT_EQ(as<NumberExpr>(mul->right.get())->value, 3);
}

// (1 + 2) * 3  →  BinaryExpr("*", BinaryExpr("+", 1, 2), 3)
TEST(ParserTest, ParenGrouping) {
    auto prog = parse("(1 + 2) * 3;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* mul = as<BinaryExpr>(es->expr.get());
    ASSERT_NE(mul, nullptr);
    EXPECT_EQ(mul->op, "*");
    auto* add = as<BinaryExpr>(mul->left.get());
    ASSERT_NE(add, nullptr);
    EXPECT_EQ(add->op, "+");
    EXPECT_EQ(as<NumberExpr>(mul->right.get())->value, 3);
}

// -1 + 2  →  BinaryExpr("+", UnaryMinus(1), 2)
TEST(ParserTest, UnaryMinusThenAdd) {
    auto prog = parse("-1 + 2;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* add = as<BinaryExpr>(es->expr.get());
    ASSERT_NE(add, nullptr);
    EXPECT_EQ(add->op, "+");
    auto* neg = as<UnaryExpr>(add->left.get());
    ASSERT_NE(neg, nullptr);
    EXPECT_EQ(neg->op, '-');
}

// 1 + 2 == 3  →  BinaryExpr("==", BinaryExpr("+",1,2), 3)
TEST(ParserTest, AddBeforeEq) {
    auto prog = parse("1 + 2 == 3;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* eq = as<BinaryExpr>(es->expr.get());
    ASSERT_NE(eq, nullptr);
    EXPECT_EQ(eq->op, "==");
    auto* add = as<BinaryExpr>(eq->left.get());
    ASSERT_NE(add, nullptr);
    EXPECT_EQ(add->op, "+");
}

// 1 < 2 == true  →  BinaryExpr("==", BinaryExpr("<",1,2), true)
TEST(ParserTest, LtBeforeEq) {
    auto prog = parse("1 < 2 == true;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* eq = as<BinaryExpr>(es->expr.get());
    ASSERT_NE(eq, nullptr);
    EXPECT_EQ(eq->op, "==");
    auto* lt = as<BinaryExpr>(eq->left.get());
    ASSERT_NE(lt, nullptr);
    EXPECT_EQ(lt->op, "<");
}

// Left-associativity: 1 - 2 - 3  → BinaryExpr("-", BinaryExpr("-",1,2), 3)
TEST(ParserTest, LeftAssociativeAdd) {
    auto prog = parse("1 - 2 - 3;");
    auto* es = as<ExprStmt>(prog.stmts[0].get());
    auto* outer = as<BinaryExpr>(es->expr.get());
    ASSERT_NE(outer, nullptr);
    EXPECT_EQ(outer->op, "-");
    auto* inner = as<BinaryExpr>(outer->left.get());
    ASSERT_NE(inner, nullptr);
    EXPECT_EQ(inner->op, "-");
    EXPECT_EQ(as<NumberExpr>(inner->left.get())->value,  1);
    EXPECT_EQ(as<NumberExpr>(inner->right.get())->value, 2);
    EXPECT_EQ(as<NumberExpr>(outer->right.get())->value, 3);
}

// ─── Statement parsing ────────────────────────────────────────────────────────
TEST(ParserTest, LetStatement) {
    auto prog = parse("let x = 10;");
    ASSERT_EQ(prog.stmts.size(), 1u);
    auto* ls = as<LetStmt>(prog.stmts[0].get());
    ASSERT_NE(ls, nullptr);
    EXPECT_EQ(ls->name, "x");
    auto* n = as<NumberExpr>(ls->value.get());
    ASSERT_NE(n, nullptr);
    EXPECT_EQ(n->value, 10);
}

TEST(ParserTest, PrintStatement) {
    auto prog = parse("print(42);");
    auto* ps = as<PrintStmt>(prog.stmts[0].get());
    ASSERT_NE(ps, nullptr);
    auto* n = as<NumberExpr>(ps->expr.get());
    ASSERT_NE(n, nullptr);
    EXPECT_EQ(n->value, 42);
}

TEST(ParserTest, IfStatementNoElse) {
    auto prog = parse("if (x) { print(1); }");
    auto* ifs = as<IfStmt>(prog.stmts[0].get());
    ASSERT_NE(ifs, nullptr);
    EXPECT_NE(ifs->thenBlock, nullptr);
    EXPECT_EQ(ifs->elseBlock, nullptr);
    ASSERT_EQ(ifs->thenBlock->stmts.size(), 1u);
}

TEST(ParserTest, IfStatementWithElse) {
    auto prog = parse("if (x) { print(1); } else { print(0); }");
    auto* ifs = as<IfStmt>(prog.stmts[0].get());
    ASSERT_NE(ifs, nullptr);
    EXPECT_NE(ifs->thenBlock, nullptr);
    EXPECT_NE(ifs->elseBlock, nullptr);
}

TEST(ParserTest, WhileStatement) {
    auto prog = parse("while (i < 5) { let i = i + 1; }");
    auto* ws = as<WhileStmt>(prog.stmts[0].get());
    ASSERT_NE(ws, nullptr);
    EXPECT_NE(ws->condition, nullptr);
    EXPECT_NE(ws->body, nullptr);
    ASSERT_EQ(ws->body->stmts.size(), 1u);
}

TEST(ParserTest, MultipleStatements) {
    auto prog = parse("let a = 1; let b = 2; print(a);");
    EXPECT_EQ(prog.stmts.size(), 3u);
}

TEST(ParserTest, EmptyBlock) {
    auto prog = parse("if (true) { }");
    auto* ifs = as<IfStmt>(prog.stmts[0].get());
    ASSERT_NE(ifs, nullptr);
    EXPECT_EQ(ifs->thenBlock->stmts.size(), 0u);
}

// ─── Line / column info ───────────────────────────────────────────────────────
TEST(ParserTest, NodeHasLineInfo) {
    auto prog = parse("let x = 10;");
    auto* ls = as<LetStmt>(prog.stmts[0].get());
    EXPECT_EQ(ls->line, 1);
    EXPECT_EQ(ls->col,  1);
}

// ─── Error cases ──────────────────────────────────────────────────────────────
TEST(ParserTest, MissingSemicolon) {
    EXPECT_THROW(parse("let x = 10"), ParseError);
}

TEST(ParserTest, MissingEqInLet) {
    EXPECT_THROW(parse("let x 10;"), ParseError);
}

TEST(ParserTest, UnclosedParen) {
    EXPECT_THROW(parse("(1 + 2;"), ParseError);
}

TEST(ParserTest, UnexpectedToken) {
    EXPECT_THROW(parse("let = 10;"), ParseError);
}

TEST(ParserTest, MissingIfParen) {
    EXPECT_THROW(parse("if x < 10 { }"), ParseError);
}

TEST(ParserTest, ErrorMessageContainsLineCol) {
    try {
        parse("let x =;");
        FAIL() << "Expected ParseError";
    } catch (const ParseError& e) {
        std::string msg = e.what();
        EXPECT_NE(msg.find("line"), std::string::npos);
    }
}
