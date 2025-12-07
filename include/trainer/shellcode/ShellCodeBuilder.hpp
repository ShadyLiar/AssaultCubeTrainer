#pragma once

#include "Registers.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <cstdint>

namespace trainer {
namespace shellcode {

/**
 * @brief Fluent builder for x86 shellcode
 * 
 * Provides readable assembly-like syntax:
 * @code
 * auto code = ShellCodeBuilder()
 *     .push(Reg::ECX)
 *     .mov(Reg::ECX, Mem::Abs(someAddr))
 *     .cmp(Reg::EBX, Reg::ECX)
 *     .pop(Reg::ECX)
 *     .jne("skip")
 *     .xor_(Reg::EDI, Reg::EDI)
 *     .label("skip")
 *     .jmp(returnAddr)
 *     .build();
 * @endcode
 * 
 * Single Responsibility: only shellcode generation
 * Open/Closed: easy to add new instructions
 */
class ShellCodeBuilder {
public:
    ShellCodeBuilder() = default;
    
    // ========== Stack Operations ==========
    
    /// push reg
    ShellCodeBuilder& push(Reg reg);
    
    /// pop reg
    ShellCodeBuilder& pop(Reg reg);
    
    /// pushad (push all)
    ShellCodeBuilder& pushad();
    
    /// popad (pop all)
    ShellCodeBuilder& popad();
    
    // ========== MOV Instructions ==========
    
    /// mov reg, reg
    ShellCodeBuilder& mov(Reg dst, Reg src);
    
    /// mov reg, imm32
    ShellCodeBuilder& mov(Reg dst, uint32_t imm);
    
    /// mov reg, [mem] (load from memory)
    ShellCodeBuilder& mov(Reg dst, Mem src);
    
    /// mov [mem], reg (store to memory)
    ShellCodeBuilder& mov(Mem dst, Reg src);
    
    // ========== Arithmetic ==========
    
    /// add reg, imm32
    ShellCodeBuilder& add(Reg dst, uint32_t imm);
    
    /// add reg, reg
    ShellCodeBuilder& add(Reg dst, Reg src);
    
    /// sub [mem], reg
    ShellCodeBuilder& sub(Mem dst, Reg src);
    
    /// sub reg, reg
    ShellCodeBuilder& sub(Reg dst, Reg src);
    
    /// xor reg, reg (use xor_ to avoid keyword conflict)
    ShellCodeBuilder& xor_(Reg dst, Reg src);
    
    /// inc [mem]
    ShellCodeBuilder& inc(Mem dst);
    
    /// inc reg
    ShellCodeBuilder& inc(Reg reg);
    
    /// dec reg
    ShellCodeBuilder& dec(Reg reg);
    
    // ========== Comparison ==========
    
    /// cmp reg, reg
    ShellCodeBuilder& cmp(Reg r1, Reg r2);
    
    /// cmp reg, imm32
    ShellCodeBuilder& cmp(Reg reg, uint32_t imm);
    
    // ========== Jumps ==========
    
    /// jmp to absolute address
    ShellCodeBuilder& jmp(uint32_t addr);
    
    /// jmp to label (resolved at build time)
    ShellCodeBuilder& jmp(const std::string& label);
    
    /// jne/jnz to label
    ShellCodeBuilder& jne(const std::string& label);
    
    /// je/jz to label
    ShellCodeBuilder& je(const std::string& label);
    
    /// call absolute address
    ShellCodeBuilder& call(uint32_t addr);
    
    /// ret
    ShellCodeBuilder& ret();
    
    /// ret imm16
    ShellCodeBuilder& ret(uint16_t stackSize);
    
    // ========== Labels ==========
    
    /// Define a label at current position
    ShellCodeBuilder& label(const std::string& name);
    
    // ========== Raw Data ==========
    
    /// Emit raw byte
    ShellCodeBuilder& db(uint8_t byte);
    
    /// Emit raw bytes
    ShellCodeBuilder& db(std::initializer_list<uint8_t> bytes);
    
    /// Emit raw dword
    ShellCodeBuilder& dd(uint32_t dword);
    
    /// Emit NOP (0x90)
    ShellCodeBuilder& nop(size_t count = 1);
    
    // ========== Build ==========
    
    /// Get current code size
    size_t size() const { return m_code.size(); }
    
    /// Build and return the shellcode (resolves labels)
    std::vector<uint8_t> build();
    
    /// Build directly into a buffer at specified address
    /// @param buffer Target buffer
    /// @param baseAddress Address where shellcode will be placed (for absolute jumps)
    bool buildTo(void* buffer, uintptr_t baseAddress);
    
private:
    void emit(uint8_t byte);
    void emit16(uint16_t word);
    void emit32(uint32_t dword);
    void emitModRM(uint8_t mod, uint8_t reg, uint8_t rm);
    
    /// Record a label reference to be resolved later
    void recordLabelRef(const std::string& label, size_t offset, bool isShort);
    
    std::vector<uint8_t> m_code;
    std::unordered_map<std::string, size_t> m_labels;
    
    struct LabelRef {
        size_t offset;      // Where in code the reference is
        std::string label;  // Label name
        bool isShort;       // true = 1 byte offset, false = 4 byte offset
    };
    std::vector<LabelRef> m_labelRefs;
};

} // namespace shellcode
} // namespace trainer

