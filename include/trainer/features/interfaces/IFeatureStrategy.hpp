#pragma once

#include <string>

namespace trainer {
namespace features {

/**
 * @brief Strategy interface for feature implementations
 * 
 * Strategy Pattern: allows multiple implementations of the same feature
 * Single Responsibility: only the implementation logic
 */
class IFeatureStrategy {
public:
    virtual ~IFeatureStrategy() = default;
    
    /// Strategy identification
    virtual const char* GetName() const = 0;
    virtual const char* GetDescription() const = 0;
    
    /// Strategy type
    enum class Type {
        Memory,     // Memory manipulation (per-frame)
        Hook,       // Hook-based (one-time setup)
        Hybrid      // Both
    };
    virtual Type GetType() const = 0;
    
    /// Lifecycle
    virtual bool OnActivate() = 0;   // Called when strategy becomes active
    virtual void OnDeactivate() = 0; // Called when strategy is deactivated
    
    /// Per-frame update (for Memory/Hybrid strategies)
    virtual void Update(float deltaTime) {}
    
    /// Render strategy-specific UI
    virtual void RenderUI() {}
    
    /// Check if strategy is currently active and working
    virtual bool IsWorking() const { return true; }
};

} // namespace features
} // namespace trainer

