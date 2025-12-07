#include "../../../include/trainer/input/InputManager.hpp"
#include <algorithm>

namespace trainer {
namespace input {

InputManager& InputManager::Instance()
{
    static InputManager instance;
    return instance;
}

void InputManager::AddListener(IInputListener* listener)
{
    if (listener) {
        m_listeners.push_back(listener);
        SortListeners();
    }
}

void InputManager::RemoveListener(IInputListener* listener)
{
    m_listeners.erase(
        std::remove(m_listeners.begin(), m_listeners.end(), listener),
        m_listeners.end()
    );
}

bool InputManager::ProcessInput(UINT msg, WPARAM wParam, LPARAM lParam)
{
    // Higher priority listeners process first
    for (auto* listener : m_listeners) {
        if (listener->OnInput(msg, wParam, lParam)) {
            return true; // Message consumed
        }
    }
    return false;
}

void InputManager::SortListeners()
{
    std::sort(m_listeners.begin(), m_listeners.end(),
        [](IInputListener* a, IInputListener* b) {
            return a->GetPriority() > b->GetPriority();
        }
    );
}

} // namespace input
} // namespace trainer

