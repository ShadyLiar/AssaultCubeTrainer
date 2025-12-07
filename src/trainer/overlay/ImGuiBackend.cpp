#include "../../../include/trainer/overlay/ImGuiBackend.hpp"
#include "../../../include/trainer/utils/Logger.hpp"
#include <imgui.h>
#include <backends/imgui_impl_win32.h>
#include <backends/imgui_impl_opengl2.h>

// Forward declaration
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace trainer {
namespace overlay {

ImGuiBackend& ImGuiBackend::Instance()
{
    static ImGuiBackend instance;
    return instance;
}

ImGuiBackend::~ImGuiBackend()
{
    Shutdown();
}

bool ImGuiBackend::Initialize(HWND hwnd)
{
    if (m_initialized) return true;
    
    utils::Logger::Log("[ImGuiBackend] Initializing...");
    
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    
    // Setup style
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.1f, 0.15f, 0.95f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(0.2f, 0.2f, 0.3f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.3f, 0.3f, 0.5f, 1.0f);
    
    // Setup platform/renderer backends
    if (!ImGui_ImplWin32_Init(hwnd)) {
        utils::Logger::Log("[ImGuiBackend] ImGui_ImplWin32_Init failed");
        return false;
    }
    
    if (!ImGui_ImplOpenGL2_Init()) {
        utils::Logger::Log("[ImGuiBackend] ImGui_ImplOpenGL2_Init failed");
        ImGui_ImplWin32_Shutdown();
        return false;
    }
    
    m_initialized = true;
    utils::Logger::Log("[ImGuiBackend] Initialized successfully");
    return true;
}

void ImGuiBackend::Shutdown()
{
    if (!m_initialized) return;
    
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    
    m_initialized = false;
}

void ImGuiBackend::BeginFrame()
{
    if (!m_initialized) return;
    
    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void ImGuiBackend::EndFrame()
{
    if (!m_initialized) return;
    
    ImGui::Render();
    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
}

void ImGuiBackend::ProcessInput(UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (!m_initialized) return;
    ImGui_ImplWin32_WndProcHandler(nullptr, msg, wParam, lParam);
}

bool ImGuiBackend::WantCaptureMouse() const
{
    if (!m_initialized) return false;
    return ImGui::GetIO().WantCaptureMouse;
}

bool ImGuiBackend::WantCaptureKeyboard() const
{
    if (!m_initialized) return false;
    return ImGui::GetIO().WantCaptureKeyboard;
}

void ImGuiBackend::SetDrawCursor(bool draw)
{
    if (!m_initialized) return;
    ImGui::GetIO().MouseDrawCursor = draw;
}

} // namespace overlay
} // namespace trainer

