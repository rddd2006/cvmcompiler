#include <gtest/gtest.h>

#include "cvm/bytecode/format.hpp"

#include <sstream>

using namespace cvm;

TEST(BytecodeFormatTest, RoundTripPreservesCodeAndVarNames) {
    CompileResult input;
    input.code = {
        static_cast<uint8_t>(Opcode::OP_CONST_I32), 42, 0, 0, 0,
        static_cast<uint8_t>(Opcode::OP_SET_VAR), 0, 0, 0, 0,
        static_cast<uint8_t>(Opcode::OP_HALT)
    };
    input.varNames = {"x"};

    std::stringstream buffer(std::ios::in | std::ios::out | std::ios::binary);
    writeBytecodeFile(input, buffer);
    buffer.seekg(0);

    BytecodeFile output = readBytecodeFile(buffer);
    EXPECT_EQ(output.program.code, input.code);
    EXPECT_EQ(output.program.varNames, input.varNames);
}

TEST(BytecodeFormatTest, RejectsInvalidMagic) {
    std::stringstream buffer(std::ios::in | std::ios::out | std::ios::binary);
    buffer.write("NOPE", 4);
    buffer.seekg(0);

    EXPECT_THROW(readBytecodeFile(buffer), std::runtime_error);
}
