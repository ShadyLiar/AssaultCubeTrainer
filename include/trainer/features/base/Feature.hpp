#pragma once

#include "../interfaces/IFeature.hpp"
#include "../interfaces/IUpdatable.hpp"
#include "../interfaces/IRenderable.hpp"
#include <string>

namespace trainer {
namespace features {

/**
 * @brief Base class for simple features (memory manipulation)
 * 
 * Implements common functionality for features that:
 * - Have per-frame updates
 * - May have custom UI
 * - Don't need hooks
 * 
 * Single Responsibility: base feature lifecycle
 */
class Feature : public IFeature, public IUpdatable, public IRenderable {
public:
    Feature(const char* name, const char* description)
        : m_name(name), m_description(description) {}
    
    virtual ~Feature() = default;
    
    // IFeature implementation
    const char* GetName() const override { return m_name.c_str(); }
    const char* GetDescription() const override { return m_description.c_str(); }
    bool IsEnabled() const override { return m_enabled; }
    
    void SetEnabled(bool enabled) override {
        if (m_enabled != enabled) {
            m_enabled = enabled;
            if (enabled) {
                OnEnable();
            } else {
                OnDisable();
            }
        }
    }
    
    // Capabilities
    bool HasUpdate() const override { return true; }
    bool HasUI() const override { return true; }
    bool HasHooks() const override { return false; }
    
    // IUpdatable - default empty, override in derived
    void Update(float deltaTime) override {}
    
    // IRenderable - default empty, override in derived
    void RenderUI() override {}
    
protected:
    /// Called when feature is enabled
    virtual void OnEnable() {}
    
    /// Called when feature is disabled
    virtual void OnDisable() {}
    
    bool m_enabled = false;
    std::string m_name;
    std::string m_description;
};

} // namespace features
} // namespace trainer

