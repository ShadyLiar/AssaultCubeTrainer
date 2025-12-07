#include "../../../include/trainer/input/GameInputBlocker.hpp"
#include "../../../include/trainer/utils/Logger.hpp"

namespace trainer {
namespace input {

GameInputBlocker::GameInputBlocker()
{
}

bool GameInputBlocker::OnInput(UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (!IsBlocking()) {
        return false;
    }
    
    // Only block WM_INPUT (raw input) - this prevents camera movement
    // Regular mouse messages (WM_MOUSEMOVE etc) should go to ImGui first
    if (msg == WM_INPUT) {
        return true;
    }
    
    return false;
}

} // namespace input
} // namespace trainer
