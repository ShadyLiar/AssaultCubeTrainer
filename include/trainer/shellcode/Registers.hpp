#pragma once

#include <cstdint>

namespace trainer {
namespace shellcode {

// ============================================================================
// x86 8-bit Registers
// ============================================================================

enum class Reg8 : uint8_t {
    AL = 0,
    CL = 1,
    DL = 2,
    BL = 3,
    AH = 4,
    CH = 5,
    DH = 6,
    BH = 7,
    // x64 extended (with REX prefix)
    SPL = 4,  // requires REX
    BPL = 5,  // requires REX
    SIL = 6,  // requires REX
    DIL = 7,  // requires REX
    R8B = 8,
    R9B = 9,
    R10B = 10,
    R11B = 11,
    R12B = 12,
    R13B = 13,
    R14B = 14,
    R15B = 15
};

// ============================================================================
// x86 16-bit Registers
// ============================================================================

enum class Reg16 : uint8_t {
    AX = 0,
    CX = 1,
    DX = 2,
    BX = 3,
    SP = 4,
    BP = 5,
    SI = 6,
    DI = 7,
    // x64 extended
    R8W = 8,
    R9W = 9,
    R10W = 10,
    R11W = 11,
    R12W = 12,
    R13W = 13,
    R14W = 14,
    R15W = 15
};

// ============================================================================
// x86/x64 32-bit Registers
// ============================================================================

enum class Reg : uint8_t {
    EAX = 0,
    ECX = 1,
    EDX = 2,
    EBX = 3,
    ESP = 4,
    EBP = 5,
    ESI = 6,
    EDI = 7,
    // x64 extended (with REX prefix)
    R8D = 8,
    R9D = 9,
    R10D = 10,
    R11D = 11,
    R12D = 12,
    R13D = 13,
    R14D = 14,
    R15D = 15
};

// Alias for backwards compatibility
using Reg32 = Reg;

// ============================================================================
// x64 64-bit Registers
// ============================================================================

enum class Reg64 : uint8_t {
    RAX = 0,
    RCX = 1,
    RDX = 2,
    RBX = 3,
    RSP = 4,
    RBP = 5,
    RSI = 6,
    RDI = 7,
    R8 = 8,
    R9 = 9,
    R10 = 10,
    R11 = 11,
    R12 = 12,
    R13 = 13,
    R14 = 14,
    R15 = 15
};

// ============================================================================
// Segment Registers
// ============================================================================

enum class SegReg : uint8_t {
    ES = 0,
    CS = 1,
    SS = 2,
    DS = 3,
    FS = 4,
    GS = 5
};

// ============================================================================
// FPU Registers (x87)
// ============================================================================

enum class FpuReg : uint8_t {
    ST0 = 0,
    ST1 = 1,
    ST2 = 2,
    ST3 = 3,
    ST4 = 4,
    ST5 = 5,
    ST6 = 6,
    ST7 = 7
};

// ============================================================================
// MMX Registers
// ============================================================================

enum class MmxReg : uint8_t {
    MM0 = 0,
    MM1 = 1,
    MM2 = 2,
    MM3 = 3,
    MM4 = 4,
    MM5 = 5,
    MM6 = 6,
    MM7 = 7
};

// ============================================================================
// SSE/AVX Registers (XMM/YMM/ZMM)
// ============================================================================

enum class XmmReg : uint8_t {
    XMM0 = 0,
    XMM1 = 1,
    XMM2 = 2,
    XMM3 = 3,
    XMM4 = 4,
    XMM5 = 5,
    XMM6 = 6,
    XMM7 = 7,
    // x64 extended
    XMM8 = 8,
    XMM9 = 9,
    XMM10 = 10,
    XMM11 = 11,
    XMM12 = 12,
    XMM13 = 13,
    XMM14 = 14,
    XMM15 = 15
};

enum class YmmReg : uint8_t {
    YMM0 = 0,
    YMM1 = 1,
    YMM2 = 2,
    YMM3 = 3,
    YMM4 = 4,
    YMM5 = 5,
    YMM6 = 6,
    YMM7 = 7,
    YMM8 = 8,
    YMM9 = 9,
    YMM10 = 10,
    YMM11 = 11,
    YMM12 = 12,
    YMM13 = 13,
    YMM14 = 14,
    YMM15 = 15
};

// ============================================================================
// Control/Debug Registers
// ============================================================================

enum class CtrlReg : uint8_t {
    CR0 = 0,
    CR2 = 2,
    CR3 = 3,
    CR4 = 4,
    CR8 = 8  // x64 only
};

enum class DbgReg : uint8_t {
    DR0 = 0,
    DR1 = 1,
    DR2 = 2,
    DR3 = 3,
    DR6 = 6,
    DR7 = 7
};

// ============================================================================
// Memory Operand
// ============================================================================

/**
 * @brief Memory operand for instructions
 * 
 * Supports:
 * - [reg]           : Mem(Reg::EAX)
 * - [reg + offset]  : Mem(Reg::EAX, 0x10)
 * - [reg + reg*s]   : Mem(Reg::EAX, Reg::ECX, 4)  (SIB)
 * - [reg + reg*s + d]: Mem(Reg::EAX, Reg::ECX, 4, 0x10)
 * - [absolute]      : Mem::Abs(0x12345678)
 * - [rip + disp]    : Mem::Rip(0x10)  (x64 only)
 */
struct Mem {
    Reg base = Reg::EAX;
    Reg index = Reg::EAX;
    uint8_t scale = 0;       // 0, 1, 2, 4, 8
    int32_t displacement = 0;
    bool isAbsolute = false;
    bool isRipRelative = false;
    uint32_t absoluteAddr = 0;
    uint64_t absoluteAddr64 = 0;
    bool hasIndex = false;
    
    /// [reg]
    explicit Mem(Reg reg) : base(reg) {}
    
    /// [reg + displacement]
    Mem(Reg reg, int32_t disp) : base(reg), displacement(disp) {}
    
    /// [base + index*scale]
    Mem(Reg baseReg, Reg indexReg, uint8_t s) 
        : base(baseReg), index(indexReg), scale(s), hasIndex(true) {}
    
    /// [base + index*scale + displacement]
    Mem(Reg baseReg, Reg indexReg, uint8_t s, int32_t disp) 
        : base(baseReg), index(indexReg), scale(s), displacement(disp), hasIndex(true) {}
    
    /// [absolute address] (32-bit)
    static Mem Abs(uint32_t addr) {
        Mem m(Reg::EAX);
        m.isAbsolute = true;
        m.absoluteAddr = addr;
        return m;
    }
    
    /// [absolute address] (64-bit)
    static Mem Abs64(uint64_t addr) {
        Mem m(Reg::EAX);
        m.isAbsolute = true;
        m.absoluteAddr64 = addr;
        return m;
    }
    
    /// [RIP + displacement] (x64 only)
    static Mem Rip(int32_t disp) {
        Mem m(Reg::EAX);
        m.isRipRelative = true;
        m.displacement = disp;
        return m;
    }
};

// ============================================================================
// Memory size specifiers for ambiguous operations
// ============================================================================

enum class MemSize : uint8_t {
    Byte = 1,      // 8-bit
    Word = 2,      // 16-bit
    Dword = 4,     // 32-bit
    Qword = 8,     // 64-bit
    Tword = 10,    // 80-bit (FPU extended)
    Xmmword = 16,  // 128-bit (SSE)
    Ymmword = 32,  // 256-bit (AVX)
    Zmmword = 64   // 512-bit (AVX-512)
};

// ============================================================================
// Helper functions
// ============================================================================

/// Check if register needs REX prefix (R8-R15)
inline bool NeedsRex(Reg reg) {
    return static_cast<uint8_t>(reg) >= 8;
}

inline bool NeedsRex(Reg64 reg) {
    return static_cast<uint8_t>(reg) >= 8;
}

/// Get register index (0-7, with REX bit separate)
inline uint8_t RegIndex(Reg reg) {
    return static_cast<uint8_t>(reg) & 0x07;
}

inline uint8_t RegIndex(Reg64 reg) {
    return static_cast<uint8_t>(reg) & 0x07;
}

/// Get REX.B bit for register
inline uint8_t RexB(Reg reg) {
    return (static_cast<uint8_t>(reg) >> 3) & 1;
}

inline uint8_t RexB(Reg64 reg) {
    return (static_cast<uint8_t>(reg) >> 3) & 1;
}

} // namespace shellcode
} // namespace trainer
