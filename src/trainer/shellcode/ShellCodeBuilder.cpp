#include "../../../include/trainer/shellcode/ShellCodeBuilder.hpp"
#include <cstring>
#include <stdexcept>

namespace trainer {
namespace shellcode {

// ============================================================================
// Helper Methods
// ============================================================================

void ShellCodeBuilder::emit(uint8_t byte) {
    m_code.push_back(byte);
}

void ShellCodeBuilder::emit16(uint16_t word) {
    emit(static_cast<uint8_t>(word & 0xFF));
    emit(static_cast<uint8_t>((word >> 8) & 0xFF));
}

void ShellCodeBuilder::emit32(uint32_t dword) {
    emit(static_cast<uint8_t>(dword & 0xFF));
    emit(static_cast<uint8_t>((dword >> 8) & 0xFF));
    emit(static_cast<uint8_t>((dword >> 16) & 0xFF));
    emit(static_cast<uint8_t>((dword >> 24) & 0xFF));
}

void ShellCodeBuilder::emit64(uint64_t qword) {
    emit32(static_cast<uint32_t>(qword & 0xFFFFFFFF));
    emit32(static_cast<uint32_t>((qword >> 32) & 0xFFFFFFFF));
}

void ShellCodeBuilder::emitModRM(uint8_t mod, uint8_t reg, uint8_t rm) {
    emit(static_cast<uint8_t>((mod << 6) | ((reg & 7) << 3) | (rm & 7)));
}

void ShellCodeBuilder::emitSIB(uint8_t scale, uint8_t index, uint8_t base) {
    uint8_t s = 0;
    switch (scale) {
        case 1: s = 0; break;
        case 2: s = 1; break;
        case 4: s = 2; break;
        case 8: s = 3; break;
        default: s = 0; break;
    }
    emit(static_cast<uint8_t>((s << 6) | ((index & 7) << 3) | (base & 7)));
}

void ShellCodeBuilder::emitRex(bool w, bool r, bool x, bool b) {
    uint8_t rex = 0x40;
    if (w) rex |= 0x08;
    if (r) rex |= 0x04;
    if (x) rex |= 0x02;
    if (b) rex |= 0x01;
    emit(rex);
}

void ShellCodeBuilder::emitMemOperand(uint8_t regOpcode, Mem mem) {
    if (mem.isAbsolute) {
        // [disp32]
        emitModRM(0b00, regOpcode, 0b101);
        emit32(mem.absoluteAddr);
    } else if (mem.isRipRelative && m_mode == Mode::x64) {
        // [RIP + disp32]
        emitModRM(0b00, regOpcode, 0b101);
        emit32(static_cast<uint32_t>(mem.displacement));
    } else if (mem.hasIndex) {
        // SIB addressing
        uint8_t baseIdx = static_cast<uint8_t>(mem.base) & 7;
        uint8_t indexIdx = static_cast<uint8_t>(mem.index) & 7;
        
        if (mem.displacement == 0 && baseIdx != 5) {
            emitModRM(0b00, regOpcode, 0b100);
            emitSIB(mem.scale, indexIdx, baseIdx);
        } else if (mem.displacement >= -128 && mem.displacement <= 127) {
            emitModRM(0b01, regOpcode, 0b100);
            emitSIB(mem.scale, indexIdx, baseIdx);
            emit(static_cast<uint8_t>(mem.displacement));
        } else {
            emitModRM(0b10, regOpcode, 0b100);
            emitSIB(mem.scale, indexIdx, baseIdx);
            emit32(static_cast<uint32_t>(mem.displacement));
        }
    } else {
        // Simple [reg] or [reg + disp]
        uint8_t baseIdx = static_cast<uint8_t>(mem.base) & 7;
        
        // ESP/RSP requires SIB byte
        if (baseIdx == 4) {
            if (mem.displacement == 0) {
                emitModRM(0b00, regOpcode, 0b100);
                emitSIB(0, 4, 4); // scale=0, index=none(4), base=ESP
            } else if (mem.displacement >= -128 && mem.displacement <= 127) {
                emitModRM(0b01, regOpcode, 0b100);
                emitSIB(0, 4, 4);
                emit(static_cast<uint8_t>(mem.displacement));
            } else {
                emitModRM(0b10, regOpcode, 0b100);
                emitSIB(0, 4, 4);
                emit32(static_cast<uint32_t>(mem.displacement));
            }
        }
        // EBP/RBP with no displacement needs disp8=0
        else if (baseIdx == 5 && mem.displacement == 0) {
            emitModRM(0b01, regOpcode, baseIdx);
            emit(0);
        }
        else if (mem.displacement == 0) {
            emitModRM(0b00, regOpcode, baseIdx);
        }
        else if (mem.displacement >= -128 && mem.displacement <= 127) {
            emitModRM(0b01, regOpcode, baseIdx);
            emit(static_cast<uint8_t>(mem.displacement));
        }
        else {
            emitModRM(0b10, regOpcode, baseIdx);
            emit32(static_cast<uint32_t>(mem.displacement));
        }
    }
}

void ShellCodeBuilder::recordLabelRef(const std::string& label, size_t offset, bool isShort) {
    m_labelRefs.push_back({offset, label, isShort});
}

// ============================================================================
// Stack Operations
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::push(Reg reg) {
    if (NeedsRex(reg)) {
        emitRex(false, false, false, true);
    }
    emit(0x50 + RegIndex(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::push(Reg64 reg) {
    if (NeedsRex(reg)) {
        emitRex(false, false, false, true);
    }
    emit(0x50 + RegIndex(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::push(uint32_t imm) {
    if (imm <= 127) {
        emit(0x6A);
        emit(static_cast<uint8_t>(imm));
    } else {
        emit(0x68);
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::push(Mem mem) {
    emit(0xFF);
    emitMemOperand(6, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::pop(Reg reg) {
    if (NeedsRex(reg)) {
        emitRex(false, false, false, true);
    }
    emit(0x58 + RegIndex(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::pop(Reg64 reg) {
    if (NeedsRex(reg)) {
        emitRex(false, false, false, true);
    }
    emit(0x58 + RegIndex(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::pop(Mem mem) {
    emit(0x8F);
    emitMemOperand(0, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::pushad() { emit(0x60); return *this; }
ShellCodeBuilder& ShellCodeBuilder::popad() { emit(0x61); return *this; }
ShellCodeBuilder& ShellCodeBuilder::pushfd() { emit(0x9C); return *this; }
ShellCodeBuilder& ShellCodeBuilder::popfd() { emit(0x9D); return *this; }
ShellCodeBuilder& ShellCodeBuilder::pushfq() { emit(0x9C); return *this; } // Same opcode in x64
ShellCodeBuilder& ShellCodeBuilder::popfq() { emit(0x9D); return *this; }

// ============================================================================
// MOV Instructions
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::mov(Reg dst, Reg src) {
    emit(0x8B);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Reg64 dst, Reg64 src) {
    emitRex(true, NeedsRex(dst), false, NeedsRex(src));
    emit(0x8B);
    emitModRM(0b11, RegIndex(dst), RegIndex(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Reg dst, uint32_t imm) {
    if (NeedsRex(dst)) {
        emitRex(false, false, false, true);
    }
    emit(0xB8 + RegIndex(dst));
    emit32(imm);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Reg64 dst, uint64_t imm) {
    emitRex(true, false, false, NeedsRex(dst));
    emit(0xB8 + RegIndex(dst));
    emit64(imm);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Reg dst, Mem src) {
    if (NeedsRex(dst)) {
        emitRex(false, true, false, false);
    }
    emit(0x8B);
    emitMemOperand(RegIndex(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Mem dst, Reg src) {
    if (NeedsRex(src)) {
        emitRex(false, true, false, false);
    }
    emit(0x89);
    emitMemOperand(RegIndex(src), dst);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Reg64 dst, Mem src) {
    emitRex(true, NeedsRex(dst), false, false);
    emit(0x8B);
    emitMemOperand(RegIndex(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Mem dst, Reg64 src) {
    emitRex(true, NeedsRex(src), false, false);
    emit(0x89);
    emitMemOperand(RegIndex(src), dst);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mov(Mem dst, uint32_t imm, MemSize size) {
    if (size == MemSize::Word) emit(0x66); // Operand size prefix
    emit(size == MemSize::Byte ? 0xC6 : 0xC7);
    emitMemOperand(0, dst);
    if (size == MemSize::Byte) emit(static_cast<uint8_t>(imm));
    else if (size == MemSize::Word) emit16(static_cast<uint16_t>(imm));
    else emit32(imm);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::movsx(Reg dst, Reg8 src) {
    emit(0x0F);
    emit(0xBE);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::movsx(Reg dst, Reg16 src) {
    emit(0x0F);
    emit(0xBF);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::movsx(Reg dst, Mem src, MemSize srcSize) {
    emit(0x0F);
    emit(srcSize == MemSize::Byte ? 0xBE : 0xBF);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::movzx(Reg dst, Reg8 src) {
    emit(0x0F);
    emit(0xB6);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::movzx(Reg dst, Reg16 src) {
    emit(0x0F);
    emit(0xB7);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::movzx(Reg dst, Mem src, MemSize srcSize) {
    emit(0x0F);
    emit(srcSize == MemSize::Byte ? 0xB6 : 0xB7);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

// ============================================================================
// LEA
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::lea(Reg dst, Mem src) {
    emit(0x8D);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::lea(Reg64 dst, Mem src) {
    emitRex(true, NeedsRex(dst), false, false);
    emit(0x8D);
    emitMemOperand(RegIndex(dst), src);
    return *this;
}

// ============================================================================
// Arithmetic Operations
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::add(Reg dst, Reg src) {
    emit(0x01);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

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

ShellCodeBuilder& ShellCodeBuilder::add(Reg dst, Mem src) {
    emit(0x03);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::add(Mem dst, Reg src) {
    emit(0x01);
    emitMemOperand(static_cast<uint8_t>(src), dst);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::add(Mem dst, uint32_t imm, MemSize size) {
    if (imm <= 127 && size == MemSize::Dword) {
        emit(0x83);
        emitMemOperand(0, dst);
        emit(static_cast<uint8_t>(imm));
    } else {
        emit(0x81);
        emitMemOperand(0, dst);
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sub(Reg dst, Reg src) {
    emit(0x29);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sub(Reg dst, uint32_t imm) {
    if (imm <= 127) {
        emit(0x83);
        emitModRM(0b11, 5, static_cast<uint8_t>(dst));
        emit(static_cast<uint8_t>(imm));
    } else if (dst == Reg::EAX) {
        emit(0x2D);
        emit32(imm);
    } else {
        emit(0x81);
        emitModRM(0b11, 5, static_cast<uint8_t>(dst));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sub(Reg dst, Mem src) {
    emit(0x2B);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sub(Mem dst, Reg src) {
    emit(0x29);
    emitMemOperand(static_cast<uint8_t>(src), dst);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sub(Mem dst, uint32_t imm, MemSize size) {
    if (imm <= 127 && size == MemSize::Dword) {
        emit(0x83);
        emitMemOperand(5, dst);
        emit(static_cast<uint8_t>(imm));
    } else {
        emit(0x81);
        emitMemOperand(5, dst);
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::inc(Reg reg) {
    if (m_mode == Mode::x86) {
        emit(0x40 + static_cast<uint8_t>(reg));
    } else {
        emit(0xFF);
        emitModRM(0b11, 0, static_cast<uint8_t>(reg));
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::inc(Mem mem, MemSize size) {
    if (size == MemSize::Byte) emit(0xFE);
    else emit(0xFF);
    emitMemOperand(0, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::dec(Reg reg) {
    if (m_mode == Mode::x86) {
        emit(0x48 + static_cast<uint8_t>(reg));
    } else {
        emit(0xFF);
        emitModRM(0b11, 1, static_cast<uint8_t>(reg));
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::dec(Mem mem, MemSize size) {
    if (size == MemSize::Byte) emit(0xFE);
    else emit(0xFF);
    emitMemOperand(1, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::neg(Reg reg) {
    emit(0xF7);
    emitModRM(0b11, 3, static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::neg(Mem mem, MemSize size) {
    if (size == MemSize::Byte) emit(0xF6);
    else emit(0xF7);
    emitMemOperand(3, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mul(Reg src) {
    emit(0xF7);
    emitModRM(0b11, 4, static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::mul(Mem src, MemSize size) {
    if (size == MemSize::Byte) emit(0xF6);
    else emit(0xF7);
    emitMemOperand(4, src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::imul(Reg src) {
    emit(0xF7);
    emitModRM(0b11, 5, static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::imul(Reg dst, Reg src) {
    emit(0x0F);
    emit(0xAF);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::imul(Reg dst, uint32_t imm) {
    if (imm <= 127) {
        emit(0x6B);
        emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(dst));
        emit(static_cast<uint8_t>(imm));
    } else {
        emit(0x69);
        emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(dst));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::imul(Reg dst, Reg src, uint32_t imm) {
    if (imm <= 127) {
        emit(0x6B);
        emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
        emit(static_cast<uint8_t>(imm));
    } else {
        emit(0x69);
        emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::div(Reg src) {
    emit(0xF7);
    emitModRM(0b11, 6, static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::div(Mem src, MemSize size) {
    if (size == MemSize::Byte) emit(0xF6);
    else emit(0xF7);
    emitMemOperand(6, src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::idiv(Reg src) {
    emit(0xF7);
    emitModRM(0b11, 7, static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::idiv(Mem src, MemSize size) {
    if (size == MemSize::Byte) emit(0xF6);
    else emit(0xF7);
    emitMemOperand(7, src);
    return *this;
}

// ============================================================================
// Bitwise Operations
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::and_(Reg dst, Reg src) {
    emit(0x21);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::and_(Reg dst, uint32_t imm) {
    if (imm <= 127) {
        emit(0x83);
        emitModRM(0b11, 4, static_cast<uint8_t>(dst));
        emit(static_cast<uint8_t>(imm));
    } else if (dst == Reg::EAX) {
        emit(0x25);
        emit32(imm);
    } else {
        emit(0x81);
        emitModRM(0b11, 4, static_cast<uint8_t>(dst));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::and_(Reg dst, Mem src) {
    emit(0x23);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::and_(Mem dst, Reg src) {
    emit(0x21);
    emitMemOperand(static_cast<uint8_t>(src), dst);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::and_(Mem dst, uint32_t imm, MemSize size) {
    emit(0x81);
    emitMemOperand(4, dst);
    emit32(imm);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::or_(Reg dst, Reg src) {
    emit(0x09);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::or_(Reg dst, uint32_t imm) {
    if (imm <= 127) {
        emit(0x83);
        emitModRM(0b11, 1, static_cast<uint8_t>(dst));
        emit(static_cast<uint8_t>(imm));
    } else if (dst == Reg::EAX) {
        emit(0x0D);
        emit32(imm);
    } else {
        emit(0x81);
        emitModRM(0b11, 1, static_cast<uint8_t>(dst));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::or_(Reg dst, Mem src) {
    emit(0x0B);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::or_(Mem dst, Reg src) {
    emit(0x09);
    emitMemOperand(static_cast<uint8_t>(src), dst);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::or_(Mem dst, uint32_t imm, MemSize size) {
    emit(0x81);
    emitMemOperand(1, dst);
    emit32(imm);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::xor_(Reg dst, Reg src) {
    emit(0x31);
    emitModRM(0b11, static_cast<uint8_t>(src), static_cast<uint8_t>(dst));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::xor_(Reg dst, uint32_t imm) {
    if (imm <= 127) {
        emit(0x83);
        emitModRM(0b11, 6, static_cast<uint8_t>(dst));
        emit(static_cast<uint8_t>(imm));
    } else if (dst == Reg::EAX) {
        emit(0x35);
        emit32(imm);
    } else {
        emit(0x81);
        emitModRM(0b11, 6, static_cast<uint8_t>(dst));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::xor_(Reg dst, Mem src) {
    emit(0x33);
    emitMemOperand(static_cast<uint8_t>(dst), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::xor_(Mem dst, Reg src) {
    emit(0x31);
    emitMemOperand(static_cast<uint8_t>(src), dst);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::not_(Reg reg) {
    emit(0xF7);
    emitModRM(0b11, 2, static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::not_(Mem mem, MemSize size) {
    if (size == MemSize::Byte) emit(0xF6);
    else emit(0xF7);
    emitMemOperand(2, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::test(Reg r1, Reg r2) {
    emit(0x85);
    emitModRM(0b11, static_cast<uint8_t>(r2), static_cast<uint8_t>(r1));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::test(Reg reg, uint32_t imm) {
    if (reg == Reg::EAX) {
        emit(0xA9);
        emit32(imm);
    } else {
        emit(0xF7);
        emitModRM(0b11, 0, static_cast<uint8_t>(reg));
        emit32(imm);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::test(Mem mem, Reg reg) {
    emit(0x85);
    emitMemOperand(static_cast<uint8_t>(reg), mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::test(Mem mem, uint32_t imm, MemSize size) {
    emit(0xF7);
    emitMemOperand(0, mem);
    emit32(imm);
    return *this;
}

// ============================================================================
// Shift/Rotate Operations
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::shl(Reg reg, uint8_t count) {
    if (count == 1) {
        emit(0xD1);
        emitModRM(0b11, 4, static_cast<uint8_t>(reg));
    } else {
        emit(0xC1);
        emitModRM(0b11, 4, static_cast<uint8_t>(reg));
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::shl(Reg reg, Reg8 cl) {
    emit(0xD3);
    emitModRM(0b11, 4, static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::shr(Reg reg, uint8_t count) {
    if (count == 1) {
        emit(0xD1);
        emitModRM(0b11, 5, static_cast<uint8_t>(reg));
    } else {
        emit(0xC1);
        emitModRM(0b11, 5, static_cast<uint8_t>(reg));
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::shr(Reg reg, Reg8 cl) {
    emit(0xD3);
    emitModRM(0b11, 5, static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sar(Reg reg, uint8_t count) {
    if (count == 1) {
        emit(0xD1);
        emitModRM(0b11, 7, static_cast<uint8_t>(reg));
    } else {
        emit(0xC1);
        emitModRM(0b11, 7, static_cast<uint8_t>(reg));
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sar(Reg reg, Reg8 cl) {
    emit(0xD3);
    emitModRM(0b11, 7, static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::rol(Reg reg, uint8_t count) {
    if (count == 1) {
        emit(0xD1);
        emitModRM(0b11, 0, static_cast<uint8_t>(reg));
    } else {
        emit(0xC1);
        emitModRM(0b11, 0, static_cast<uint8_t>(reg));
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::ror(Reg reg, uint8_t count) {
    if (count == 1) {
        emit(0xD1);
        emitModRM(0b11, 1, static_cast<uint8_t>(reg));
    } else {
        emit(0xC1);
        emitModRM(0b11, 1, static_cast<uint8_t>(reg));
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::rcl(Reg reg, uint8_t count) {
    if (count == 1) {
        emit(0xD1);
        emitModRM(0b11, 2, static_cast<uint8_t>(reg));
    } else {
        emit(0xC1);
        emitModRM(0b11, 2, static_cast<uint8_t>(reg));
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::rcr(Reg reg, uint8_t count) {
    if (count == 1) {
        emit(0xD1);
        emitModRM(0b11, 3, static_cast<uint8_t>(reg));
    } else {
        emit(0xC1);
        emitModRM(0b11, 3, static_cast<uint8_t>(reg));
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::shl(Mem mem, uint8_t count, MemSize size) {
    if (count == 1) {
        emit(0xD1);
        emitMemOperand(4, mem);
    } else {
        emit(0xC1);
        emitMemOperand(4, mem);
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::shr(Mem mem, uint8_t count, MemSize size) {
    if (count == 1) {
        emit(0xD1);
        emitMemOperand(5, mem);
    } else {
        emit(0xC1);
        emitMemOperand(5, mem);
        emit(count);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::sar(Mem mem, uint8_t count, MemSize size) {
    if (count == 1) {
        emit(0xD1);
        emitMemOperand(7, mem);
    } else {
        emit(0xC1);
        emitMemOperand(7, mem);
        emit(count);
    }
    return *this;
}

// ============================================================================
// Comparison
// ============================================================================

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

ShellCodeBuilder& ShellCodeBuilder::cmp(Reg reg, Mem src) {
    emit(0x3B);
    emitMemOperand(static_cast<uint8_t>(reg), src);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::cmp(Mem mem, Reg reg) {
    emit(0x39);
    emitMemOperand(static_cast<uint8_t>(reg), mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::cmp(Mem mem, uint32_t imm, MemSize size) {
    if (imm <= 127 && size == MemSize::Dword) {
        emit(0x83);
        emitMemOperand(7, mem);
        emit(static_cast<uint8_t>(imm));
    } else {
        emit(0x81);
        emitMemOperand(7, mem);
        emit32(imm);
    }
    return *this;
}

// ============================================================================
// Jumps & Branches
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::jmp(uint32_t addr) {
    emit(0xE9);
    emit32(addr); // Will be fixed up
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jmp(uint64_t addr) {
    // For x64, use mov + jmp reg pattern or absolute
    emit(0xE9);
    emit32(static_cast<uint32_t>(addr));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jmp(const std::string& label) {
    emit(0xEB);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jmpLong(const std::string& label) {
    emit(0xE9);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jmpReg(Reg reg) {
    emit(0xFF);
    emitModRM(0b11, 4, static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jmpMem(Mem mem) {
    emit(0xFF);
    emitMemOperand(4, mem);
    return *this;
}

// Conditional jumps (short)
ShellCodeBuilder& ShellCodeBuilder::je(const std::string& label) {
    emit(0x74);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jz(const std::string& label) { return je(label); }

ShellCodeBuilder& ShellCodeBuilder::jne(const std::string& label) {
    emit(0x75);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jnz(const std::string& label) { return jne(label); }

ShellCodeBuilder& ShellCodeBuilder::jl(const std::string& label) {
    emit(0x7C);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jnge(const std::string& label) { return jl(label); }

ShellCodeBuilder& ShellCodeBuilder::jle(const std::string& label) {
    emit(0x7E);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jng(const std::string& label) { return jle(label); }

ShellCodeBuilder& ShellCodeBuilder::jg(const std::string& label) {
    emit(0x7F);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jnle(const std::string& label) { return jg(label); }

ShellCodeBuilder& ShellCodeBuilder::jge(const std::string& label) {
    emit(0x7D);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jnl(const std::string& label) { return jge(label); }

ShellCodeBuilder& ShellCodeBuilder::ja(const std::string& label) {
    emit(0x77);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jnbe(const std::string& label) { return ja(label); }

ShellCodeBuilder& ShellCodeBuilder::jae(const std::string& label) {
    emit(0x73);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jnb(const std::string& label) { return jae(label); }

ShellCodeBuilder& ShellCodeBuilder::jb(const std::string& label) {
    emit(0x72);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jnae(const std::string& label) { return jb(label); }

ShellCodeBuilder& ShellCodeBuilder::jbe(const std::string& label) {
    emit(0x76);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jna(const std::string& label) { return jbe(label); }

ShellCodeBuilder& ShellCodeBuilder::js(const std::string& label) {
    emit(0x78);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jns(const std::string& label) {
    emit(0x79);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jo(const std::string& label) {
    emit(0x70);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jno(const std::string& label) {
    emit(0x71);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jp(const std::string& label) {
    emit(0x7A);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jpe(const std::string& label) { return jp(label); }

ShellCodeBuilder& ShellCodeBuilder::jnp(const std::string& label) {
    emit(0x7B);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jpo(const std::string& label) { return jnp(label); }

ShellCodeBuilder& ShellCodeBuilder::jcxz(const std::string& label) {
    emit(0x67);
    emit(0xE3);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jecxz(const std::string& label) {
    emit(0xE3);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jrcxz(const std::string& label) {
    emit(0xE3);
    recordLabelRef(label, m_code.size(), true);
    emit(0x00);
    return *this;
}

// Conditional jumps (near/long)
ShellCodeBuilder& ShellCodeBuilder::jeLong(const std::string& label) {
    emit(0x0F); emit(0x84);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jneLong(const std::string& label) {
    emit(0x0F); emit(0x85);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jlLong(const std::string& label) {
    emit(0x0F); emit(0x8C);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jleLong(const std::string& label) {
    emit(0x0F); emit(0x8E);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jgLong(const std::string& label) {
    emit(0x0F); emit(0x8F);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jgeLong(const std::string& label) {
    emit(0x0F); emit(0x8D);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jaLong(const std::string& label) {
    emit(0x0F); emit(0x87);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jaeLong(const std::string& label) {
    emit(0x0F); emit(0x83);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jbLong(const std::string& label) {
    emit(0x0F); emit(0x82);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::jbeLong(const std::string& label) {
    emit(0x0F); emit(0x86);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

// ============================================================================
// Call & Return
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::call(uint32_t addr) {
    emit(0xE8);
    emit32(addr);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::call(const std::string& label) {
    emit(0xE8);
    recordLabelRef(label, m_code.size(), false);
    emit32(0);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::callReg(Reg reg) {
    emit(0xFF);
    emitModRM(0b11, 2, static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::callMem(Mem mem) {
    emit(0xFF);
    emitMemOperand(2, mem);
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

ShellCodeBuilder& ShellCodeBuilder::retf() {
    emit(0xCB);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::retf(uint16_t stackSize) {
    emit(0xCA);
    emit16(stackSize);
    return *this;
}

// ============================================================================
// x87 FPU Instructions
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::fld(FpuReg st) {
    emit(0xD9);
    emit(0xC0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fld(Mem mem, MemSize size) {
    switch (size) {
        case MemSize::Dword: emit(0xD9); break;
        case MemSize::Qword: emit(0xDD); break;
        case MemSize::Tword: emit(0xDB); break;
        default: emit(0xD9); break;
    }
    emitMemOperand(0, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fild(Mem mem, MemSize size) {
    switch (size) {
        case MemSize::Word: emit(0xDF); emitMemOperand(0, mem); break;
        case MemSize::Dword: emit(0xDB); emitMemOperand(0, mem); break;
        case MemSize::Qword: emit(0xDF); emitMemOperand(5, mem); break;
        default: emit(0xDB); emitMemOperand(0, mem); break;
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fld1() { emit(0xD9); emit(0xE8); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fldz() { emit(0xD9); emit(0xEE); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fldpi() { emit(0xD9); emit(0xEB); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fldl2e() { emit(0xD9); emit(0xEA); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fldl2t() { emit(0xD9); emit(0xE9); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fldlg2() { emit(0xD9); emit(0xEC); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fldln2() { emit(0xD9); emit(0xED); return *this; }

ShellCodeBuilder& ShellCodeBuilder::fst(FpuReg st) {
    emit(0xDD);
    emit(0xD0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fst(Mem mem, MemSize size) {
    switch (size) {
        case MemSize::Dword: emit(0xD9); break;
        case MemSize::Qword: emit(0xDD); break;
        default: emit(0xD9); break;
    }
    emitMemOperand(2, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fstp(FpuReg st) {
    emit(0xDD);
    emit(0xD8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fstp(Mem mem, MemSize size) {
    switch (size) {
        case MemSize::Dword: emit(0xD9); emitMemOperand(3, mem); break;
        case MemSize::Qword: emit(0xDD); emitMemOperand(3, mem); break;
        case MemSize::Tword: emit(0xDB); emitMemOperand(7, mem); break;
        default: emit(0xD9); emitMemOperand(3, mem); break;
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fist(Mem mem, MemSize size) {
    switch (size) {
        case MemSize::Word: emit(0xDF); emitMemOperand(2, mem); break;
        case MemSize::Dword: emit(0xDB); emitMemOperand(2, mem); break;
        default: emit(0xDB); emitMemOperand(2, mem); break;
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fistp(Mem mem, MemSize size) {
    switch (size) {
        case MemSize::Word: emit(0xDF); emitMemOperand(3, mem); break;
        case MemSize::Dword: emit(0xDB); emitMemOperand(3, mem); break;
        case MemSize::Qword: emit(0xDF); emitMemOperand(7, mem); break;
        default: emit(0xDB); emitMemOperand(3, mem); break;
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fadd(FpuReg st) {
    emit(0xD8);
    emit(0xC0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fadd(Mem mem, MemSize size) {
    emit(size == MemSize::Qword ? 0xDC : 0xD8);
    emitMemOperand(0, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::faddp(FpuReg st) {
    emit(0xDE);
    emit(0xC0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fiadd(Mem mem, MemSize size) {
    emit(size == MemSize::Word ? 0xDE : 0xDA);
    emitMemOperand(0, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fsub(FpuReg st) {
    emit(0xD8);
    emit(0xE0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fsub(Mem mem, MemSize size) {
    emit(size == MemSize::Qword ? 0xDC : 0xD8);
    emitMemOperand(4, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fsubp(FpuReg st) {
    emit(0xDE);
    emit(0xE8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fsubr(FpuReg st) {
    emit(0xD8);
    emit(0xE8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fsubrp(FpuReg st) {
    emit(0xDE);
    emit(0xE0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fisub(Mem mem, MemSize size) {
    emit(size == MemSize::Word ? 0xDE : 0xDA);
    emitMemOperand(4, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fmul(FpuReg st) {
    emit(0xD8);
    emit(0xC8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fmul(Mem mem, MemSize size) {
    emit(size == MemSize::Qword ? 0xDC : 0xD8);
    emitMemOperand(1, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fmulp(FpuReg st) {
    emit(0xDE);
    emit(0xC8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fimul(Mem mem, MemSize size) {
    emit(size == MemSize::Word ? 0xDE : 0xDA);
    emitMemOperand(1, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fdiv(FpuReg st) {
    emit(0xD8);
    emit(0xF0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fdiv(Mem mem, MemSize size) {
    emit(size == MemSize::Qword ? 0xDC : 0xD8);
    emitMemOperand(6, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fdivp(FpuReg st) {
    emit(0xDE);
    emit(0xF8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fdivr(FpuReg st) {
    emit(0xD8);
    emit(0xF8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fdivrp(FpuReg st) {
    emit(0xDE);
    emit(0xF0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fidiv(Mem mem, MemSize size) {
    emit(size == MemSize::Word ? 0xDE : 0xDA);
    emitMemOperand(6, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fcom(FpuReg st) {
    emit(0xD8);
    emit(0xD0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fcom(Mem mem, MemSize size) {
    emit(size == MemSize::Qword ? 0xDC : 0xD8);
    emitMemOperand(2, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fcomp(FpuReg st) {
    emit(0xD8);
    emit(0xD8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fcompp() {
    emit(0xDE);
    emit(0xD9);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fcomi(FpuReg st) {
    emit(0xDB);
    emit(0xF0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fcomip(FpuReg st) {
    emit(0xDF);
    emit(0xF0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fucomi(FpuReg st) {
    emit(0xDB);
    emit(0xE8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fucomip(FpuReg st) {
    emit(0xDF);
    emit(0xE8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fabs() { emit(0xD9); emit(0xE1); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fchs() { emit(0xD9); emit(0xE0); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fsqrt() { emit(0xD9); emit(0xFA); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fsin() { emit(0xD9); emit(0xFE); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fcos() { emit(0xD9); emit(0xFF); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fptan() { emit(0xD9); emit(0xF2); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fpatan() { emit(0xD9); emit(0xF3); return *this; }
ShellCodeBuilder& ShellCodeBuilder::frndint() { emit(0xD9); emit(0xFC); return *this; }

ShellCodeBuilder& ShellCodeBuilder::fxch(FpuReg st) {
    emit(0xD9);
    emit(0xC8 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::ffree(FpuReg st) {
    emit(0xDD);
    emit(0xC0 + static_cast<uint8_t>(st));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::finit() { emit(0x9B); emit(0xDB); emit(0xE3); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fninit() { emit(0xDB); emit(0xE3); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fwait() { emit(0x9B); return *this; }
ShellCodeBuilder& ShellCodeBuilder::fnstswAx() { emit(0xDF); emit(0xE0); return *this; }

ShellCodeBuilder& ShellCodeBuilder::fstcw(Mem mem) {
    emit(0x9B);
    emit(0xD9);
    emitMemOperand(7, mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::fldcw(Mem mem) {
    emit(0xD9);
    emitMemOperand(5, mem);
    return *this;
}

// ============================================================================
// String Operations
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::movsb() { emit(0xA4); return *this; }
ShellCodeBuilder& ShellCodeBuilder::movsw() { emit(0x66); emit(0xA5); return *this; }
ShellCodeBuilder& ShellCodeBuilder::movsd() { emit(0xA5); return *this; }
ShellCodeBuilder& ShellCodeBuilder::movsq() { emitRex(true, false, false, false); emit(0xA5); return *this; }
ShellCodeBuilder& ShellCodeBuilder::stosb() { emit(0xAA); return *this; }
ShellCodeBuilder& ShellCodeBuilder::stosw() { emit(0x66); emit(0xAB); return *this; }
ShellCodeBuilder& ShellCodeBuilder::stosd() { emit(0xAB); return *this; }
ShellCodeBuilder& ShellCodeBuilder::stosq() { emitRex(true, false, false, false); emit(0xAB); return *this; }
ShellCodeBuilder& ShellCodeBuilder::lodsb() { emit(0xAC); return *this; }
ShellCodeBuilder& ShellCodeBuilder::lodsw() { emit(0x66); emit(0xAD); return *this; }
ShellCodeBuilder& ShellCodeBuilder::lodsd() { emit(0xAD); return *this; }
ShellCodeBuilder& ShellCodeBuilder::lodsq() { emitRex(true, false, false, false); emit(0xAD); return *this; }
ShellCodeBuilder& ShellCodeBuilder::scasb() { emit(0xAE); return *this; }
ShellCodeBuilder& ShellCodeBuilder::scasw() { emit(0x66); emit(0xAF); return *this; }
ShellCodeBuilder& ShellCodeBuilder::scasd() { emit(0xAF); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cmpsb() { emit(0xA6); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cmpsw() { emit(0x66); emit(0xA7); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cmpsd() { emit(0xA7); return *this; }
ShellCodeBuilder& ShellCodeBuilder::rep() { emit(0xF3); return *this; }
ShellCodeBuilder& ShellCodeBuilder::repe() { emit(0xF3); return *this; }
ShellCodeBuilder& ShellCodeBuilder::repz() { emit(0xF3); return *this; }
ShellCodeBuilder& ShellCodeBuilder::repne() { emit(0xF2); return *this; }
ShellCodeBuilder& ShellCodeBuilder::repnz() { emit(0xF2); return *this; }

// ============================================================================
// Flag Operations
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::clc() { emit(0xF8); return *this; }
ShellCodeBuilder& ShellCodeBuilder::stc() { emit(0xF9); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cmc() { emit(0xF5); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cld() { emit(0xFC); return *this; }
ShellCodeBuilder& ShellCodeBuilder::std_() { emit(0xFD); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cli() { emit(0xFA); return *this; }
ShellCodeBuilder& ShellCodeBuilder::sti() { emit(0xFB); return *this; }
ShellCodeBuilder& ShellCodeBuilder::lahf() { emit(0x9F); return *this; }
ShellCodeBuilder& ShellCodeBuilder::sahf() { emit(0x9E); return *this; }

// ============================================================================
// Misc Instructions
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::nop(size_t count) {
    for (size_t i = 0; i < count; ++i) {
        emit(0x90);
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::int3() { emit(0xCC); return *this; }
ShellCodeBuilder& ShellCodeBuilder::int_(uint8_t num) { emit(0xCD); emit(num); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cpuid() { emit(0x0F); emit(0xA2); return *this; }
ShellCodeBuilder& ShellCodeBuilder::rdtsc() { emit(0x0F); emit(0x31); return *this; }

ShellCodeBuilder& ShellCodeBuilder::xchg(Reg r1, Reg r2) {
    if (r1 == Reg::EAX) {
        emit(0x90 + static_cast<uint8_t>(r2));
    } else if (r2 == Reg::EAX) {
        emit(0x90 + static_cast<uint8_t>(r1));
    } else {
        emit(0x87);
        emitModRM(0b11, static_cast<uint8_t>(r1), static_cast<uint8_t>(r2));
    }
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::xchg(Reg reg, Mem mem) {
    emit(0x87);
    emitMemOperand(static_cast<uint8_t>(reg), mem);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::bswap(Reg reg) {
    emit(0x0F);
    emit(0xC8 + static_cast<uint8_t>(reg));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::cdq() { emit(0x99); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cqo() { emitRex(true, false, false, false); emit(0x99); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cbw() { emit(0x66); emit(0x98); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cwde() { emit(0x98); return *this; }
ShellCodeBuilder& ShellCodeBuilder::cdqe() { emitRex(true, false, false, false); emit(0x98); return *this; }
ShellCodeBuilder& ShellCodeBuilder::leave() { emit(0xC9); return *this; }

ShellCodeBuilder& ShellCodeBuilder::enter(uint16_t frameSize, uint8_t nestingLevel) {
    emit(0xC8);
    emit16(frameSize);
    emit(nestingLevel);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::hlt() { emit(0xF4); return *this; }
ShellCodeBuilder& ShellCodeBuilder::ud2() { emit(0x0F); emit(0x0B); return *this; }

// Conditional moves
#define CMOV_IMPL(name, opcode) \
    ShellCodeBuilder& ShellCodeBuilder::name(Reg dst, Reg src) { \
        emit(0x0F); emit(opcode); \
        emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src)); \
        return *this; \
    }

CMOV_IMPL(cmove, 0x44)
CMOV_IMPL(cmovne, 0x45)
CMOV_IMPL(cmovl, 0x4C)
CMOV_IMPL(cmovle, 0x4E)
CMOV_IMPL(cmovg, 0x4F)
CMOV_IMPL(cmovge, 0x4D)
CMOV_IMPL(cmova, 0x47)
CMOV_IMPL(cmovae, 0x43)
CMOV_IMPL(cmovb, 0x42)
CMOV_IMPL(cmovbe, 0x46)
CMOV_IMPL(cmovs, 0x48)
CMOV_IMPL(cmovns, 0x49)

#undef CMOV_IMPL

// SETcc
#define SETCC_IMPL(name, opcode) \
    ShellCodeBuilder& ShellCodeBuilder::name(Reg8 dst) { \
        emit(0x0F); emit(opcode); \
        emitModRM(0b11, 0, static_cast<uint8_t>(dst)); \
        return *this; \
    }

SETCC_IMPL(sete, 0x94)
SETCC_IMPL(setne, 0x95)
SETCC_IMPL(setl, 0x9C)
SETCC_IMPL(setle, 0x9E)
SETCC_IMPL(setg, 0x9F)
SETCC_IMPL(setge, 0x9D)
SETCC_IMPL(seta, 0x97)
SETCC_IMPL(setae, 0x93)
SETCC_IMPL(setb, 0x92)
SETCC_IMPL(setbe, 0x96)

#undef SETCC_IMPL

// Bit manipulation
ShellCodeBuilder& ShellCodeBuilder::bt(Reg reg, uint8_t bit) {
    emit(0x0F);
    emit(0xBA);
    emitModRM(0b11, 4, static_cast<uint8_t>(reg));
    emit(bit);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::bts(Reg reg, uint8_t bit) {
    emit(0x0F);
    emit(0xBA);
    emitModRM(0b11, 5, static_cast<uint8_t>(reg));
    emit(bit);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::btr(Reg reg, uint8_t bit) {
    emit(0x0F);
    emit(0xBA);
    emitModRM(0b11, 6, static_cast<uint8_t>(reg));
    emit(bit);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::btc(Reg reg, uint8_t bit) {
    emit(0x0F);
    emit(0xBA);
    emitModRM(0b11, 7, static_cast<uint8_t>(reg));
    emit(bit);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::bsf(Reg dst, Reg src) {
    emit(0x0F);
    emit(0xBC);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::bsr(Reg dst, Reg src) {
    emit(0x0F);
    emit(0xBD);
    emitModRM(0b11, static_cast<uint8_t>(dst), static_cast<uint8_t>(src));
    return *this;
}

// ============================================================================
// Labels & Raw Data
// ============================================================================

ShellCodeBuilder& ShellCodeBuilder::label(const std::string& name) {
    m_labels[name] = m_code.size();
    return *this;
}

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

ShellCodeBuilder& ShellCodeBuilder::dw(uint16_t word) {
    emit16(word);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::dd(uint32_t dword) {
    emit32(dword);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::dq(uint64_t qword) {
    emit64(qword);
    return *this;
}

ShellCodeBuilder& ShellCodeBuilder::align(size_t boundary) {
    while (m_code.size() % boundary != 0) {
        emit(0x90);
    }
    return *this;
}

// ============================================================================
// Build
// ============================================================================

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
