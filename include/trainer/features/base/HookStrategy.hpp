#pragma once

#include "../interfaces/IFeatureStrategy.hpp"
#include "../../hooks/IHook.hpp"
#include "../../utils/Logger.hpp"
#include <vector>
#include <memory>

namespace trainer {
namespace features {

/**
 * @brief Base class for hook-based strategies
 * 
 * Manages hook lifecycle automatically
 */
class HookStrategy : public IFeatureStrategy {
public:
    HookStrategy(const char* name, const char* description)
        : m_name(name), m_description(description) {}
    
    virtual ~HookStrategy() {
        OnDeactivate();
    }
    
    const char* GetName() const override { return m_name.c_str(); }
    const char* GetDescription() const override { return m_description.c_str(); }
    Type GetType() const override { return Type::Hook; }
    
    bool OnActivate() override {
        // Setup hooks on first activation
        if (!m_setupDone) {
            SetupHooks();
            m_setupDone = true;
        }
        
        // Install all hooks
        bool allInstalled = true;
        for (auto& hook : m_hooks) {
            if (!hook->Install()) {
                utils::Logger::Log("[HookStrategy] Failed to install hook: %s", hook->GetName());
                allInstalled = false;
            }
        }
        return allInstalled;
    }
    
    void OnDeactivate() override {
        for (auto& hook : m_hooks) {
            if (hook->IsInstalled()) {
                hook->Uninstall();
            }
        }
    }
    
    bool IsWorking() const override {
        for (auto& hook : m_hooks) {
            if (!hook->IsInstalled()) {
                return false;
            }
        }
        return !m_hooks.empty();
    }
    
protected:
    /// Override to add hooks
    virtual void SetupHooks() = 0;
    
    /// Add a hook
    void AddHook(std::unique_ptr<hooks::IHook> hook) {
        m_hooks.push_back(std::move(hook));
    }
    
    std::string m_name;
    std::string m_description;
    std::vector<std::unique_ptr<hooks::IHook>> m_hooks;
    bool m_setupDone = false;
};

} // namespace features
} // namespace trainer

