#pragma once

#include "Feature.hpp"
#include "../../hooks/IHook.hpp"
#include <vector>
#include <memory>

namespace trainer {
namespace features {

/**
 * @brief Base class for features that use hooks
 * 
 * Single Responsibility: managing hooks lifecycle for a feature
 * Open/Closed: add hooks without modifying this class
 * Liskov Substitution: can be used anywhere IFeature is expected
 * 
 * Hooks are automatically installed/uninstalled when feature is enabled/disabled
 */
class HookFeature : public Feature {
public:
    HookFeature(const char* name, const char* description)
        : Feature(name, description) {}
    
    virtual ~HookFeature() {
        // Ensure hooks are uninstalled on destruction
        if (m_enabled) {
            UninstallHooks();
        }
    }
    
    bool HasHooks() const override { return true; }
    
protected:
    /// Add a hook to this feature (call in constructor or OnSetup)
    void AddHook(std::unique_ptr<hooks::IHook> hook) {
        m_hooks.push_back(std::move(hook));
    }
    
    /// Called once to setup hooks (before first enable)
    virtual void OnSetup() {}
    
    void OnEnable() override {
        // Setup hooks on first enable
        if (!m_setupDone) {
            OnSetup();
            m_setupDone = true;
        }
        InstallHooks();
    }
    
    void OnDisable() override {
        UninstallHooks();
    }
    
    /// Get hook by index (for derived classes that need access)
    hooks::IHook* GetHook(size_t index) {
        return index < m_hooks.size() ? m_hooks[index].get() : nullptr;
    }
    
private:
    void InstallHooks() {
        for (auto& hook : m_hooks) {
            if (!hook->IsInstalled()) {
                hook->Install();
            }
        }
    }
    
    void UninstallHooks() {
        for (auto& hook : m_hooks) {
            if (hook->IsInstalled()) {
                hook->Uninstall();
            }
        }
    }
    
    std::vector<std::unique_ptr<hooks::IHook>> m_hooks;
    bool m_setupDone = false;
};

} // namespace features
} // namespace trainer

