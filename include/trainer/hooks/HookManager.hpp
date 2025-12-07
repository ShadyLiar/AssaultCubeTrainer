#pragma once

#include "IHook.hpp"
#include <vector>
#include <memory>

namespace trainer {
namespace hooks {

/**
 * @brief Manages hook lifecycle (Single Responsibility: hook lifecycle management)
 * 
 * Does NOT know about specific hooks - follows Open/Closed principle
 * New hooks can be added without modifying this class
 */
class HookManager {
public:
    static HookManager& Instance();
    
    /// Register a hook (takes ownership)
    void Register(std::unique_ptr<IHook> hook);
    
    /// Install all registered hooks
    bool InstallAll();
    
    /// Uninstall all hooks
    void UninstallAll();
    
    /// Get a hook by name
    IHook* GetHook(const char* name);
    
private:
    HookManager() = default;
    ~HookManager();
    
    HookManager(const HookManager&) = delete;
    HookManager& operator=(const HookManager&) = delete;
    
    std::vector<std::unique_ptr<IHook>> m_hooks;
};

} // namespace hooks
} // namespace trainer

