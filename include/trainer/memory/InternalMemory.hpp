#pragma once

#include "IMemoryAccess.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstring>

namespace trainer {
namespace memory {

/**
 * @brief Direct memory access for internal (injected) cheats
 * 
 * Single Responsibility: raw memory read/write
 */
class InternalMemory : public IMemoryAccess {
public:
    static InternalMemory& Instance();
    
    uintptr_t GetModuleBase() const override;
    
    /// Get module base by name
    uintptr_t GetModuleBase(const char* moduleName) const;
    
protected:
    bool ReadRaw(uintptr_t address, void* buffer, size_t size) const override {
        if (address == 0 || buffer == nullptr) return false;
        std::memcpy(buffer, reinterpret_cast<void*>(address), size);
        return true;
    }
    
    bool WriteRaw(uintptr_t address, const void* buffer, size_t size) override {
        if (address == 0 || buffer == nullptr) return false;
        
        DWORD oldProtect;
        if (!VirtualProtect(reinterpret_cast<void*>(address), size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            return false;
        }
        
        std::memcpy(reinterpret_cast<void*>(address), buffer, size);
        VirtualProtect(reinterpret_cast<void*>(address), size, oldProtect, &oldProtect);
        return true;
    }
    
private:
    InternalMemory() = default;
    
    mutable uintptr_t m_cachedBase = 0;
};

} // namespace memory
} // namespace trainer

