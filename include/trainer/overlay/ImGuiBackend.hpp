#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace trainer {
namespace overlay {

/**
 * @brief Manages ImGui initialization and rendering
 * 
 * Single Responsibility: only ImGui backend management
 */
class ImGuiBackend {
public:
    static ImGuiBackend& Instance();
    
    /// Initialize ImGui with the given window
    bool Initialize(HWND hwnd);
    
    /// Shutdown ImGui
    void Shutdown();
    
    /// Begin a new frame
    void BeginFrame();
    
    /// End frame and render
    void EndFrame();
    
    /// Process a Windows message for ImGui
    void ProcessInput(UINT msg, WPARAM wParam, LPARAM lParam);
    
    /// Check if initialized
    bool IsInitialized() const { return m_initialized; }
    
    /// Check if ImGui wants to capture mouse
    bool WantCaptureMouse() const;
    
    /// Check if ImGui wants to capture keyboard
    bool WantCaptureKeyboard() const;
    
    /// Set whether to draw ImGui cursor
    void SetDrawCursor(bool draw);
    
private:
    ImGuiBackend() = default;
    ~ImGuiBackend();
    
    bool m_initialized = false;
};

} // namespace overlay
} // namespace trainer

