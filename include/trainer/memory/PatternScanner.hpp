#pragma once

#include "IPatternScanner.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace trainer {
namespace memory {

/**
 * @brief Pattern scanner implementation for internal cheats
 * 
 * Single Responsibility: pattern matching in memory
 */
class PatternScanner : public IPatternScanner {
public:
    static PatternScanner& Instance();
    
    uintptr_t FindPattern(const std::string& pattern, uintptr_t startAddress, size_t size) const override;
    std::vector<uintptr_t> FindPatternAll(const std::string& pattern, uintptr_t startAddress, size_t size) const override;
    uintptr_t FindPatternInModule(const std::string& pattern, const char* moduleName = nullptr) const override;
    
private:
    PatternScanner() = default;
    
    /**
     * @brief Parse pattern string into bytes and mask
     * @param pattern Pattern string like "48 8B ?? 05"
     * @param bytes Output byte array
     * @param mask Output mask (true = check byte, false = wildcard)
     * @return true if parsing successful
     */
    bool ParsePattern(const std::string& pattern, std::vector<uint8_t>& bytes, std::vector<bool>& mask) const;
    
    /**
     * @brief Get module base and size
     */
    bool GetModuleInfo(const char* moduleName, uintptr_t& base, size_t& size) const;
};

} // namespace memory
} // namespace trainer

