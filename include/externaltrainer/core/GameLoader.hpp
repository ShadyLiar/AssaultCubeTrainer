#pragma once

#include <windows.h>
#include <string>
#include <functional>

namespace externaltrainer {
namespace core {

/**
 * Professional game loader with state tracking and async checks
 */
class GameLoader {
public:
    enum class State {
        IDLE,
        LAUNCHING_GAME,
        WAITING_FOR_PROCESS,
        WAITING_FOR_WINDOW,
        WAITING_FOR_MODULES,
        READY_TO_INJECT,
        INJECTING,
        COMPLETED,
        FAILED
    };

    using ProgressCallback = std::function<void(State, const std::string&)>;

    GameLoader(const std::string& gamePath, const std::string& processName);
    ~GameLoader();

    // Main workflow
    bool LaunchAndInject(const std::string& dllPath, ProgressCallback callback = nullptr);

    // Individual steps (for manual control)
    bool LaunchGame(); // will start game with correct working directory
    bool WaitForProcess(int timeoutSeconds = 30);
    bool WaitForWindow(int timeoutSeconds = 30);
    bool WaitForModules(int timeoutSeconds = 30);
    bool InjectDLL(const std::string& dllPath);

    // Status checks
    bool IsGameRunning() const;
    DWORD GetGameProcessId() const;
    HWND GetGameWindow() const;
    State GetState() const { return m_state; }
    std::string GetLastError() const { return m_lastError; }

private:
    void SetState(State state, const std::string& message = "");
    void SetError(const std::string& error);

    std::string m_gamePath;
    std::string m_processName;
    DWORD m_processId;
    HANDLE m_hProcess;
    HWND m_hWindow;
    State m_state;
    std::string m_lastError;
    ProgressCallback m_callback;
};

} // namespace core
} // namespace externaltrainer
