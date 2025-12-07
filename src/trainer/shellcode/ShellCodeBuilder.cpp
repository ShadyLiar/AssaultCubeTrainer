#include "../../../include/trainer/shellcode/ShellCodeBuilder.hpp"
#include <cstring>
#include <stdexcept>

namespace trainer {
namespace shellcode {

// ========== Helper Methods ==========

void ShellCodeBuilder::emit(uint8_t byte) {
    m_code.push_back(byte);
}

void ShellCodeBuilder::emit16(uint16_t word) {
    m_code.push_back(static_cast<uint8_t>(word & 0xFF));
    m_code.push_back(static_cast<uint8_t>((word >> 8) & 0xFF));
}

void ShellCodeBuilder::emit32(uint32_t dword) {
    m_code.push_back(static_cast<uint8_t>(dword & 0xFF));
    m_code.push_back(static_cast<uint8_t>((dword >> 8) & 0xFF));
    m_code.push_back(static_cast<uint8_t>((dword >> 16) & 0xFF));
    m_code.push_back(static_cast<uint8_t>((dword >> 24) & 0xFF));
}

void ShellCodeBuilder::emitModRM(uint8_t mod, uint8_t reg, uint8_t rm) {
    emit(static_cast<uint8_t>((mod << 6) | (reg << 3) | rm));
}

void ShellCodeBuilder::recordLabelRef(const std::string& label, size_t offset, bool isShort) {
    m_labelRefs.push_back({offset, label, isShort});
}

// ========== Stack Operations ==========

ShellCodeBuilder& ShellCodeBuilder::push(Reg reg) {
    emit(0x50 + static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::pop(Reg reg) {
    emit(0x58 + static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::pushad() {
    emit(0x60);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::popad() {
    emit(0x61);
    return *this;
}

// ========== MOV Instructions ==========

ShellCodeBuilder& ShellCodeBuilder::mov(Reg dst, Reg src) {
    emit(0x8B);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Reg dst, uint32_t imm) {
    emit(0xB8 + static_cast<uint8_t>(dst));
    emit32(imm);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Reg dst, Mem src) {
    if (src.isAbsolute) {
        // mov reg, [addr]
        emit(0x8B);
        emitModRM(0b00, static_cast<uint8_t>(dst), 0b101); // disp32
        emit32(src.absoluteAddr);
    } else if (src.displacement == 0 && src.base != Reg::EBP) {
        // mov reg, [reg]
        emit(0x8B);
        emitModRM(0b00, static_cast<uint8_t>(dst), static_cast<uint8_t>(src.base));
    } else if (src.displacement >= -128 && src.displacement <= 127) {
        // mov reg, [reg + disp8]
        emit(0x8B);
        emitModRM(0b01, static_cast<uint8_t>(dst), static_cast<uint8_t>(src.base));
        emit(static_cast<uint8_t>(src.displacement));
    } else {
        // mov reg, [reg + disp32]
        emit(0x8B);
        emitModRM(0b10, static_cast<uint8_t>(dst), static_cast<uint8_t>(src.base));
        emit32(static_cast<uint32_t>(src.displacement));
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Mem dst, Reg src) {
    if (dst.isAbsolute) {
        // mov [addr], reg
        emit(0x89);
        emitModRM(0b00, static_cast<uint8_t>(src), 0b101);
        emit32(dst.absoluteAddr);
    } else if (dst.displacement == 0 && dst.base != Reg::EBP) {
        // mov [reg], reg
        emit(0x89);
        emitModRM(0b00, static_cast<uint8_t>(src), static_cast<uint8_t>(dst.base));
    } else if (dst.displacement >= -128 && dst.displacement <= 127) {
        // mov [reg + disp8], reg
        emit(0x89);
        emitModRM(0b01, static_cast<uint8_t>(src), static_cast<uint8_t>(dst.base));
        emit(static_cast<uint8_t>(dst.displacement));
    } else {
        // mov [reg + disp32], reg
        emit(0x89);
        emitModRM(0b10, static_cast<uint8_t>(src), static_cast<uint8_t>(dst.base));
        emit32(static_cast<uint32_t>(dst.displacement));
    }
    return *this;
}

// ========== Arithmetic ==========

ShellCodeBuilder& ShellCodeBuilder::add(Reg dst, uint32_t imm) {
    if (imm <= 127) {
        emit(0x83);
        emitModRM(0b11, 0, static_cast<uint8_t>(dst));
        emit(static_cast<uint8_t>(imm));
    } else if (dst == Reg::EAX) {
        emit(0x05);
        emit32(imm);
    } else {
        emit(0x81);
        emitModRM(0b11, 0, static_cast<uint8_t>(dst));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::add(Reg dst, Reg src) {
    emit(0x01);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sub(Mem dst, Reg src) {
    emit(0x29);
    if (dst.displacement == 0 && dst.base != Reg::EBP) {
        emitModRM(0b00, static_cast<uint8_t>(src), static_cast<uint8_t>(dst.base));
    } else if (dst.displacement >= -128 && dst.displacement <= 127) {
        emitModRM(0b01, static_cast<uint8_t>(src), static_cast<uint8_t>(dst.base));
        emit(static_cast<uint8_t>(dst.displacement));
    } else {
        emitModRM(0b10, static_cast<uint8_t>(src), static_cast<uint8_t>(dst.base));
        emit32(static_cast<uint32_t>(dst.displacement));
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sub(Reg dst, Reg src) {
    emit(0x29);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::xor_(Reg dst, Reg src) {
    emit(0x31);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::inc(Mem dst) {
    emit(0xFF);
    if (dst.isAbsolute) {
        emitModRM(0b00, 0, 0b101);
        emit32(dst.absoluteAddr);
    } else if (dst.displacement == 0 && dst.base != Reg::EBP) {
        emitModRM(0b00, 0, static_cast<uint8_t>(dst.base));
    } else if (dst.displacement >= -128 && dst.displacement <= 127) {
        emitModRM(0b01, 0, static_cast<uint8_t>(dst.base));
        emit(static_cast<uint8_t>(dst.displacement));
    } else {
        emitModRM(0b10, 0, static_cast<uint8_t>(dst.base));
        emit32(static_cast<uint32_t>(dst.displacement));
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::inc(Reg reg) {
    emit(0x40 + static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::dec(Reg reg) {
    emit(0x48 + static_cast<uint8_t>(reg));
    return *this;
}

// ========== Comparison ==========

ShellCodeBuilder& ShellCodeBuilder::cmp(Reg r1, Reg r2) {
    emit(0x39);
    emitModRM(0b11, static_cast<uint8_t>(r2), static_cast<uint8_t>(r1));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::cmp(Reg reg, uint32_t imm) {
    if (imm <= 127) {
        emit(0x83);
        emitModRM(0b11, 7, static_cast<uint8_t>(reg));
        emit(static_cast<uint8_t>(imm));
    } else if (reg == Reg::EAX) {
        emit(0x3D);
        emit32(imm);
    } else {
        emit(0x81);
        emitModRM(0b11, 7, static_cast<uint8_t>(reg));
        emit32(imm);
    }
    return *this;
}

// ========== Jumps ==========

ShellCodeBuilder& ShellCodeBuilder::jmp(uint32_t addr) {
    emit(0xE9);
    // Will be fixed up at buildTo() time
    emit32(addr); // Placeholder, actual value computed based on current position
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jmp(const std::string& label) {
    emit(0xEB); // Short jump
    recordLabelRef(label, m_code.size(), true);
    emit(0x00); // Placeholder
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jne(const std::string& label) {
    emit(0x75); // JNE rel8
    recordLabelRef(label, m_code.size(), true);
    emit(0x00); // Placeholder
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::je(const std::string& label) {
    emit(0x74); // JE rel8
    recordLabelRef(label, m_code.size(), true);
    emit(0x00); // Placeholder
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::call(uint32_t addr) {
    emit(0xE8);
    emit32(addr);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::ret() {
    emit(0xC3);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::ret(uint16_t stackSize) {
    emit(0xC2);
    emit16(stackSize);
    return *this;
}

// ========== Labels ==========

ShellCodeBuilder& ShellCodeBuilder::label(const std::string& name) {
    m_labels[name] = m_code.size();
    return *this;
}

// ========== Raw Data ==========

ShellCodeBuilder& ShellCodeBuilder::db(uint8_t byte) {
    emit(byte);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::db(std::initializer_list<uint8_t> bytes) {
    for (uint8_t b : bytes) {
        emit(b);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::dd(uint32_t dword) {
    emit32(dword);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::nop(size_t count) {
    for (size_t i = 0; i < count; ++i) {
        emit(0x90);
    }
    return *this;
}

// ========== Build ==========

std::vector<uint8_t> ShellCodeBuilder::build() {
    // Resolve label references
    for (const auto& ref : m_labelRefs) {
        auto it = m_labels.find(ref.label);
        if (it == m_labels.end()) {
            throw std::runtime_error("Undefined label: " + ref.label);
        }
        
        size_t labelPos = it->second;
        size_t refPos = ref.offset;
        
        if (ref.isShort) {
            // rel8 = target - (current + 1)
            int32_t rel = static_cast<int32_t>(labelPos) - static_cast<int32_t>(refPos + 1);
            if (rel < -128 || rel > 127) {
                throw std::runtime_error("Label too far for short jump: " + ref.label);
            }
            m_code[refPos] = static_cast<uint8_t>(rel);
        } else {
            // rel32 = target - (current + 4)
            int32_t rel = static_cast<int32_t>(labelPos) - static_cast<int32_t>(refPos + 4);
            std::memcpy(&m_code[refPos], &rel, 4);
        }
    }
    
    return m_code;
}

bool ShellCodeBuilder::buildTo(void* buffer, uintptr_t baseAddress) {
    try {
        auto code = build();
        std::memcpy(buffer, code.data(), code.size());
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace shellcode
} // namespace trainer

