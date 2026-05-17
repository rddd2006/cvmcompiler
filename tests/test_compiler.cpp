#include <gtest/gtest.h>
#include "cvm/lexer/lexer.hpp"
#include "cvm/parser/parser.hpp"
#include "cvm/compiler/compiler.hpp"
#include "cvm/common.hpp"

using namespace cvm;

static CompileResult compile(const std::string& src) {
    Lexer l(src); auto toks = l.tokenize();
    Parser p(std::move(toks)); auto prog = p.parseProgram();
    Compiler c; return c.compile(prog);
}

static Opcode op(const CompileResult& r, size_t i) {
    return static_cast<Opcode>(r.code[i]);
}

TEST(CompilerTest, HaltAlwaysEmitted) {
    auto r = compile("");
    ASSERT_FALSE(r.code.empty());
    EXPECT_EQ(r.code.back(), static_cast<uint8_t>(Opcode::OP_HALT));
}

TEST(CompilerTest, NumberLiteral) {
    auto r = compile("42;");
    EXPECT_EQ(op(r,0), Opcode::OP_CONST_I32);
    EXPECT_EQ(readI32(r.code, 1), 42);
}

TEST(CompilerTest, BoolTrue) {
    auto r = compile("true;");
    EXPECT_EQ(op(r,0), Opcode::OP_CONST_TRUE);
}

TEST(CompilerTest, BoolFalse) {
    auto r = compile("false;");
    EXPECT_EQ(op(r,0), Opcode::OP_CONST_FALSE);
}

TEST(CompilerTest, ArithmeticOpcodes) {
    struct Case { std::string src; Opcode expected; };
    for (auto& tc : std::vector<Case>{
            {"1+2;", Opcode::OP_ADD}, {"1-2;", Opcode::OP_SUB},
            {"1*2;", Opcode::OP_MUL}, {"1/2;", Opcode::OP_DIV},
            {"1==2;",Opcode::OP_EQ},  {"1<2;", Opcode::OP_LT} }) {
        auto r = compile(tc.src);
        bool found = false;
        for (auto b : r.code) if (static_cast<Opcode>(b) == tc.expected) { found=true; break; }
        EXPECT_TRUE(found) << "Missing opcode for: " << tc.src;
    }
}

TEST(CompilerTest, UnaryNeg) {
    auto r = compile("-5;");
    bool found = false;
    for (auto b : r.code) if (static_cast<Opcode>(b) == Opcode::OP_NEG) { found=true; break; }
    EXPECT_TRUE(found);
}

TEST(CompilerTest, UnaryNot) {
    auto r = compile("!true;");
    bool found = false;
    for (auto b : r.code) if (static_cast<Opcode>(b) == Opcode::OP_NOT) { found=true; break; }
    EXPECT_TRUE(found);
}

TEST(CompilerTest, LetAndGetVar) {
    auto r = compile("let x = 10; x;");
    bool hasSet = false, hasGet = false;
    for (auto b : r.code) {
        if (static_cast<Opcode>(b) == Opcode::OP_SET_VAR) hasSet = true;
        if (static_cast<Opcode>(b) == Opcode::OP_GET_VAR) hasGet = true;
    }
    EXPECT_TRUE(hasSet);
    EXPECT_TRUE(hasGet);
    ASSERT_EQ(r.varNames.size(), 1u);
    EXPECT_EQ(r.varNames[0], "x");
}

TEST(CompilerTest, TwoVarsGetDistinctIndices) {
    auto r = compile("let x = 1; let y = 2;");
    ASSERT_EQ(r.varNames.size(), 2u);
    EXPECT_NE(r.varNames[0], r.varNames[1]);
}

TEST(CompilerTest, PrintEmitsOpPrint) {
    auto r = compile("print(1);");
    bool found = false;
    for (auto b : r.code) if (static_cast<Opcode>(b) == Opcode::OP_PRINT) { found=true; break; }
    EXPECT_TRUE(found);
}

TEST(CompilerTest, InputEmitsOpInput) {
    auto r = compile("input();");
    bool found = false;
    for (auto b : r.code) if (static_cast<Opcode>(b) == Opcode::OP_INPUT) { found=true; break; }
    EXPECT_TRUE(found);
}

TEST(CompilerTest, IfEmitsJumpIfFalse) {
    auto r = compile("if (true) { print(1); }");
    bool found = false;
    for (auto b : r.code) if (static_cast<Opcode>(b)==Opcode::OP_JUMP_IF_FALSE){found=true;break;}
    EXPECT_TRUE(found);
}

TEST(CompilerTest, IfElseEmitsBothJumps) {
    auto r = compile("if (true) { print(1); } else { print(0); }");
    int jif=0, jmp=0;
    for (auto b : r.code) {
        if (static_cast<Opcode>(b)==Opcode::OP_JUMP_IF_FALSE) jif++;
        if (static_cast<Opcode>(b)==Opcode::OP_JUMP) jmp++;
    }
    EXPECT_EQ(jif, 1);
    EXPECT_EQ(jmp, 1);
}

TEST(CompilerTest, WhileEmitsJumpIfFalseAndBackJump) {
    auto r = compile("while (true) { print(1); }");
    int jif=0, jmp=0;
    for (auto b : r.code) {
        if (static_cast<Opcode>(b)==Opcode::OP_JUMP_IF_FALSE) jif++;
        if (static_cast<Opcode>(b)==Opcode::OP_JUMP) jmp++;
    }
    EXPECT_EQ(jif, 1);
    EXPECT_EQ(jmp, 1);
}

TEST(CompilerTest, WhileBackJumpIsNegative) {
    auto r = compile("while (true) { print(1); }");
    // Find OP_JUMP and check its offset is negative (back-jump)
    for (size_t i = 0; i < r.code.size(); ++i) {
        if (static_cast<Opcode>(r.code[i]) == Opcode::OP_JUMP && i+4 < r.code.size()) {
            int32_t off = readI32(r.code, i+1);
            EXPECT_LT(off, 0) << "Back-jump offset should be negative";
        }
    }
}

TEST(CompilerTest, DisassemblerProducesOutput) {
    auto r = compile("let x = 1; print(x);");
    std::ostringstream oss;
    Compiler::disassemble(r, oss);
    EXPECT_FALSE(oss.str().empty());
    EXPECT_NE(oss.str().find("OP_CONST_I32"), std::string::npos);
    EXPECT_NE(oss.str().find("OP_SET_VAR"),   std::string::npos);
    EXPECT_NE(oss.str().find("OP_GET_VAR"),   std::string::npos);
    EXPECT_NE(oss.str().find("OP_PRINT"),     std::string::npos);
}

TEST(CompilerTest, ReplVarTablePersists) {
    Lexer l1("let x = 10;"); auto t1 = l1.tokenize();
    Parser p1(std::move(t1)); auto prog1 = p1.parseProgram();
    Compiler c1;
    auto r1 = c1.compile(prog1);

    // Second compilation reuses the var table from the first
    Lexer l2("print(x);"); auto t2 = l2.tokenize();
    Parser p2(std::move(t2)); auto prog2 = p2.parseProgram();
    Compiler c2(c1.varTable());
    auto r2 = c2.compile(prog2);

    // x should have the same index in both
    ASSERT_EQ(r2.varNames.size(), 1u);
    EXPECT_EQ(r2.varNames[0], "x");
}
