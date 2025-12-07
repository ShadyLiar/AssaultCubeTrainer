#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace trainer {
namespace core {

/**
 * @brief Main application class - orchestrates all subsystems
 * 
 * Dependency Inversion: uses interfaces for all subsystems
 * Single Responsibility: only orchestration and lifecycle
 */
class Application {
public:
    static Application& Instance();
    
    /// Initialize all subsystems
    bool Initialize();
    
    /// Shutdown all subsystems
    void Shutdown();
    
    /// Request detach (unload DLL from game)
    void RequestDetach();
    
    /// Check if detach was requested
    bool IsDetachRequested() const { return m_detachRequested; }
    
    /// Set the DLL module handle (called from DllMain)
    void SetModuleHandle(HMODULE hModule) { m_hModule = hModule; }
    
    /// Check if initialized
    bool IsInitialized() const { return m_initialized; }
    
    /// Get game window
    HWND GetGameWindow() const { return m_gameWindow; }
    
private:
    Application() = default;
    ~Application();
    
    bool FindGameWindow();
    void SetupHooks();
    void SetupInput();
    void SetupOverlay();
    void SetupFeatures();
    
    /// Called each frame (from render hook)
    void OnFrame();
    
    /// Called on input (from WndProc hook)
    bool OnInput(UINT msg, WPARAM wParam, LPARAM lParam);
    
    /// Perform actual detach (called from separate thread)
    static DWORD WINAPI DetachThread(LPVOID lpParam);
    
    HWND m_gameWindow = nullptr;
    HMODULE m_hModule = nullptr;
    bool m_initialized = false;
    bool m_detachRequested = false;
    LARGE_INTEGER m_lastFrameTime = {};
    LARGE_INTEGER m_frequency = {};
    
    friend class ApplicationAccessor; // For hook callbacks
};

} // namespace core
} // namespace trainer
