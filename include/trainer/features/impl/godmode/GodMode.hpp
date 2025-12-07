#pragma once

#include "../../base/StrategyFeature.hpp"
#include "GodModeMemory.hpp"
#include "GodModeHook.hpp"

namespace trainer {
namespace features {

/**
 * @brief God Mode feature with multiple implementation strategies
 * 
 * Strategies:
 * 1. Memory - continuously writes max health (simple)
 * 2. Hook - patches damage function (cleaner)
 */
class GodMode : public StrategyFeature {
public:
    GodMode() : StrategyFeature("God Mode", "Prevents death by blocking or ignoring damage") {
        // Add available strategies
        AddStrategy(std::make_unique<GodModeMemory>());
        AddStrategy(std::make_unique<GodModeHook>());
    }
};

} // namespace features
} // namespace trainer

