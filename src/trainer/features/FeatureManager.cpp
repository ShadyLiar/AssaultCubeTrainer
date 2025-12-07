#include "../../../include/trainer/features/FeatureManager.hpp"
#include "../../../include/trainer/utils/Logger.hpp"
#include <cstring>

namespace trainer {
namespace features {

FeatureManager& FeatureManager::Instance()
{
    static FeatureManager instance;
    return instance;
}

void FeatureManager::Register(std::unique_ptr<IFeature> feature)
{
    if (!feature) return;
    
    utils::Logger::Log("[FeatureManager] Registering: %s (Update:%s, UI:%s, Hooks:%s)",
                      feature->GetName(),
                      feature->HasUpdate() ? "yes" : "no",
                      feature->HasUI() ? "yes" : "no",
                      feature->HasHooks() ? "yes" : "no");
    
    IFeature* rawPtr = feature.get();
    
    // Cache updatable reference if supported
    if (feature->HasUpdate()) {
        // Safe cast - we know it implements IUpdatable if HasUpdate() returns true
        IUpdatable* updatable = dynamic_cast<IUpdatable*>(rawPtr);
        if (updatable) {
            m_updatables.push_back({rawPtr, updatable});
        }
    }
    
    m_featureRefs.push_back(rawPtr);
    m_features.push_back(std::move(feature));
}

void FeatureManager::Update(float deltaTime)
{
    // Fast path - iterate only features that support updates
    for (auto& entry : m_updatables) {
        if (entry.feature->IsEnabled()) {
            entry.updatable->Update(deltaTime);
        }
    }
}

IFeature* FeatureManager::GetFeature(const char* name)
{
    for (auto* feature : m_featureRefs) {
        if (std::strcmp(feature->GetName(), name) == 0) {
            return feature;
        }
    }
    return nullptr;
}

bool FeatureManager::SetFeatureEnabled(const char* name, bool enabled)
{
    if (auto* feature = GetFeature(name)) {
        feature->SetEnabled(enabled);
        return true;
    }
    return false;
}

} // namespace features
} // namespace trainer

