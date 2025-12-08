#pragma once

#include "../../base/StrategyFeature.hpp"
#include "ZeroSpawnHook.hpp"
#include <memory>

namespace trainer {
namespace features {

/**
 * @brief Zero Spawn feature - spawns all players at coordinates (0, 0, 0)
 * 
 * This is an exploit that hooks the spawn position calculation
 * and forces all coordinates to zero.
 */
class ZeroSpawn : public StrategyFeature {
public:
    ZeroSpawn() 
        : StrategyFeature("Zero Spawn", "Forces all players to spawn at (0, 0, 0)") 
    {
        // Hook-based is the only strategy for this exploit
        AddStrategy(std::make_unique<ZeroSpawnHook>());
    }
};

} // namespace features
} // namespace trainer

