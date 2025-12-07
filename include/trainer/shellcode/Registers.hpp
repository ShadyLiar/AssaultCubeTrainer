#pragma once

#include <cstdint>

namespace trainer {
namespace shellcode {

/**
 * @brief x86 32-bit register identifiers
 */
enum class Reg : uint8_t {
    EAX = 0,
    ECX = 1,
    EDX = 2,
    EBX = 3,
    ESP = 4,
    EBP = 5,
    ESI = 6,
    EDI = 7
};

/**
 * @brief Memory operand for instructions
 * 
 * Supports:
 * - [reg]           : Mem(Reg::EAX)
 * - [reg + offset]  : Mem(Reg::EAX, 0x10)
 * - [absolute]      : Mem::Abs(0x12345678)
 */
struct Mem {
    Reg base = Reg::EAX;
    int32_t displacement = 0;
    bool isAbsolute = false;
    uint32_t absoluteAddr = 0;
    
    /// [reg]
    explicit Mem(Reg reg) : base(reg) {}
    
    /// [reg + displacement]
    Mem(Reg reg, int32_t disp) : base(reg), displacement(disp) {}
    
    /// [absolute address]
    static Mem Abs(uint32_t addr) {
        Mem m(Reg::EAX);
        m.isAbsolute = true;
        m.absoluteAddr = addr;
        return m;
    }
};

} // namespace shellcode
} // namespace trainer

