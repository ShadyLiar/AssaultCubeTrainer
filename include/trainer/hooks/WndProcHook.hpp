#pragma once

#include "IHook.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <functional>

namespace trainer {
namespace hooks {

/**
 * @brief Hook for window procedure (input handling)
 * 
 * Single Responsibility: only hooks WndProc
 * Uses callback for input processing (Dependency Inversion)
 */
class WndProcHook : public IHook {
public:
    /// Returns true if message should be blocked from game
    using InputCallback = std::function<bool(UINT msg, WPARAM wParam, LPARAM lParam)>;
    
    WndProcHook();
    ~WndProcHook() override;
    
    bool Install() override;
    void Uninstall() override;
    bool IsInstalled() const override { return m_installed; }
    const char* GetName() const override { return "WndProcHook"; }
    
    /// Set the game window to hook
    void SetTargetWindow(HWND hwnd) { m_targetWindow = hwnd; }
    
    /// Get the hooked window
    HWND GetWindow() const { return m_targetWindow; }
    
    /// Set callback for input processing
    void SetInputCallback(InputCallback callback) { m_inputCallback = callback; }
    
private:
    static LRESULT WINAPI HookedWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    
    using WndProcFunc = LRESULT(WINAPI*)(HWND, UINT, WPARAM, LPARAM);
    static WndProcFunc s_original;
    static WndProcHook* s_instance;
    
    HWND m_targetWindow = nullptr;
    InputCallback m_inputCallback;
    bool m_installed = false;
};

} // namespace hooks
} // namespace trainer

