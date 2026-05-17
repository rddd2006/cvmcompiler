#include "cvm/vm/vm.hpp"
#include <iostream>
#include <sstream>

namespace cvm {

// ─── Constructor ──────────────────────────────────────────────────────────────
VM::VM(std::vector<uint8_t>  code,
       std::vector<Value>    globals,
       std::istream&         in,
       std::ostream&         out)
    : code_(std::move(code))
    , globals_(std::move(globals))
    , ip_(0)
    , in_(in)
    , out_(out)
{}

// ─── Reset ────────────────────────────────────────────────────────────────────
void VM::reset(std::vector<uint8_t> newCode) {
    code_ = std::move(newCode);
    stack_.clear();
    ip_ = 0;
}

// ─── Raw read helpers ─────────────────────────────────────────────────────────
uint8_t VM::readByte() {
    if (ip_ >= code_.size())
        runtimeError("Instruction pointer out of bounds at " + std::to_string(ip_));
    return code_[ip_++];
}

int32_t VM::readI32() {
    if (ip_ + 4 > code_.size())
        runtimeError("Truncated i32 operand at ip=" + std::to_string(ip_));
    int32_t v = cvm::readI32(code_, ip_);
    ip_ += 4;
    return v;
}

uint32_t VM::readU32() {
    if (ip_ + 4 > code_.size())
        runtimeError("Truncated u32 operand at ip=" + std::to_string(ip_));
    uint32_t v = cvm::readU32(code_, ip_);
    ip_ += 4;
    return v;
}

// ─── Stack helpers ────────────────────────────────────────────────────────────
void VM::push(Value v) {
    stack_.push_back(std::move(v));
}

Value VM::pop() {
    if (stack_.empty()) runtimeError("Stack underflow");
    Value v = std::move(stack_.back());
    stack_.pop_back();
    return v;
}

Value& VM::top() {
    if (stack_.empty()) runtimeError("Stack underflow");
    return stack_.back();
}

int VM::popInt(const char* ctx) {
    Value v = pop();
    if (!isInt(v))
        runtimeError(std::string(ctx) + ": expected Int, got Bool");
    return std::get<int>(v);
}

bool VM::popBool(const char* ctx) {
    Value v = pop();
    if (!isBool(v))
        runtimeError(std::string(ctx) + ": expected Bool, got Int");
    return std::get<bool>(v);
}

[[noreturn]] void VM::runtimeError(const std::string& msg) {
    throw RuntimeError("Runtime error (ip=" + std::to_string(ip_) + "): " + msg);
}

// ─── Main dispatch loop ───────────────────────────────────────────────────────
void VM::run() {
    while (true) {
        uint8_t raw = readByte();
        Opcode  op  = static_cast<Opcode>(raw);

        switch (op) {
        // ── Constants ──────────────────────────────────────────────────────
        case Opcode::OP_CONST_I32: {
            int32_t val = readI32();
            push(Value{val});
            break;
        }
        case Opcode::OP_CONST_TRUE:
            push(Value{true});
            break;
        case Opcode::OP_CONST_FALSE:
            push(Value{false});
            break;

        // ── Arithmetic ─────────────────────────────────────────────────────
        case Opcode::OP_ADD: {
            int rhs = popInt("OP_ADD (rhs)");
            int lhs = popInt("OP_ADD (lhs)");
            push(Value{lhs + rhs});
            break;
        }
        case Opcode::OP_SUB: {
            int rhs = popInt("OP_SUB (rhs)");
            int lhs = popInt("OP_SUB (lhs)");
            push(Value{lhs - rhs});
            break;
        }
        case Opcode::OP_MUL: {
            int rhs = popInt("OP_MUL (rhs)");
            int lhs = popInt("OP_MUL (lhs)");
            push(Value{lhs * rhs});
            break;
        }
        case Opcode::OP_DIV: {
            int rhs = popInt("OP_DIV (rhs)");
            int lhs = popInt("OP_DIV (lhs)");
            if (rhs == 0) runtimeError("Division by zero");
            push(Value{lhs / rhs});
            break;
        }

        // ── Comparison ─────────────────────────────────────────────────────
        case Opcode::OP_EQ: {
            Value rhs = pop();
            Value lhs = pop();
            if (lhs.index() != rhs.index())
                runtimeError("OP_EQ: type mismatch (Int vs Bool)");
            bool result = (lhs == rhs);
            push(Value{result});
            break;
        }
        case Opcode::OP_LT: {
            int rhs = popInt("OP_LT (rhs)");
            int lhs = popInt("OP_LT (lhs)");
            push(Value{lhs < rhs});
            break;
        }

        // ── Unary ──────────────────────────────────────────────────────────
        case Opcode::OP_NEG: {
            int v = popInt("OP_NEG");
            push(Value{-v});
            break;
        }
        case Opcode::OP_NOT: {
            bool v = popBool("OP_NOT");
            push(Value{!v});
            break;
        }

        // ── Variables ──────────────────────────────────────────────────────
        case Opcode::OP_GET_VAR: {
            uint32_t idx = readU32();
            if (idx >= globals_.size())
                runtimeError("Undefined variable at index " + std::to_string(idx));
            push(globals_[idx]);
            break;
        }
        case Opcode::OP_SET_VAR: {
            uint32_t idx = readU32();
            Value v = pop();
            if (idx >= globals_.size())
                globals_.resize(idx + 1);
            globals_[idx] = std::move(v);
            break;
        }

        // ── Control flow ───────────────────────────────────────────────────
        case Opcode::OP_JUMP: {
            int32_t offset = readI32();
            // ip_ now points to the instruction after the operand; apply offset.
            int64_t target = static_cast<int64_t>(ip_) + offset;
            if (target < 0 || static_cast<size_t>(target) > code_.size())
                runtimeError("Jump target out of bounds: " + std::to_string(target));
            ip_ = static_cast<size_t>(target);
            break;
        }
        case Opcode::OP_JUMP_IF_FALSE: {
            int32_t offset = readI32();
            bool cond = popBool("OP_JUMP_IF_FALSE");
            if (!cond) {
                int64_t target = static_cast<int64_t>(ip_) + offset;
                if (target < 0 || static_cast<size_t>(target) > code_.size())
                    runtimeError("Jump target out of bounds: " + std::to_string(target));
                ip_ = static_cast<size_t>(target);
            }
            break;
        }

        // ── I/O ────────────────────────────────────────────────────────────
        case Opcode::OP_PRINT: {
            Value v = pop();
            out_ << valueToString(v) << "\n";
            break;
        }
        case Opcode::OP_INPUT: {
            std::string line;
            if (!std::getline(in_, line))
                runtimeError("OP_INPUT: failed to read from input stream");
            try {
                int val = std::stoi(line);
                push(Value{val});
            } catch (...) {
                runtimeError("OP_INPUT: expected integer, got \"" + line + "\"");
            }
            break;
        }

        // ── Halt ───────────────────────────────────────────────────────────
        case Opcode::OP_HALT:
            return;

        default:
            runtimeError("Unknown opcode 0x" + [raw]() -> std::string {
                char buf[8]; snprintf(buf, sizeof(buf), "%02x", raw); return buf;
            }());
        }
    }
}

} // namespace cvm
