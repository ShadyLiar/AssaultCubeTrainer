#include "../../../include/trainer/hooks/WndProcHook.hpp"
#include "../../../include/trainer/utils/Logger.hpp"

namespace trainer {
namespace hooks {

WndProcHook::WndProcFunc WndProcHook::s_original = nullptr;
WndProcHook* WndProcHook::s_instance = nullptr;

WndProcHook::WndProcHook()
{
    s_instance = this;
}

WndProcHook::~WndProcHook()
{
    Uninstall();
    s_instance = nullptr;
}

bool WndProcHook::Install()
{
    if (m_installed) return true;
    
    if (!m_targetWindow) {
        utils::Logger::Log("[WndProcHook] No target window set");
        return false;
    }
    
    s_original = (WndProcFunc)SetWindowLongPtrA(m_targetWindow, GWLP_WNDPROC, (LONG_PTR)HookedWndProc);
    if (!s_original) {
        utils::Logger::Log("[WndProcHook] SetWindowLongPtrA failed");
        return false;
    }
    
    m_installed = true;
    return true;
}

void WndProcHook::Uninstall()
{
    if (!m_installed) return;
    
    if (m_targetWindow && s_original) {
        SetWindowLongPtrA(m_targetWindow, GWLP_WNDPROC, (LONG_PTR)s_original);
    }
    
    m_installed = false;
}

LRESULT WINAPI WndProcHook::HookedWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (s_instance && s_instance->m_inputCallback) {
        if (s_instance->m_inputCallback(uMsg, wParam, lParam)) {
            return 0; // Block message from reaching game
        }
    }
    
    return CallWindowProcA(s_original, hWnd, uMsg, wParam, lParam);
}

} // namespace hooks
} // namespace trainer

