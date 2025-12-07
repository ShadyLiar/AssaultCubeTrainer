#pragma once

#include <string>

namespace trainer {
namespace hooks {

/**
 * @brief Interface for all hooks (Single Responsibility: only hook management)
 * 
 * Each hook class is responsible for:
 * - Installing/uninstalling a specific hook
 * - Providing the hook callback
 */
class IHook {
public:
    virtual ~IHook() = default;
    
    /// Install the hook
    virtual bool Install() = 0;
    
    /// Uninstall the hook
    virtual void Uninstall() = 0;
    
    /// Check if hook is currently installed
    virtual bool IsInstalled() const = 0;
    
    /// Get hook name for debugging
    virtual const char* GetName() const = 0;
};

} // namespace hooks
} // namespace trainer

