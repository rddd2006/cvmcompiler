#include <gtest/gtest.h>
#include "cvm/lexer/lexer.hpp"
#include "cvm/parser/parser.hpp"
#include "cvm/compiler/compiler.hpp"
#include "cvm/vm/vm.hpp"
#include <sstream>
#include <string>

using namespace cvm;

// ─── Full pipeline helper ─────────────────────────────────────────────────────
static std::string run(const std::string& src,
                       const std::string& stdinData = "") {
    Lexer lex(src);
    auto tokens = lex.tokenize();
    Parser parser(std::move(tokens));
    auto program = parser.parseProgram();
    Compiler compiler;
    auto result = compiler.compile(program);
    std::istringstream in(stdinData);
    std::ostringstream out;
    VM vm(std::move(result.code), {}, in, out);
    vm.run();
    return out.str();
}

// ─── Arithmetic ───────────────────────────────────────────────────────────────
TEST(IntegrationTest, PrintNumber) {
    EXPECT_EQ(run("print(7);"), "7\n");
}

TEST(IntegrationTest, AddPrecedence) {
    // 1 + 2 * 3 = 7
    EXPECT_EQ(run("print(1 + 2 * 3);"), "7\n");
}

TEST(IntegrationTest, ParenGrouping) {
    // (1 + 2) * 3 = 9
    EXPECT_EQ(run("print((1 + 2) * 3);"), "9\n");
}

TEST(IntegrationTest, UnaryMinus) {
    EXPECT_EQ(run("print(-5 + 3);"), "-2\n");
}

TEST(IntegrationTest, Division) {
    EXPECT_EQ(run("print(10 / 2);"), "5\n");
}

TEST(IntegrationTest, ComplexArith) {
    // 2 * 3 + 4 * 5 = 6 + 20 = 26
    EXPECT_EQ(run("print(2 * 3 + 4 * 5);"), "26\n");
}

// ─── Variables ────────────────────────────────────────────────────────────────
TEST(IntegrationTest, LetAndPrint) {
    EXPECT_EQ(run("let x = 10; print(x);"), "10\n");
}

TEST(IntegrationTest, LetAddVars) {
    EXPECT_EQ(run("let x = 10; let y = 20; print(x + y);"), "30\n");
}

TEST(IntegrationTest, LetReassign) {
    EXPECT_EQ(run("let x = 5; let x = 99; print(x);"), "99\n");
}

TEST(IntegrationTest, BoolVar) {
    EXPECT_EQ(run("let flag = true; print(flag);"), "true\n");
}

TEST(IntegrationTest, NegativeVar) {
    EXPECT_EQ(run("let n = -42; print(n);"), "-42\n");
}

// ─── Conditionals ─────────────────────────────────────────────────────────────
TEST(IntegrationTest, IfTrueTaken) {
    EXPECT_EQ(run("if (true) { print(1); }"), "1\n");
}

TEST(IntegrationTest, IfFalseNotTaken) {
    EXPECT_EQ(run("if (false) { print(1); }"), "");
}

TEST(IntegrationTest, IfElseTrueBranch) {
    EXPECT_EQ(run("if (true) { print(1); } else { print(0); }"), "1\n");
}

TEST(IntegrationTest, IfElseFalseBranch) {
    EXPECT_EQ(run("if (false) { print(1); } else { print(0); }"), "0\n");
}

TEST(IntegrationTest, IfWithComparison) {
    EXPECT_EQ(run("let x = 5; if (x < 10) { print(1); } else { print(0); }"), "1\n");
    EXPECT_EQ(run("let x = 15; if (x < 10) { print(1); } else { print(0); }"), "0\n");
}

TEST(IntegrationTest, IfWithEquality) {
    EXPECT_EQ(run("let x = 5; if (x == 5) { print(100); }"), "100\n");
    EXPECT_EQ(run("let x = 5; if (x == 6) { print(100); }"), "");
}

TEST(IntegrationTest, NestedIf) {
    const char* src = R"(
        let x = 5;
        if (x < 10) {
            if (x < 3) {
                print(0);
            } else {
                print(1);
            }
        }
    )";
    EXPECT_EQ(run(src), "1\n");
}

// ─── While loops ─────────────────────────────────────────────────────────────
TEST(IntegrationTest, WhileCountUp) {
    const char* src = "let i = 0; while (i < 3) { print(i); let i = i + 1; }";
    EXPECT_EQ(run(src), "0\n1\n2\n");
}

TEST(IntegrationTest, WhileFalseBodyNeverRuns) {
    EXPECT_EQ(run("while (false) { print(1); }"), "");
}

TEST(IntegrationTest, WhileSum) {
    // sum 1..5 = 15
    const char* src = R"(
        let sum = 0;
        let n = 1;
        while (n < 6) {
            let sum = sum + n;
            let n = n + 1;
        }
        print(sum);
    )";
    EXPECT_EQ(run(src), "15\n");
}

TEST(IntegrationTest, WhileCountdown) {
    const char* src = "let i = 3; while (0 < i) { print(i); let i = i - 1; }";
    EXPECT_EQ(run(src), "3\n2\n1\n");
}

// ─── Booleans ────────────────────────────────────────────────────────────────
TEST(IntegrationTest, PrintBool) {
    EXPECT_EQ(run("print(true);"),  "true\n");
    EXPECT_EQ(run("print(false);"), "false\n");
}

TEST(IntegrationTest, NotBool) {
    EXPECT_EQ(run("print(!true);"),  "false\n");
    EXPECT_EQ(run("print(!false);"), "true\n");
}

TEST(IntegrationTest, BoolEquality) {
    EXPECT_EQ(run("print(true == true);"),  "true\n");
    EXPECT_EQ(run("print(true == false);"), "false\n");
}

// ─── Input/Output ─────────────────────────────────────────────────────────────
TEST(IntegrationTest, InputAndPrint) {
    EXPECT_EQ(run("let x = input(); print(x);", "42\n"), "42\n");
}

TEST(IntegrationTest, InputAddition) {
    const char* src = "let a = input(); let b = input(); print(a + b);";
    EXPECT_EQ(run(src, "10\n20\n"), "30\n");
}

TEST(IntegrationTest, InputInCondition) {
    const char* src = "let x = input(); if (x < 10) { print(1); } else { print(0); }";
    EXPECT_EQ(run(src, "5\n"),  "1\n");
    EXPECT_EQ(run(src, "15\n"), "0\n");
}

// ─── Sample scripts (acceptance tests) ───────────────────────────────────────
TEST(IntegrationTest, SampleArith) {
    const char* src = R"(
        let a = 1 + 2 * 3;
        print(a);
        let b = (1 + 2) * 3;
        print(b);
        let c = 10 / 2 - 1;
        print(c);
        let d = -5 + 3;
        print(d);
        let e = 2 * 3 + 4 * 5;
        print(e);
    )";
    EXPECT_EQ(run(src), "7\n9\n4\n-2\n26\n");
}

TEST(IntegrationTest, SampleVars) {
    const char* src = R"(
        let x = 10;
        let y = 20;
        let z = x + y;
        print(z);
        let x = 99;
        print(x);
        let flag = true;
        print(flag);
        let neg = -42;
        print(neg);
    )";
    EXPECT_EQ(run(src), "30\n99\ntrue\n-42\n");
}

TEST(IntegrationTest, SampleWhile) {
    const char* src = R"(
        let i = 0;
        while (i < 5) {
            print(i);
            let i = i + 1;
        }
        let sum = 0;
        let n = 1;
        while (n < 6) {
            let sum = sum + n;
            let n = n + 1;
        }
        print(sum);
    )";
    EXPECT_EQ(run(src), "0\n1\n2\n3\n4\n15\n");
}

TEST(IntegrationTest, SampleInput) {
    const char* src = R"(
        let x = input();
        print(x);
        let y = input();
        let sum = x + y;
        print(sum);
    )";
    EXPECT_EQ(run(src, "7\n3\n"), "7\n10\n");
}

// ─── Runtime error propagation ────────────────────────────────────────────────
TEST(IntegrationTest, DivByZeroThrows) {
    EXPECT_THROW(run("print(1 / 0);"), RuntimeError);
}

TEST(IntegrationTest, LexerErrorPropagates) {
    EXPECT_THROW(run("let x = @;"), LexerError);
}

TEST(IntegrationTest, ParseErrorPropagates) {
    EXPECT_THROW(run("let x = ;"), ParseError);
}
