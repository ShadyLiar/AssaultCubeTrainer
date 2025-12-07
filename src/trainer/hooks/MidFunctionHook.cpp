#include "../../../include/trainer/hooks/MidFunctionHook.hpp"
#include "../../../include/trainer/utils/Logger.hpp"
#include <cstring>

namespace trainer {
namespace hooks {

MidFunctionHook::MidFunctionHook(uintptr_t targetAddress, size_t bytesToPatch)
    : m_targetAddress(targetAddress)
    , m_bytesToPatch(bytesToPatch)
{
    if (m_bytesToPatch < 5) {
        m_bytesToPatch = 5; // Minimum for JMP rel32
    }
}

MidFunctionHook::MidFunctionHook(memory::IPatternScanner& scanner,
                                 const std::string& pattern,
                                 int offset,
                                 size_t bytesToPatch,
                                 const char* moduleName)
    : m_bytesToPatch(bytesToPatch)
    , m_scanner(&scanner)
    , m_pattern(pattern)
    , m_patternOffset(offset)
    , m_moduleName(moduleName)
    , m_needsPatternSearch(true)
{
    if (m_bytesToPatch < 5) {
        m_bytesToPatch = 5;
    }
}

MidFunctionHook::~MidFunctionHook()
{
    Uninstall();
}

void* MidFunctionHook::AllocateTrampoline(size_t size)
{
    // Allocate executable memory near the target if possible
    // This allows for shorter relative jumps
    
    void* mem = VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    return mem;
}

bool MidFunctionHook::WriteJump(uintptr_t from, uintptr_t to)
{
    DWORD oldProtect;
    if (!VirtualProtect(reinterpret_cast<void*>(from), 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return false;
    }
    
    // Write JMP rel32
    uint8_t* ptr = reinterpret_cast<uint8_t*>(from);
    ptr[0] = 0xE9; // JMP rel32
    *reinterpret_cast<int32_t*>(ptr + 1) = static_cast<int32_t>(to - from - 5);
    
    VirtualProtect(reinterpret_cast<void*>(from), 5, oldProtect, &oldProtect);
    return true;
}

bool MidFunctionHook::BuildTrampoline()
{
    // Trampoline structure:
    // 1. PUSHAD/PUSHFD (save registers)
    // 2. Call our callback
    // 3. POPAD/POPFD (restore registers)
    // 4. Execute original bytes
    // 5. JMP back to original function
    
    // For simplicity, we'll create a basic trampoline that:
    // - Executes original bytes
    // - Jumps back
    
    // Calculate trampoline size
    m_trampolineSize = m_bytesToPatch + 5; // Original bytes + JMP back
    
    m_trampoline = AllocateTrampoline(m_trampolineSize);
    if (!m_trampoline) {
        utils::Logger::Log("[MidFunctionHook] Failed to allocate trampoline");
        return false;
    }
    
    uint8_t* trampolinePtr = reinterpret_cast<uint8_t*>(m_trampoline);
    
    // Copy original bytes
    std::memcpy(trampolinePtr, m_originalBytes.data(), m_bytesToPatch);
    
    // Write JMP back to original function (after our hook)
    trampolinePtr[m_bytesToPatch] = 0xE9;
    uintptr_t returnAddr = m_targetAddress + m_bytesToPatch;
    uintptr_t jmpFrom = reinterpret_cast<uintptr_t>(trampolinePtr + m_bytesToPatch);
    *reinterpret_cast<int32_t*>(trampolinePtr + m_bytesToPatch + 1) = 
        static_cast<int32_t>(returnAddr - jmpFrom - 5);
    
    return true;
}

bool MidFunctionHook::Install()
{
    if (m_installed) return true;
    
    // Pattern search if needed
    if (m_needsPatternSearch) {
        if (!m_scanner) {
            utils::Logger::Log("[MidFunctionHook] No pattern scanner provided");
            return false;
        }
        
        m_targetAddress = m_scanner->FindPatternInModule(m_pattern, m_moduleName);
        if (m_targetAddress == 0) {
            utils::Logger::Log("[MidFunctionHook] Pattern not found: %s", m_pattern.c_str());
            return false;
        }
        
        m_targetAddress += m_patternOffset;
        utils::Logger::Log("[MidFunctionHook] Pattern found, hook address: 0x%X", m_targetAddress);
    }
    
    if (m_targetAddress == 0) {
        utils::Logger::Log("[MidFunctionHook] Invalid target address");
        return false;
    }
    
    // Save original bytes
    m_originalBytes.resize(m_bytesToPatch);
    std::memcpy(m_originalBytes.data(), reinterpret_cast<void*>(m_targetAddress), m_bytesToPatch);
    
    // Build trampoline
    if (!BuildTrampoline()) {
        return false;
    }
    
    // Write JMP to our trampoline (or directly to callback handler)
    // For now, we'll hook to trampoline which executes original code
    // In a full implementation, we'd have a handler that calls the callback
    
    if (!WriteJump(m_targetAddress, reinterpret_cast<uintptr_t>(m_trampoline))) {
        utils::Logger::Log("[MidFunctionHook] Failed to write jump");
        VirtualFree(m_trampoline, 0, MEM_RELEASE);
        m_trampoline = nullptr;
        return false;
    }
    
    // NOP remaining bytes if any
    if (m_bytesToPatch > 5) {
        DWORD oldProtect;
        VirtualProtect(reinterpret_cast<void*>(m_targetAddress + 5), 
                      m_bytesToPatch - 5, PAGE_EXECUTE_READWRITE, &oldProtect);
        std::memset(reinterpret_cast<void*>(m_targetAddress + 5), 0x90, m_bytesToPatch - 5);
        VirtualProtect(reinterpret_cast<void*>(m_targetAddress + 5), 
                      m_bytesToPatch - 5, oldProtect, &oldProtect);
    }
    
    m_installed = true;
    utils::Logger::Log("[MidFunctionHook] Installed at 0x%X", m_targetAddress);
    return true;
}

void MidFunctionHook::Uninstall()
{
    if (!m_installed) return;
    
    // Restore original bytes
    DWORD oldProtect;
    if (VirtualProtect(reinterpret_cast<void*>(m_targetAddress), 
                       m_bytesToPatch, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        std::memcpy(reinterpret_cast<void*>(m_targetAddress), 
                   m_originalBytes.data(), m_bytesToPatch);
        VirtualProtect(reinterpret_cast<void*>(m_targetAddress), 
                      m_bytesToPatch, oldProtect, &oldProtect);
    }
    
    // Free trampoline
    if (m_trampoline) {
        VirtualFree(m_trampoline, 0, MEM_RELEASE);
        m_trampoline = nullptr;
    }
    
    m_installed = false;
    utils::Logger::Log("[MidFunctionHook] Uninstalled from 0x%X", m_targetAddress);
}

} // namespace hooks
} // namespace trainer

