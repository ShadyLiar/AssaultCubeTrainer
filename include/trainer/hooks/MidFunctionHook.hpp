#pragma once

#include "IHook.hpp"
#include "../memory/IPatternScanner.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <functional>
#include <vector>
#include <cstdint>

namespace trainer {
namespace hooks {

/**
 * @brief Hook that can be placed inside a function at arbitrary offset
 * 
 * Single Responsibility: mid-function hooking
 * Dependency Inversion: uses IPatternScanner interface
 * 
 * Uses trampoline technique:
 * 1. Save original bytes
 * 2. Write JMP to our handler
 * 3. Handler can execute code before/after
 * 4. Handler jumps back to continue original function
 */
class MidFunctionHook : public IHook {
public:
    /// Callback type - receives pointer to registers context
    /// Return true to continue execution, false to skip original code
    using HookCallback = std::function<bool(void* context)>;
    
    /**
     * @brief Create hook at specific address
     * @param targetAddress Address to hook
     * @param bytesToPatch Number of bytes to overwrite (minimum 5 for JMP)
     */
    MidFunctionHook(uintptr_t targetAddress, size_t bytesToPatch = 5);
    
    /**
     * @brief Create hook using pattern + offset
     * @param scanner Pattern scanner to use
     * @param pattern Signature pattern
     * @param offset Offset from pattern match to hook location
     * @param bytesToPatch Number of bytes to overwrite
     * @param moduleName Module to search in (nullptr = main module)
     */
    MidFunctionHook(memory::IPatternScanner& scanner,
                    const std::string& pattern,
                    int offset = 0,
                    size_t bytesToPatch = 5,
                    const char* moduleName = nullptr);
    
    ~MidFunctionHook() override;
    
    bool Install() override;
    void Uninstall() override;
    bool IsInstalled() const override { return m_installed; }
    const char* GetName() const override { return m_name.c_str(); }
    
    /// Set hook name for debugging
    void SetName(const std::string& name) { m_name = name; }
    
    /// Set the callback function
    void SetCallback(HookCallback callback) { m_callback = callback; }
    
    /// Get the address being hooked
    uintptr_t GetTargetAddress() const { return m_targetAddress; }
    
    /// Get address to jump back to (after original bytes)
    uintptr_t GetReturnAddress() const { return m_targetAddress + m_bytesToPatch; }
    
private:
    /// Write JMP instruction
    bool WriteJump(uintptr_t from, uintptr_t to);
    
    /// Allocate executable memory for trampoline
    void* AllocateTrampoline(size_t size);
    
    /// Build the trampoline code
    bool BuildTrampoline();
    
    uintptr_t m_targetAddress = 0;
    size_t m_bytesToPatch = 5;
    std::vector<uint8_t> m_originalBytes;
    void* m_trampoline = nullptr;
    size_t m_trampolineSize = 0;
    HookCallback m_callback;
    std::string m_name = "MidFunctionHook";
    bool m_installed = false;
    
    // For pattern-based initialization
    memory::IPatternScanner* m_scanner = nullptr;
    std::string m_pattern;
    int m_patternOffset = 0;
    const char* m_moduleName = nullptr;
    bool m_needsPatternSearch = false;
};

} // namespace hooks
} // namespace trainer

