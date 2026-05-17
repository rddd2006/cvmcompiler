#include <gtest/gtest.h>
#include "cvm/vm/vm.hpp"
#include "cvm/common.hpp"
#include <sstream>
#include <vector>

using namespace cvm;

// ─── Bytecode builder helpers ─────────────────────────────────────────────────
static std::vector<uint8_t> build(std::initializer_list<uint8_t> bytes) {
    return std::vector<uint8_t>(bytes);
}

static void emit(std::vector<uint8_t>& c, Opcode op) {
    c.push_back(static_cast<uint8_t>(op));
}
static void emitI(std::vector<uint8_t>& c, Opcode op, int32_t v) {
    emit(c, op); emitI32(c, v);
}
static void emitU(std::vector<uint8_t>& c, Opcode op, uint32_t v) {
    emit(c, op); emitU32(c, v);
}
static void emitHalt(std::vector<uint8_t>& c) { emit(c, Opcode::OP_HALT); }

// ─── Run helpers ──────────────────────────────────────────────────────────────
static std::string runCode(std::vector<uint8_t> code,
                            const std::string& input = "") {
    std::istringstream in(input);
    std::ostringstream out;
    VM vm(std::move(code), {}, in, out);
    vm.run();
    return out.str();
}

// ─── OP_CONST_I32 / OP_PRINT ─────────────────────────────────────────────────
TEST(VMTest, PrintInteger) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 42);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "42\n");
}

TEST(VMTest, PrintTrue) {
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_CONST_TRUE);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "true\n");
}

TEST(VMTest, PrintFalse) {
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_CONST_FALSE);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "false\n");
}

// ─── Arithmetic ───────────────────────────────────────────────────────────────
TEST(VMTest, Add) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 3);
    emitI(code, Opcode::OP_CONST_I32, 4);
    emit(code, Opcode::OP_ADD);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "7\n");
}

TEST(VMTest, Sub) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 10);
    emitI(code, Opcode::OP_CONST_I32, 3);
    emit(code, Opcode::OP_SUB);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "7\n");
}

TEST(VMTest, Mul) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 6);
    emitI(code, Opcode::OP_CONST_I32, 7);
    emit(code, Opcode::OP_MUL);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "42\n");
}

TEST(VMTest, Div) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 15);
    emitI(code, Opcode::OP_CONST_I32, 3);
    emit(code, Opcode::OP_DIV);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "5\n");
}

TEST(VMTest, NegUnary) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 7);
    emit(code, Opcode::OP_NEG);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "-7\n");
}

TEST(VMTest, NotUnary) {
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_CONST_TRUE);
    emit(code, Opcode::OP_NOT);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "false\n");
}

// ─── Comparison ───────────────────────────────────────────────────────────────
TEST(VMTest, LtTrue) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 1);
    emitI(code, Opcode::OP_CONST_I32, 2);
    emit(code, Opcode::OP_LT);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "true\n");
}

TEST(VMTest, LtFalse) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 5);
    emitI(code, Opcode::OP_CONST_I32, 2);
    emit(code, Opcode::OP_LT);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "false\n");
}

TEST(VMTest, EqIntsTrue) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 5);
    emitI(code, Opcode::OP_CONST_I32, 5);
    emit(code, Opcode::OP_EQ);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "true\n");
}

TEST(VMTest, EqBoolsTrue) {
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_CONST_TRUE);
    emit(code, Opcode::OP_CONST_TRUE);
    emit(code, Opcode::OP_EQ);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "true\n");
}

// ─── Variables ────────────────────────────────────────────────────────────────
TEST(VMTest, SetAndGetVar) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 99);
    emitU(code, Opcode::OP_SET_VAR, 0);
    emitU(code, Opcode::OP_GET_VAR, 0);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "99\n");
}

TEST(VMTest, MultipleVars) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 10);
    emitU(code, Opcode::OP_SET_VAR, 0);
    emitI(code, Opcode::OP_CONST_I32, 20);
    emitU(code, Opcode::OP_SET_VAR, 1);
    emitU(code, Opcode::OP_GET_VAR, 0);
    emitU(code, Opcode::OP_GET_VAR, 1);
    emit(code, Opcode::OP_ADD);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "30\n");
}

// ─── Control flow ─────────────────────────────────────────────────────────────
TEST(VMTest, JumpSkipsCode) {
    // JUMP +5 → skip CONST_I32 0 + PRINT → print 1
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_JUMP);
    emitI32(code, 6);              // skip 1 (opcode) + 4 (operand) + 1 (PRINT) = 6 bytes
    emitI(code, Opcode::OP_CONST_I32, 0);
    emit(code, Opcode::OP_PRINT);
    emitI(code, Opcode::OP_CONST_I32, 1);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "1\n");
}

TEST(VMTest, JumpIfFalseSkipsWhenFalse) {
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_CONST_FALSE);
    emit(code, Opcode::OP_JUMP_IF_FALSE);
    emitI32(code, 6);   // skip CONST_I32(0) + PRINT
    emitI(code, Opcode::OP_CONST_I32, 0);
    emit(code, Opcode::OP_PRINT);
    emitI(code, Opcode::OP_CONST_I32, 1);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "1\n");
}

TEST(VMTest, JumpIfFalseDoesNotSkipWhenTrue) {
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_CONST_TRUE);
    emit(code, Opcode::OP_JUMP_IF_FALSE);
    emitI32(code, 6);
    emitI(code, Opcode::OP_CONST_I32, 1);
    emit(code, Opcode::OP_PRINT);
    emitI(code, Opcode::OP_CONST_I32, 2);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code), "1\n2\n");
}

// ─── Input ────────────────────────────────────────────────────────────────────
TEST(VMTest, InputReadsInteger) {
    std::vector<uint8_t> code;
    emit(code, Opcode::OP_INPUT);
    emit(code, Opcode::OP_PRINT);
    emitHalt(code);
    EXPECT_EQ(runCode(code, "42\n"), "42\n");
}

// ─── Runtime errors ───────────────────────────────────────────────────────────
TEST(VMTest, DivisionByZeroThrows) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 10);
    emitI(code, Opcode::OP_CONST_I32, 0);
    emit(code, Opcode::OP_DIV);
    emitHalt(code);
    std::istringstream in;
    std::ostringstream out;
    VM vm(code, {}, in, out);
    EXPECT_THROW(vm.run(), RuntimeError);
}

TEST(VMTest, TypeMismatchAddThrows) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 1);
    emit(code, Opcode::OP_CONST_TRUE);
    emit(code, Opcode::OP_ADD);
    emitHalt(code);
    std::istringstream in;
    std::ostringstream out;
    VM vm(code, {}, in, out);
    EXPECT_THROW(vm.run(), RuntimeError);
}

TEST(VMTest, EqTypeMismatchThrows) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 1);
    emit(code, Opcode::OP_CONST_TRUE);
    emit(code, Opcode::OP_EQ);
    emitHalt(code);
    std::istringstream in;
    std::ostringstream out;
    VM vm(code, {}, in, out);
    EXPECT_THROW(vm.run(), RuntimeError);
}

TEST(VMTest, UndefinedVariableThrows) {
    std::vector<uint8_t> code;
    emitU(code, Opcode::OP_GET_VAR, 99);
    emitHalt(code);
    std::istringstream in;
    std::ostringstream out;
    VM vm(code, {}, in, out);
    EXPECT_THROW(vm.run(), RuntimeError);
}

TEST(VMTest, UnknownOpcodeThrows) {
    std::vector<uint8_t> code = {0xFF, static_cast<uint8_t>(Opcode::OP_HALT)};
    std::istringstream in;
    std::ostringstream out;
    VM vm(code, {}, in, out);
    EXPECT_THROW(vm.run(), RuntimeError);
}

TEST(VMTest, RuntimeErrorMessageContainsIp) {
    std::vector<uint8_t> code;
    emitI(code, Opcode::OP_CONST_I32, 5);
    emitI(code, Opcode::OP_CONST_I32, 0);
    emit(code, Opcode::OP_DIV);
    emitHalt(code);
    std::istringstream in;
    std::ostringstream out;
    VM vm(code, {}, in, out);
    try {
        vm.run();
        FAIL() << "Expected RuntimeError";
    } catch (const RuntimeError& e) {
        EXPECT_NE(std::string(e.what()).find("ip="), std::string::npos);
    }
}
