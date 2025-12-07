#pragma once

namespace trainer {
namespace features {

/**
 * @brief Interface for features that need per-frame updates
 * 
 * Interface Segregation: separated from IFeature
 * Not all features need updates (e.g., pure hook features)
 */
class IUpdatable {
public:
    virtual ~IUpdatable() = default;
    
    /// Called each frame when feature is enabled
    virtual void Update(float deltaTime) = 0;
};

} // namespace features
} // namespace trainer

