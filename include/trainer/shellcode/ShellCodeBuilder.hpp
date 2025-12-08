#pragma once

#include "Registers.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <cstdint>
#include <initializer_list>

namespace trainer {
namespace shellcode {

/**
 * @brief Comprehensive x86/x64 shellcode builder with fluent interface
 * 
 * Supports:
 * - All general purpose instructions
 * - FPU (x87) instructions
 * - SSE/AVX basics
 * - Both 32-bit and 64-bit modes
 * 
 * Example:
 * @code
 * auto code = ShellCodeBuilder()
 *     .push(Reg::ECX)
 *     .mov(Reg::ECX, Mem::Abs(someAddr))
 *     .fstp(Mem(Reg::EBP, 0x04))
 *     .fldz()
 *     .jne("skip")
 *     .label("skip")
 *     .jmp(returnAddr)
 *     .build();
 * @endcode
 */
class ShellCodeBuilder {
public:
    enum class Mode { x86, x64 };
    
    explicit ShellCodeBuilder(Mode mode = Mode::x86) : m_mode(mode) {}
    
    // ========================================================================
    // Stack Operations
    // ========================================================================
    
    ShellCodeBuilder& push(Reg reg);
    ShellCodeBuilder& push(Reg64 reg);
    ShellCodeBuilder& push(uint32_t imm);
    ShellCodeBuilder& push(Mem mem);
    
    ShellCodeBuilder& pop(Reg reg);
    ShellCodeBuilder& pop(Reg64 reg);
    ShellCodeBuilder& pop(Mem mem);
    
    ShellCodeBuilder& pushad();   // x86 only
    ShellCodeBuilder& popad();    // x86 only
    ShellCodeBuilder& pushfd();   // pushf (32-bit)
    ShellCodeBuilder& popfd();    // popf (32-bit)
    ShellCodeBuilder& pushfq();   // x64 only
    ShellCodeBuilder& popfq();    // x64 only
    
    // ========================================================================
    // MOV Instructions
    // ========================================================================
    
    // reg, reg
    ShellCodeBuilder& mov(Reg dst, Reg src);
    ShellCodeBuilder& mov(Reg64 dst, Reg64 src);
    
    // reg, imm
    ShellCodeBuilder& mov(Reg dst, uint32_t imm);
    ShellCodeBuilder& mov(Reg64 dst, uint64_t imm);
    
    // reg, mem / mem, reg
    ShellCodeBuilder& mov(Reg dst, Mem src);
    ShellCodeBuilder& mov(Mem dst, Reg src);
    ShellCodeBuilder& mov(Reg64 dst, Mem src);
    ShellCodeBuilder& mov(Mem dst, Reg64 src);
    
    // mem, imm
    ShellCodeBuilder& mov(Mem dst, uint32_t imm, MemSize size = MemSize::Dword);
    
    // Extended moves
    ShellCodeBuilder& movsx(Reg dst, Reg8 src);      // sign extend byte to dword
    ShellCodeBuilder& movsx(Reg dst, Reg16 src);     // sign extend word to dword
    ShellCodeBuilder& movsx(Reg dst, Mem src, MemSize srcSize); // sign extend mem
    ShellCodeBuilder& movzx(Reg dst, Reg8 src);      // zero extend byte to dword
    ShellCodeBuilder& movzx(Reg dst, Reg16 src);     // zero extend word to dword
    ShellCodeBuilder& movzx(Reg dst, Mem src, MemSize srcSize); // zero extend mem
    
    // ========================================================================
    // LEA (Load Effective Address)
    // ========================================================================
    
    ShellCodeBuilder& lea(Reg dst, Mem src);
    ShellCodeBuilder& lea(Reg64 dst, Mem src);
    
    // ========================================================================
    // Arithmetic Operations
    // ========================================================================
    
    // ADD
    ShellCodeBuilder& add(Reg dst, Reg src);
    ShellCodeBuilder& add(Reg dst, uint32_t imm);
    ShellCodeBuilder& add(Reg dst, Mem src);
    ShellCodeBuilder& add(Mem dst, Reg src);
    ShellCodeBuilder& add(Mem dst, uint32_t imm, MemSize size = MemSize::Dword);
    
    // SUB
    ShellCodeBuilder& sub(Reg dst, Reg src);
    ShellCodeBuilder& sub(Reg dst, uint32_t imm);
    ShellCodeBuilder& sub(Reg dst, Mem src);
    ShellCodeBuilder& sub(Mem dst, Reg src);
    ShellCodeBuilder& sub(Mem dst, uint32_t imm, MemSize size = MemSize::Dword);
    
    // INC/DEC
    ShellCodeBuilder& inc(Reg reg);
    ShellCodeBuilder& inc(Mem mem, MemSize size = MemSize::Dword);
    ShellCodeBuilder& dec(Reg reg);
    ShellCodeBuilder& dec(Mem mem, MemSize size = MemSize::Dword);
    
    // NEG (two's complement)
    ShellCodeBuilder& neg(Reg reg);
    ShellCodeBuilder& neg(Mem mem, MemSize size = MemSize::Dword);
    
    // MUL/IMUL (unsigned/signed multiply)
    ShellCodeBuilder& mul(Reg src);              // EDX:EAX = EAX * src
    ShellCodeBuilder& mul(Mem src, MemSize size = MemSize::Dword);
    ShellCodeBuilder& imul(Reg src);             // EDX:EAX = EAX * src (signed)
    ShellCodeBuilder& imul(Reg dst, Reg src);    // dst *= src
    ShellCodeBuilder& imul(Reg dst, uint32_t imm); // dst *= imm
    ShellCodeBuilder& imul(Reg dst, Reg src, uint32_t imm); // dst = src * imm
    
    // DIV/IDIV
    ShellCodeBuilder& div(Reg src);              // EAX = EDX:EAX / src, EDX = remainder
    ShellCodeBuilder& div(Mem src, MemSize size = MemSize::Dword);
    ShellCodeBuilder& idiv(Reg src);
    ShellCodeBuilder& idiv(Mem src, MemSize size = MemSize::Dword);
    
    // ========================================================================
    // Bitwise Operations
    // ========================================================================
    
    // AND
    ShellCodeBuilder& and_(Reg dst, Reg src);
    ShellCodeBuilder& and_(Reg dst, uint32_t imm);
    ShellCodeBuilder& and_(Reg dst, Mem src);
    ShellCodeBuilder& and_(Mem dst, Reg src);
    ShellCodeBuilder& and_(Mem dst, uint32_t imm, MemSize size = MemSize::Dword);
    
    // OR
    ShellCodeBuilder& or_(Reg dst, Reg src);
    ShellCodeBuilder& or_(Reg dst, uint32_t imm);
    ShellCodeBuilder& or_(Reg dst, Mem src);
    ShellCodeBuilder& or_(Mem dst, Reg src);
    ShellCodeBuilder& or_(Mem dst, uint32_t imm, MemSize size = MemSize::Dword);
    
    // XOR
    ShellCodeBuilder& xor_(Reg dst, Reg src);
    ShellCodeBuilder& xor_(Reg dst, uint32_t imm);
    ShellCodeBuilder& xor_(Reg dst, Mem src);
    ShellCodeBuilder& xor_(Mem dst, Reg src);
    
    // NOT (one's complement)
    ShellCodeBuilder& not_(Reg reg);
    ShellCodeBuilder& not_(Mem mem, MemSize size = MemSize::Dword);
    
    // TEST (AND without storing result)
    ShellCodeBuilder& test(Reg r1, Reg r2);
    ShellCodeBuilder& test(Reg reg, uint32_t imm);
    ShellCodeBuilder& test(Mem mem, Reg reg);
    ShellCodeBuilder& test(Mem mem, uint32_t imm, MemSize size = MemSize::Dword);
    
    // ========================================================================
    // Shift/Rotate Operations
    // ========================================================================
    
    ShellCodeBuilder& shl(Reg reg, uint8_t count);    // shift left
    ShellCodeBuilder& shl(Reg reg, Reg8 cl);          // shift left by CL
    ShellCodeBuilder& shr(Reg reg, uint8_t count);    // shift right (unsigned)
    ShellCodeBuilder& shr(Reg reg, Reg8 cl);
    ShellCodeBuilder& sar(Reg reg, uint8_t count);    // shift right (signed)
    ShellCodeBuilder& sar(Reg reg, Reg8 cl);
    ShellCodeBuilder& rol(Reg reg, uint8_t count);    // rotate left
    ShellCodeBuilder& ror(Reg reg, uint8_t count);    // rotate right
    ShellCodeBuilder& rcl(Reg reg, uint8_t count);    // rotate left through carry
    ShellCodeBuilder& rcr(Reg reg, uint8_t count);    // rotate right through carry
    
    // Memory variants
    ShellCodeBuilder& shl(Mem mem, uint8_t count, MemSize size = MemSize::Dword);
    ShellCodeBuilder& shr(Mem mem, uint8_t count, MemSize size = MemSize::Dword);
    ShellCodeBuilder& sar(Mem mem, uint8_t count, MemSize size = MemSize::Dword);
    
    // ========================================================================
    // Comparison
    // ========================================================================
    
    ShellCodeBuilder& cmp(Reg r1, Reg r2);
    ShellCodeBuilder& cmp(Reg reg, uint32_t imm);
    ShellCodeBuilder& cmp(Reg reg, Mem src);
    ShellCodeBuilder& cmp(Mem mem, Reg reg);
    ShellCodeBuilder& cmp(Mem mem, uint32_t imm, MemSize size = MemSize::Dword);
    
    // ========================================================================
    // Jumps & Branches
    // ========================================================================
    
    // Unconditional jumps
    ShellCodeBuilder& jmp(uint32_t addr);           // jmp to absolute address
    ShellCodeBuilder& jmp(uint64_t addr);           // jmp to absolute address (x64)
    ShellCodeBuilder& jmp(const std::string& label); // jmp to label (short)
    ShellCodeBuilder& jmpLong(const std::string& label); // jmp to label (near)
    ShellCodeBuilder& jmpReg(Reg reg);              // jmp reg (indirect)
    ShellCodeBuilder& jmpMem(Mem mem);              // jmp [mem] (indirect)
    
    // Conditional jumps (short - 1 byte offset)
    ShellCodeBuilder& je(const std::string& label);   // jump if equal (ZF=1)
    ShellCodeBuilder& jz(const std::string& label);   // alias for je
    ShellCodeBuilder& jne(const std::string& label);  // jump if not equal (ZF=0)
    ShellCodeBuilder& jnz(const std::string& label);  // alias for jne
    ShellCodeBuilder& jl(const std::string& label);   // jump if less (SF!=OF)
    ShellCodeBuilder& jnge(const std::string& label); // alias for jl
    ShellCodeBuilder& jle(const std::string& label);  // jump if less or equal
    ShellCodeBuilder& jng(const std::string& label);  // alias for jle
    ShellCodeBuilder& jg(const std::string& label);   // jump if greater
    ShellCodeBuilder& jnle(const std::string& label); // alias for jg
    ShellCodeBuilder& jge(const std::string& label);  // jump if greater or equal
    ShellCodeBuilder& jnl(const std::string& label);  // alias for jge
    ShellCodeBuilder& ja(const std::string& label);   // jump if above (unsigned)
    ShellCodeBuilder& jnbe(const std::string& label); // alias for ja
    ShellCodeBuilder& jae(const std::string& label);  // jump if above or equal
    ShellCodeBuilder& jnb(const std::string& label);  // alias for jae
    ShellCodeBuilder& jb(const std::string& label);   // jump if below (unsigned)
    ShellCodeBuilder& jnae(const std::string& label); // alias for jb
    ShellCodeBuilder& jbe(const std::string& label);  // jump if below or equal
    ShellCodeBuilder& jna(const std::string& label);  // alias for jbe
    ShellCodeBuilder& js(const std::string& label);   // jump if sign (SF=1)
    ShellCodeBuilder& jns(const std::string& label);  // jump if not sign (SF=0)
    ShellCodeBuilder& jo(const std::string& label);   // jump if overflow (OF=1)
    ShellCodeBuilder& jno(const std::string& label);  // jump if not overflow
    ShellCodeBuilder& jp(const std::string& label);   // jump if parity (PF=1)
    ShellCodeBuilder& jpe(const std::string& label);  // alias for jp
    ShellCodeBuilder& jnp(const std::string& label);  // jump if not parity
    ShellCodeBuilder& jpo(const std::string& label);  // alias for jnp
    ShellCodeBuilder& jcxz(const std::string& label); // jump if CX=0
    ShellCodeBuilder& jecxz(const std::string& label);// jump if ECX=0
    ShellCodeBuilder& jrcxz(const std::string& label);// jump if RCX=0 (x64)
    
    // Conditional jumps (near - 4 byte offset)
    ShellCodeBuilder& jeLong(const std::string& label);
    ShellCodeBuilder& jneLong(const std::string& label);
    ShellCodeBuilder& jlLong(const std::string& label);
    ShellCodeBuilder& jleLong(const std::string& label);
    ShellCodeBuilder& jgLong(const std::string& label);
    ShellCodeBuilder& jgeLong(const std::string& label);
    ShellCodeBuilder& jaLong(const std::string& label);
    ShellCodeBuilder& jaeLong(const std::string& label);
    ShellCodeBuilder& jbLong(const std::string& label);
    ShellCodeBuilder& jbeLong(const std::string& label);
    
    // ========================================================================
    // Call & Return
    // ========================================================================
    
    ShellCodeBuilder& call(uint32_t addr);           // call absolute address
    ShellCodeBuilder& call(const std::string& label); // call label
    ShellCodeBuilder& callReg(Reg reg);              // call reg
    ShellCodeBuilder& callMem(Mem mem);              // call [mem]
    
    ShellCodeBuilder& ret();                         // return
    ShellCodeBuilder& ret(uint16_t stackSize);       // return and pop stack
    ShellCodeBuilder& retf();                        // far return
    ShellCodeBuilder& retf(uint16_t stackSize);
    
    // ========================================================================
    // x87 FPU Instructions
    // ========================================================================
    
    // Load operations
    ShellCodeBuilder& fld(FpuReg st);                // push st(i) onto stack
    ShellCodeBuilder& fld(Mem mem, MemSize size = MemSize::Qword); // load float from memory
    ShellCodeBuilder& fild(Mem mem, MemSize size = MemSize::Dword); // load integer
    ShellCodeBuilder& fld1();                        // push 1.0
    ShellCodeBuilder& fldz();                        // push 0.0
    ShellCodeBuilder& fldpi();                       // push PI
    ShellCodeBuilder& fldl2e();                      // push log2(e)
    ShellCodeBuilder& fldl2t();                      // push log2(10)
    ShellCodeBuilder& fldlg2();                      // push log10(2)
    ShellCodeBuilder& fldln2();                      // push ln(2)
    
    // Store operations
    ShellCodeBuilder& fst(FpuReg st);                // store to st(i)
    ShellCodeBuilder& fst(Mem mem, MemSize size = MemSize::Qword);
    ShellCodeBuilder& fstp(FpuReg st);               // store and pop
    ShellCodeBuilder& fstp(Mem mem, MemSize size = MemSize::Qword);
    ShellCodeBuilder& fist(Mem mem, MemSize size = MemSize::Dword); // store as integer
    ShellCodeBuilder& fistp(Mem mem, MemSize size = MemSize::Dword);
    
    // Arithmetic
    ShellCodeBuilder& fadd(FpuReg st);               // st(0) += st(i)
    ShellCodeBuilder& fadd(Mem mem, MemSize size = MemSize::Qword);
    ShellCodeBuilder& faddp(FpuReg st = FpuReg::ST1); // st(i) += st(0), pop
    ShellCodeBuilder& fiadd(Mem mem, MemSize size = MemSize::Dword); // add integer
    
    ShellCodeBuilder& fsub(FpuReg st);               // st(0) -= st(i)
    ShellCodeBuilder& fsub(Mem mem, MemSize size = MemSize::Qword);
    ShellCodeBuilder& fsubp(FpuReg st = FpuReg::ST1);
    ShellCodeBuilder& fsubr(FpuReg st);              // st(0) = st(i) - st(0)
    ShellCodeBuilder& fsubrp(FpuReg st = FpuReg::ST1);
    ShellCodeBuilder& fisub(Mem mem, MemSize size = MemSize::Dword);
    
    ShellCodeBuilder& fmul(FpuReg st);               // st(0) *= st(i)
    ShellCodeBuilder& fmul(Mem mem, MemSize size = MemSize::Qword);
    ShellCodeBuilder& fmulp(FpuReg st = FpuReg::ST1);
    ShellCodeBuilder& fimul(Mem mem, MemSize size = MemSize::Dword);
    
    ShellCodeBuilder& fdiv(FpuReg st);               // st(0) /= st(i)
    ShellCodeBuilder& fdiv(Mem mem, MemSize size = MemSize::Qword);
    ShellCodeBuilder& fdivp(FpuReg st = FpuReg::ST1);
    ShellCodeBuilder& fdivr(FpuReg st);              // st(0) = st(i) / st(0)
    ShellCodeBuilder& fdivrp(FpuReg st = FpuReg::ST1);
    ShellCodeBuilder& fidiv(Mem mem, MemSize size = MemSize::Dword);
    
    // Comparison
    ShellCodeBuilder& fcom(FpuReg st = FpuReg::ST1); // compare st(0) with st(i)
    ShellCodeBuilder& fcom(Mem mem, MemSize size = MemSize::Qword);
    ShellCodeBuilder& fcomp(FpuReg st = FpuReg::ST1);// compare and pop
    ShellCodeBuilder& fcompp();                      // compare st(0) with st(1), pop both
    ShellCodeBuilder& fcomi(FpuReg st);              // compare and set EFLAGS
    ShellCodeBuilder& fcomip(FpuReg st);             // compare, set EFLAGS, pop
    ShellCodeBuilder& fucomi(FpuReg st);             // unordered compare
    ShellCodeBuilder& fucomip(FpuReg st);
    
    // Other FPU
    ShellCodeBuilder& fabs();                        // st(0) = |st(0)|
    ShellCodeBuilder& fchs();                        // st(0) = -st(0)
    ShellCodeBuilder& fsqrt();                       // st(0) = sqrt(st(0))
    ShellCodeBuilder& fsin();                        // st(0) = sin(st(0))
    ShellCodeBuilder& fcos();                        // st(0) = cos(st(0))
    ShellCodeBuilder& fptan();                       // tan and push 1.0
    ShellCodeBuilder& fpatan();                      // atan(st(1)/st(0))
    ShellCodeBuilder& frndint();                     // round to integer
    ShellCodeBuilder& fxch(FpuReg st = FpuReg::ST1); // exchange st(0) and st(i)
    ShellCodeBuilder& ffree(FpuReg st);              // free register
    ShellCodeBuilder& finit();                       // initialize FPU
    ShellCodeBuilder& fninit();                      // initialize FPU (no wait)
    ShellCodeBuilder& fwait();                       // wait for FPU
    ShellCodeBuilder& fnstswAx();                    // store FPU status word to AX
    ShellCodeBuilder& fstcw(Mem mem);                // store control word
    ShellCodeBuilder& fldcw(Mem mem);                // load control word
    
    // ========================================================================
    // String Operations
    // ========================================================================
    
    ShellCodeBuilder& movsb();           // move byte [ESI] -> [EDI]
    ShellCodeBuilder& movsw();           // move word
    ShellCodeBuilder& movsd();           // move dword (overloaded with SSE!)
    ShellCodeBuilder& movsq();           // move qword (x64)
    ShellCodeBuilder& stosb();           // store AL to [EDI]
    ShellCodeBuilder& stosw();           // store AX
    ShellCodeBuilder& stosd();           // store EAX
    ShellCodeBuilder& stosq();           // store RAX (x64)
    ShellCodeBuilder& lodsb();           // load [ESI] to AL
    ShellCodeBuilder& lodsw();
    ShellCodeBuilder& lodsd();
    ShellCodeBuilder& lodsq();           // x64
    ShellCodeBuilder& scasb();           // compare AL with [EDI]
    ShellCodeBuilder& scasw();
    ShellCodeBuilder& scasd();
    ShellCodeBuilder& cmpsb();           // compare [ESI] with [EDI]
    ShellCodeBuilder& cmpsw();
    ShellCodeBuilder& cmpsd();           // (overloaded with SSE!)
    ShellCodeBuilder& rep();             // repeat prefix
    ShellCodeBuilder& repe();            // repeat while equal
    ShellCodeBuilder& repz();            // alias for repe
    ShellCodeBuilder& repne();           // repeat while not equal
    ShellCodeBuilder& repnz();           // alias for repne
    
    // ========================================================================
    // Flag Operations
    // ========================================================================
    
    ShellCodeBuilder& clc();             // clear carry flag
    ShellCodeBuilder& stc();             // set carry flag
    ShellCodeBuilder& cmc();             // complement carry flag
    ShellCodeBuilder& cld();             // clear direction flag
    ShellCodeBuilder& std_();            // set direction flag (std_ to avoid conflict)
    ShellCodeBuilder& cli();             // clear interrupt flag
    ShellCodeBuilder& sti();             // set interrupt flag
    ShellCodeBuilder& lahf();            // load flags into AH
    ShellCodeBuilder& sahf();            // store AH into flags
    
    // ========================================================================
    // Misc Instructions
    // ========================================================================
    
    ShellCodeBuilder& nop(size_t count = 1);
    ShellCodeBuilder& int3();            // breakpoint
    ShellCodeBuilder& int_(uint8_t num); // software interrupt
    ShellCodeBuilder& cpuid();           // CPU identification
    ShellCodeBuilder& rdtsc();           // read timestamp counter
    ShellCodeBuilder& xchg(Reg r1, Reg r2);
    ShellCodeBuilder& xchg(Reg reg, Mem mem);
    ShellCodeBuilder& bswap(Reg reg);    // byte swap
    ShellCodeBuilder& cdq();             // sign extend EAX to EDX:EAX
    ShellCodeBuilder& cqo();             // sign extend RAX to RDX:RAX (x64)
    ShellCodeBuilder& cbw();             // sign extend AL to AX
    ShellCodeBuilder& cwde();            // sign extend AX to EAX
    ShellCodeBuilder& cdqe();            // sign extend EAX to RAX (x64)
    ShellCodeBuilder& leave();           // mov esp, ebp; pop ebp
    ShellCodeBuilder& enter(uint16_t frameSize, uint8_t nestingLevel);
    ShellCodeBuilder& hlt();             // halt
    ShellCodeBuilder& ud2();             // undefined instruction
    
    // Conditional moves (CMOVcc)
    ShellCodeBuilder& cmove(Reg dst, Reg src);
    ShellCodeBuilder& cmovne(Reg dst, Reg src);
    ShellCodeBuilder& cmovl(Reg dst, Reg src);
    ShellCodeBuilder& cmovle(Reg dst, Reg src);
    ShellCodeBuilder& cmovg(Reg dst, Reg src);
    ShellCodeBuilder& cmovge(Reg dst, Reg src);
    ShellCodeBuilder& cmova(Reg dst, Reg src);
    ShellCodeBuilder& cmovae(Reg dst, Reg src);
    ShellCodeBuilder& cmovb(Reg dst, Reg src);
    ShellCodeBuilder& cmovbe(Reg dst, Reg src);
    ShellCodeBuilder& cmovs(Reg dst, Reg src);
    ShellCodeBuilder& cmovns(Reg dst, Reg src);
    
    // Set byte on condition (SETcc)
    ShellCodeBuilder& sete(Reg8 dst);
    ShellCodeBuilder& setne(Reg8 dst);
    ShellCodeBuilder& setl(Reg8 dst);
    ShellCodeBuilder& setle(Reg8 dst);
    ShellCodeBuilder& setg(Reg8 dst);
    ShellCodeBuilder& setge(Reg8 dst);
    ShellCodeBuilder& seta(Reg8 dst);
    ShellCodeBuilder& setae(Reg8 dst);
    ShellCodeBuilder& setb(Reg8 dst);
    ShellCodeBuilder& setbe(Reg8 dst);
    
    // Bit manipulation
    ShellCodeBuilder& bt(Reg reg, uint8_t bit);      // bit test
    ShellCodeBuilder& bts(Reg reg, uint8_t bit);     // bit test and set
    ShellCodeBuilder& btr(Reg reg, uint8_t bit);     // bit test and reset
    ShellCodeBuilder& btc(Reg reg, uint8_t bit);     // bit test and complement
    ShellCodeBuilder& bsf(Reg dst, Reg src);         // bit scan forward
    ShellCodeBuilder& bsr(Reg dst, Reg src);         // bit scan reverse
    
    // ========================================================================
    // Labels & Raw Data
    // ========================================================================
    
    ShellCodeBuilder& label(const std::string& name);
    
    ShellCodeBuilder& db(uint8_t byte);
    ShellCodeBuilder& db(std::initializer_list<uint8_t> bytes);
    ShellCodeBuilder& dw(uint16_t word);
    ShellCodeBuilder& dd(uint32_t dword);
    ShellCodeBuilder& dq(uint64_t qword);
    
    // Align to boundary (fills with NOPs)
    ShellCodeBuilder& align(size_t boundary);
    
    // ========================================================================
    // Build
    // ========================================================================
    
    size_t size() const { return m_code.size(); }
    Mode mode() const { return m_mode; }
    
    /// Build and return the shellcode (resolves labels)
    std::vector<uint8_t> build();
    
    /// Build directly into a buffer at specified address
    bool buildTo(void* buffer, uintptr_t baseAddress);

private:
    void emit(uint8_t byte);
    void emit16(uint16_t word);
    void emit32(uint32_t dword);
    void emit64(uint64_t qword);
    void emitModRM(uint8_t mod, uint8_t reg, uint8_t rm);
    void emitSIB(uint8_t scale, uint8_t index, uint8_t base);
    void emitRex(bool w, bool r, bool x, bool b);
    void emitMemOperand(uint8_t regOpcode, Mem mem);
    
    void recordLabelRef(const std::string& label, size_t offset, bool isShort);
    
    Mode m_mode;
    std::vector<uint8_t> m_code;
    std::unordered_map<std::string, size_t> m_labels;
    
    struct LabelRef {
        size_t offset;
        std::string label;
        bool isShort; // true = 1 byte, false = 4 bytes
    };
    std::vector<LabelRef> m_labelRefs;
};

} // namespace shellcode
} // namespace trainer
