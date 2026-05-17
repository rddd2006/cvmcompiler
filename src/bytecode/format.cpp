#include "cvm/bytecode/format.hpp"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace cvm {
namespace {

constexpr char kMagic[] = {'C', 'V', 'M', 'B'};
constexpr uint32_t kVersion = 1;

void writeU32(std::ostream& out, uint32_t value) {
    char bytes[4] = {
        static_cast<char>((value >> 0) & 0xFF),
        static_cast<char>((value >> 8) & 0xFF),
        static_cast<char>((value >> 16) & 0xFF),
        static_cast<char>((value >> 24) & 0xFF),
    };
    out.write(bytes, sizeof(bytes));
    if (!out) {
        throw std::runtime_error("Failed to write bytecode file");
    }
}

uint32_t readU32(std::istream& in) {
    char bytes[4];
    in.read(bytes, sizeof(bytes));
    if (!in) {
        throw std::runtime_error("Truncated bytecode file");
    }

    return (static_cast<uint32_t>(static_cast<unsigned char>(bytes[0])) << 0) |
           (static_cast<uint32_t>(static_cast<unsigned char>(bytes[1])) << 8) |
           (static_cast<uint32_t>(static_cast<unsigned char>(bytes[2])) << 16) |
           (static_cast<uint32_t>(static_cast<unsigned char>(bytes[3])) << 24);
}

std::string readString(std::istream& in) {
    const uint32_t size = readU32(in);
    std::string value(size, '\0');
    if (size > 0) {
        in.read(value.data(), static_cast<std::streamsize>(size));
        if (!in) {
            throw std::runtime_error("Truncated bytecode string table");
        }
    }
    return value;
}

void writeString(std::ostream& out, const std::string& value) {
    writeU32(out, static_cast<uint32_t>(value.size()));
    if (!value.empty()) {
        out.write(value.data(), static_cast<std::streamsize>(value.size()));
        if (!out) {
            throw std::runtime_error("Failed to write bytecode string table");
        }
    }
}

} // namespace

void writeBytecodeFile(const CompileResult& program, std::ostream& out) {
    out.write(kMagic, sizeof(kMagic));
    if (!out) {
        throw std::runtime_error("Failed to write bytecode file header");
    }

    writeU32(out, kVersion);
    writeU32(out, static_cast<uint32_t>(program.varNames.size()));
    for (const auto& name : program.varNames) {
        writeString(out, name);
    }

    writeU32(out, static_cast<uint32_t>(program.code.size()));
    if (!program.code.empty()) {
        out.write(reinterpret_cast<const char*>(program.code.data()),
                  static_cast<std::streamsize>(program.code.size()));
        if (!out) {
            throw std::runtime_error("Failed to write bytecode instructions");
        }
    }
}

BytecodeFile readBytecodeFile(std::istream& in) {
    char magic[sizeof(kMagic)];
    in.read(magic, sizeof(magic));
    if (!in) {
        throw std::runtime_error("Truncated bytecode file header");
    }
    for (size_t i = 0; i < sizeof(kMagic); ++i) {
        if (magic[i] != kMagic[i]) {
            throw std::runtime_error("Invalid bytecode file magic");
        }
    }

    const uint32_t version = readU32(in);
    if (version != kVersion) {
        throw std::runtime_error("Unsupported bytecode file version " + std::to_string(version));
    }

    CompileResult program;

    const uint32_t varCount = readU32(in);
    program.varNames.reserve(varCount);
    for (uint32_t i = 0; i < varCount; ++i) {
        program.varNames.push_back(readString(in));
    }

    const uint32_t codeSize = readU32(in);
    program.code.resize(codeSize);
    if (codeSize > 0) {
        in.read(reinterpret_cast<char*>(program.code.data()), static_cast<std::streamsize>(codeSize));
        if (!in) {
            throw std::runtime_error("Truncated bytecode instruction stream");
        }
    }

    return BytecodeFile{std::move(program)};
}

void writeBytecodeFile(const CompileResult& program, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) {
        throw std::runtime_error("Cannot open output file '" + path + "'");
    }
    writeBytecodeFile(program, out);
}

BytecodeFile readBytecodeFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Cannot open bytecode file '" + path + "'");
    }
    return readBytecodeFile(in);
}

} // namespace cvm
