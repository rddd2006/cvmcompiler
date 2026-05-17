#pragma once
#include <variant>
#include <string>
#include <vector>
#include <cstdint>
#include <stdexcept>

namespace cvm {

// ─── Runtime value ────────────────────────────────────────────────────────────
using Value = std::variant<int, bool>;

inline bool isInt(const Value& v)  { return std::holds_alternative<int>(v); }
inline bool isBool(const Value& v) { return std::holds_alternative<bool>(v); }

inline std::string valueToString(const Value& v) {
    if (isInt(v)) return std::to_string(std::get<int>(v));
    return std::get<bool>(v) ? "true" : "false";
}

// ─── Instruction Set Architecture ─────────────────────────────────────────────
enum class Opcode : uint8_t {
    OP_CONST_I32     = 0x01,  // [i32 value]   → push int
    OP_CONST_TRUE    = 0x02,  //               → push true
    OP_CONST_FALSE   = 0x03,  //               → push false
    OP_ADD           = 0x04,  // int × int     → int
    OP_SUB           = 0x05,  // int × int     → int
    OP_MUL           = 0x06,  // int × int     → int
    OP_DIV           = 0x07,  // int × int     → int  (div-by-zero = runtime error)
    OP_EQ            = 0x08,  // T × T         → bool
    OP_LT            = 0x09,  // int × int     → bool
    OP_NEG           = 0x0A,  // int           → int
    OP_NOT           = 0x0B,  // bool          → bool
    OP_GET_VAR       = 0x0C,  // [u32 index]   → value
    OP_SET_VAR       = 0x0D,  // [u32 index]   value →
    OP_JUMP          = 0x0E,  // [i32 offset]  unconditional
    OP_JUMP_IF_FALSE = 0x0F,  // [i32 offset]  bool → (pops, jumps if false)
    OP_PRINT         = 0x10,  //               value → (prints to stdout)
    OP_INPUT         = 0x11,  //               → int  (reads line from stdin)
    OP_HALT          = 0x12,  //               stop
};

inline std::string opcodeName(Opcode op) {
    switch (op) {
        case Opcode::OP_CONST_I32:      return "OP_CONST_I32";
        case Opcode::OP_CONST_TRUE:     return "OP_CONST_TRUE";
        case Opcode::OP_CONST_FALSE:    return "OP_CONST_FALSE";
        case Opcode::OP_ADD:            return "OP_ADD";
        case Opcode::OP_SUB:            return "OP_SUB";
        case Opcode::OP_MUL:            return "OP_MUL";
        case Opcode::OP_DIV:            return "OP_DIV";
        case Opcode::OP_EQ:             return "OP_EQ";
        case Opcode::OP_LT:             return "OP_LT";
        case Opcode::OP_NEG:            return "OP_NEG";
        case Opcode::OP_NOT:            return "OP_NOT";
        case Opcode::OP_GET_VAR:        return "OP_GET_VAR";
        case Opcode::OP_SET_VAR:        return "OP_SET_VAR";
        case Opcode::OP_JUMP:           return "OP_JUMP";
        case Opcode::OP_JUMP_IF_FALSE:  return "OP_JUMP_IF_FALSE";
        case Opcode::OP_PRINT:          return "OP_PRINT";
        case Opcode::OP_INPUT:          return "OP_INPUT";
        case Opcode::OP_HALT:           return "OP_HALT";
        default: return "UNKNOWN(0x" + [op]{ char buf[8]; snprintf(buf,sizeof(buf),"%02x",(uint8_t)op); return std::string(buf); }() + ")";
    }
}

// ─── Bytecode encoding helpers ─────────────────────────────────────────────────
inline void emitI32(std::vector<uint8_t>& code, int32_t v) {
    code.push_back(static_cast<uint8_t>((v >>  0) & 0xFF));
    code.push_back(static_cast<uint8_t>((v >>  8) & 0xFF));
    code.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    code.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
}

inline void emitU32(std::vector<uint8_t>& code, uint32_t v) {
    code.push_back(static_cast<uint8_t>((v >>  0) & 0xFF));
    code.push_back(static_cast<uint8_t>((v >>  8) & 0xFF));
    code.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    code.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
}

inline int32_t readI32(const std::vector<uint8_t>& code, size_t pos) {
    return static_cast<int32_t>(
        (static_cast<uint32_t>(code[pos+0]) <<  0) |
        (static_cast<uint32_t>(code[pos+1]) <<  8) |
        (static_cast<uint32_t>(code[pos+2]) << 16) |
        (static_cast<uint32_t>(code[pos+3]) << 24)
    );
}

inline uint32_t readU32(const std::vector<uint8_t>& code, size_t pos) {
    return (static_cast<uint32_t>(code[pos+0]) <<  0) |
           (static_cast<uint32_t>(code[pos+1]) <<  8) |
           (static_cast<uint32_t>(code[pos+2]) << 16) |
           (static_cast<uint32_t>(code[pos+3]) << 24);
}

inline void patchI32(std::vector<uint8_t>& code, size_t pos, int32_t v) {
    code[pos+0] = static_cast<uint8_t>((v >>  0) & 0xFF);
    code[pos+1] = static_cast<uint8_t>((v >>  8) & 0xFF);
    code[pos+2] = static_cast<uint8_t>((v >> 16) & 0xFF);
    code[pos+3] = static_cast<uint8_t>((v >> 24) & 0xFF);
}

} // namespace cvm
