#pragma once

#include <cstdint>

namespace trainer {
namespace memory {

/**
 * @brief Interface for memory access operations
 * 
 * Allows dependency injection and testing with mock memory
 * Follows Dependency Inversion: high-level modules depend on abstraction
 */
class IMemoryAccess {
public:
    virtual ~IMemoryAccess() = default;
    
    /// Read a value from memory
    template<typename T>
    T Read(uintptr_t address) const {
        T value{};
        ReadRaw(address, &value, sizeof(T));
        return value;
    }
    
    /// Write a value to memory
    template<typename T>
    bool Write(uintptr_t address, const T& value) {
        return WriteRaw(address, &value, sizeof(T));
    }
    
    /// Get module base address
    virtual uintptr_t GetModuleBase() const = 0;
    
protected:
    /// Raw memory read (to be implemented by concrete classes)
    virtual bool ReadRaw(uintptr_t address, void* buffer, size_t size) const = 0;
    
    /// Raw memory write (to be implemented by concrete classes)
    virtual bool WriteRaw(uintptr_t address, const void* buffer, size_t size) = 0;
};

} // namespace memory
} // namespace trainer

