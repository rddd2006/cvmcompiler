#pragma once

#include "cvm/compiler/compiler.hpp"

#include <iosfwd>
#include <string>

namespace cvm {

struct BytecodeFile {
    CompileResult program;
};

void writeBytecodeFile(const CompileResult& program, std::ostream& out);
BytecodeFile readBytecodeFile(std::istream& in);

void writeBytecodeFile(const CompileResult& program, const std::string& path);
BytecodeFile readBytecodeFile(const std::string& path);

} // namespace cvm
