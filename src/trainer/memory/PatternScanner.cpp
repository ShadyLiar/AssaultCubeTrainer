#include "../../../include/trainer/memory/PatternScanner.hpp"
#include "../../../include/trainer/utils/Logger.hpp"
#include <sstream>
#include <iomanip>
#include <psapi.h>

namespace trainer {
namespace memory {

PatternScanner& PatternScanner::Instance()
{
    static PatternScanner instance;
    return instance;
}

bool PatternScanner::ParsePattern(const std::string& pattern, std::vector<uint8_t>& bytes, std::vector<bool>& mask) const
{
    bytes.clear();
    mask.clear();
    
    std::istringstream stream(pattern);
    std::string token;
    
    while (stream >> token) {
        if (token == "?" || token == "??") {
            bytes.push_back(0);
            mask.push_back(false); // Wildcard
        } else {
            try {
                uint8_t byte = static_cast<uint8_t>(std::stoul(token, nullptr, 16));
                bytes.push_back(byte);
                mask.push_back(true); // Check this byte
            } catch (...) {
                utils::Logger::Log("[PatternScanner] Invalid pattern token: %s", token.c_str());
                return false;
            }
        }
    }
    
    return !bytes.empty();
}

bool PatternScanner::GetModuleInfo(const char* moduleName, uintptr_t& base, size_t& size) const
{
    HMODULE hModule = GetModuleHandleA(moduleName);
    if (!hModule) {
        return false;
    }
    
    MODULEINFO modInfo;
    if (!GetModuleInformation(GetCurrentProcess(), hModule, &modInfo, sizeof(modInfo))) {
        return false;
    }
    
    base = reinterpret_cast<uintptr_t>(modInfo.lpBaseOfDll);
    size = modInfo.SizeOfImage;
    return true;
}

uintptr_t PatternScanner::FindPattern(const std::string& pattern, uintptr_t startAddress, size_t size) const
{
    std::vector<uint8_t> patternBytes;
    std::vector<bool> mask;
    
    if (!ParsePattern(pattern, patternBytes, mask)) {
        return 0;
    }
    
    const uint8_t* start = reinterpret_cast<const uint8_t*>(startAddress);
    const uint8_t* end = start + size - patternBytes.size();
    
    for (const uint8_t* current = start; current <= end; ++current) {
        bool found = true;
        
        for (size_t i = 0; i < patternBytes.size(); ++i) {
            if (mask[i] && current[i] != patternBytes[i]) {
                found = false;
                break;
            }
        }
        
        if (found) {
            return reinterpret_cast<uintptr_t>(current);
        }
    }
    
    return 0;
}

std::vector<uintptr_t> PatternScanner::FindPatternAll(const std::string& pattern, uintptr_t startAddress, size_t size) const
{
    std::vector<uintptr_t> results;
    
    std::vector<uint8_t> patternBytes;
    std::vector<bool> mask;
    
    if (!ParsePattern(pattern, patternBytes, mask)) {
        return results;
    }
    
    const uint8_t* start = reinterpret_cast<const uint8_t*>(startAddress);
    const uint8_t* end = start + size - patternBytes.size();
    
    for (const uint8_t* current = start; current <= end; ++current) {
        bool found = true;
        
        for (size_t i = 0; i < patternBytes.size(); ++i) {
            if (mask[i] && current[i] != patternBytes[i]) {
                found = false;
                break;
            }
        }
        
        if (found) {
            results.push_back(reinterpret_cast<uintptr_t>(current));
        }
    }
    
    return results;
}

uintptr_t PatternScanner::FindPatternInModule(const std::string& pattern, const char* moduleName) const
{
    uintptr_t base;
    size_t size;
    
    if (!GetModuleInfo(moduleName, base, size)) {
        utils::Logger::Log("[PatternScanner] Failed to get module info for: %s", 
                          moduleName ? moduleName : "main module");
        return 0;
    }
    
    uintptr_t result = FindPattern(pattern, base, size);
    
    if (result) {
        utils::Logger::Log("[PatternScanner] Found pattern at 0x%X (offset 0x%X)", 
                          result, result - base);
    }
    
    return result;
}

} // namespace memory
} // namespace trainer

