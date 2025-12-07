#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace trainer {
namespace memory {

/**
 * @brief Interface for memory pattern scanning
 * 
 * Single Responsibility: only pattern matching
 * Interface Segregation: separated from memory read/write
 */
class IPatternScanner {
public:
    virtual ~IPatternScanner() = default;
    
    /**
     * @brief Find a pattern in memory
     * @param pattern Pattern string like "48 8B 05 ?? ?? ?? ?? 48 85 C0"
     *                Use ?? for wildcard bytes
     * @param startAddress Start of search range
     * @param size Size of search range
     * @return Address of first match, or 0 if not found
     */
    virtual uintptr_t FindPattern(const std::string& pattern, uintptr_t startAddress, size_t size) const = 0;
    
    /**
     * @brief Find all occurrences of a pattern
     * @return Vector of all matching addresses
     */
    virtual std::vector<uintptr_t> FindPatternAll(const std::string& pattern, uintptr_t startAddress, size_t size) const = 0;
    
    /**
     * @brief Find pattern in a specific module
     * @param pattern Pattern string
     * @param moduleName Module name (nullptr for main module)
     * @return Address of first match, or 0 if not found
     */
    virtual uintptr_t FindPatternInModule(const std::string& pattern, const char* moduleName = nullptr) const = 0;
};

} // namespace memory
} // namespace trainer

