#pragma once

namespace trainer {
namespace features {

/**
 * @brief Minimal feature interface (Interface Segregation)
 * 
 * Only contains what ALL features must have.
 * Additional capabilities are in separate interfaces.
 */
class IFeature {
public:
    virtual ~IFeature() = default;
    
    /// Feature identification
    virtual const char* GetName() const = 0;
    virtual const char* GetDescription() const = 0;
    
    /// State management
    virtual bool IsEnabled() const = 0;
    virtual void SetEnabled(bool enabled) = 0;
    virtual void Toggle() { SetEnabled(!IsEnabled()); }
    
    /// Feature capabilities (for optimized dispatch, avoids dynamic_cast)
    virtual bool HasUpdate() const { return false; }
    virtual bool HasUI() const { return false; }
    virtual bool HasHooks() const { return false; }
};

} // namespace features
} // namespace trainer

