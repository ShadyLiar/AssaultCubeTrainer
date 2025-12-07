#pragma once

namespace trainer {
namespace features {

/**
 * @brief Interface for features with custom UI
 * 
 * Interface Segregation: separated from IFeature
 * Not all features need custom UI rendering
 */
class IRenderable {
public:
    virtual ~IRenderable() = default;
    
    /// Render feature-specific UI (called in ImGui context)
    virtual void RenderUI() = 0;
};

} // namespace features
} // namespace trainer

