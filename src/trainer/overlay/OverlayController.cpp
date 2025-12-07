#include "../../../include/trainer/overlay/OverlayController.hpp"
#include "../../../include/trainer/overlay/ImGuiBackend.hpp"
#include "../../../include/trainer/utils/Logger.hpp"
#include <imgui.h>

namespace trainer {
namespace overlay {

OverlayController& OverlayController::Instance()
{
    static OverlayController instance;
    return instance;
}

bool OverlayController::Initialize(HWND hwnd)
{
    if (m_initialized) return true;
    
    utils::Logger::Log("[OverlayController] Initializing...");
    
    if (!ImGuiBackend::Instance().Initialize(hwnd)) {
        utils::Logger::Log("[OverlayController] Failed to initialize ImGuiBackend");
        return false;
    }
    
    m_cursor = LoadCursor(NULL, IDC_ARROW);
    m_initialized = true;
    
    utils::Logger::Log("[OverlayController] Initialized successfully");
    return true;
}

void OverlayController::Shutdown()
{
    if (!m_initialized) return;
    
    m_widgets.clear();
    ImGuiBackend::Instance().Shutdown();
    m_initialized = false;
}

void OverlayController::Render()
{
    if (!m_initialized) return;
    
    auto& backend = ImGuiBackend::Instance();
    
    // Update cursor state
    backend.SetDrawCursor(m_visible);
    UpdateCursorState();
    
    backend.BeginFrame();
    
    if (m_visible) {
        // Render all visible widgets
        for (auto& widget : m_widgets) {
            if (widget->IsVisible()) {
                widget->Render();
            }
        }
    }
    
    backend.EndFrame();
}

void OverlayController::AddWidget(std::unique_ptr<IWidget> widget)
{
    if (widget) {
        utils::Logger::Log("[OverlayController] Adding widget: %s", widget->GetName());
        m_widgets.push_back(std::move(widget));
    }
}

void OverlayController::SetVisible(bool visible)
{
    if (m_visible == visible) return;
    
    m_visible = visible;
    utils::Logger::Log("[OverlayController] Visibility changed to: %s", visible ? "true" : "false");
    
    UpdateCursorState();
}

bool OverlayController::OnInput(UINT msg, WPARAM wParam, LPARAM lParam)
{
    // Toggle visibility
    if (msg == WM_KEYDOWN && wParam == m_toggleKey) {
        Toggle();
        return true;
    }
    
    if (!m_visible) {
        return false;
    }
    
    // Pass ALL input to ImGui first
    ImGuiBackend::Instance().ProcessInput(msg, wParam, lParam);
    
    auto& backend = ImGuiBackend::Instance();
    
    // Block mouse messages from game if ImGui wants mouse
    if (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) {
        return backend.WantCaptureMouse();
    }
    
    // Block WM_SETCURSOR when menu is open (prevent game from changing cursor)
    if (msg == WM_SETCURSOR) {
        SetCursor(m_cursor);
        return true;
    }
    
    // Block keyboard if ImGui wants it
    if (msg >= WM_KEYFIRST && msg <= WM_KEYLAST) {
        return backend.WantCaptureKeyboard();
    }
    
    return false;
}

void OverlayController::UpdateCursorState()
{
    if (m_visible) {
        ReleaseCapture();
        ClipCursor(NULL);
        while (ShowCursor(TRUE) < 0) {}
        SetCursor(m_cursor);
    } else {
        while (ShowCursor(FALSE) >= 0) {}
    }
}

} // namespace overlay
} // namespace trainer
