#pragma once

#include "interfaces/IFeature.hpp"
#include "interfaces/IUpdatable.hpp"
#include "interfaces/IRenderable.hpp"
#include <vector>
#include <memory>

namespace trainer {
namespace features {

/**
 * @brief Optimized feature manager
 * 
 * Single Responsibility: feature lifecycle and dispatch
 * Open/Closed: add features without modifying manager
 * 
 * Performance optimization:
 * - Uses capability flags instead of dynamic_cast
 * - Caches updatable/renderable features for fast iteration
 */
class FeatureManager {
public:
    static FeatureManager& Instance();
    
    /// Register a feature
    void Register(std::unique_ptr<IFeature> feature);
    
    /// Update all enabled features that support updates
    void Update(float deltaTime);
    
    /// Get all features (for UI listing)
    const std::vector<IFeature*>& GetFeatures() const { return m_featureRefs; }
    
    /// Get a feature by name
    IFeature* GetFeature(const char* name);
    
    /// Enable/disable a feature by name
    bool SetFeatureEnabled(const char* name, bool enabled);
    
private:
    FeatureManager() = default;
    
    // Ownership
    std::vector<std::unique_ptr<IFeature>> m_features;
    
    // Fast access references
    std::vector<IFeature*> m_featureRefs;
    
    // Cached updatable features (avoid runtime checks)
    struct UpdatableEntry {
        IFeature* feature;
        IUpdatable* updatable;
    };
    std::vector<UpdatableEntry> m_updatables;
};

} // namespace features
} // namespace trainer
