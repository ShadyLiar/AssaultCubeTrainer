#include "../../../include/trainer/hooks/HookManager.hpp"
#include "../../../include/trainer/utils/Logger.hpp"
#include <cstring>

namespace trainer {
namespace hooks {

HookManager& HookManager::Instance()
{
    static HookManager instance;
    return instance;
}

HookManager::~HookManager()
{
    UninstallAll();
}

void HookManager::Register(std::unique_ptr<IHook> hook)
{
    if (hook) {
        utils::Logger::Log("[HookManager] Registering hook: %s", hook->GetName());
        m_hooks.push_back(std::move(hook));
    }
}

bool HookManager::InstallAll()
{
    utils::Logger::Log("[HookManager] Installing %zu hooks...", m_hooks.size());
    
    for (auto& hook : m_hooks) {
        if (!hook->Install()) {
            utils::Logger::Log("[HookManager] Failed to install hook: %s", hook->GetName());
            return false;
        }
        utils::Logger::Log("[HookManager] Installed hook: %s", hook->GetName());
    }
    
    utils::Logger::Log("[HookManager] All hooks installed successfully");
    return true;
}

void HookManager::UninstallAll()
{
    utils::Logger::Log("[HookManager] Uninstalling all hooks...");
    
    // Uninstall in reverse order
    for (auto it = m_hooks.rbegin(); it != m_hooks.rend(); ++it) {
        if ((*it)->IsInstalled()) {
            (*it)->Uninstall();
            utils::Logger::Log("[HookManager] Uninstalled hook: %s", (*it)->GetName());
        }
    }
}

IHook* HookManager::GetHook(const char* name)
{
    for (auto& hook : m_hooks) {
        if (std::strcmp(hook->GetName(), name) == 0) {
            return hook.get();
        }
    }
    return nullptr;
}

} // namespace hooks
} // namespace trainer

