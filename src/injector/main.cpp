#include <windows.h>
#include <iostream>
#include <string>
#include <iomanip>
#include "../../include/externaltrainer/core/GameLoader.hpp"
#include "../../include/externaltrainer/utils/config.hpp"
#include "../../include/externaltrainer/utils/LoaderLogger.hpp"

using namespace externaltrainer::core;
using namespace externaltrainer::config;
using namespace externaltrainer;

void ClearLine() {
    std::cout << "\r" << std::string(80, ' ') << "\r" << std::flush;
}

void PrintHeader() {
    system("cls");
    std::cout << "\n";
    std::cout << "  ========================================\n";
    std::cout << "    " << game::GAME_TITLE << " Trainer - Loader\n";
    std::cout << "  ========================================\n";
    std::cout << "\n";
}

void PrintStep(int step, int total, const std::string& title, bool inProgress = false) {
    std::cout << "  [" << step << "/" << total << "] " << title;
    if (inProgress) {
        std::cout << "...";
    }
    std::cout << std::endl;
}

void UpdateProgress(const std::string& message) {
    ClearLine();
    std::cout << "      > " << message << std::flush;
}

void PrintSuccess(const std::string& message) {
    std::cout << "\n      ✓ " << message << std::endl;
}

void PrintError(const std::string& message) {
    std::cout << "\n      ✗ " << message << std::endl;
}

int main(int argc, char* argv[])
{
    SetConsoleOutputCP(CP_UTF8);
    
    PrintHeader();

    // Get injector directory and construct paths
    char szExePath[MAX_PATH];
    GetModuleFileNameA(NULL, szExePath, MAX_PATH);
    std::string exePath = szExePath;
    std::string exeDir = exePath.substr(0, exePath.find_last_of("\\/"));
    
    // DLL path
    std::string dllPath = exeDir + "\\trainer_overlay.dll";
    
    // Game path from config
    std::string gamePath = game::GAME_PATH;
    
    // Initialize loader logger
    std::string loaderLogPath = exeDir + "\\loader_log.txt";
    LoaderLogger::Init(loaderLogPath);
    LoaderLogger::Log("Injector started");
    LoaderLogger::Log("DLL path: %s", dllPath.c_str());
    LoaderLogger::Log("Game path: %s", gamePath.c_str());

    // Ask user to start the game manually before continuing
    std::cout << "\nPlease start the game manually (ac_client.exe), join a match and spawn in-game." << std::endl;
    std::cout << "Press ENTER when the game is running and you are spawned..." << std::endl;
    std::cin.get();
    
    // Step 1: Check DLL
    PrintStep(1, 5, "Checking DLL");
    std::cout << "      Path: " << dllPath << std::endl;
    
    if (GetFileAttributesA(dllPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        PrintError("trainer_overlay.dll not found!");
        std::cerr << "\n  Make sure trainer_overlay.dll is in the same folder as injector.exe" << std::endl;
        std::cout << "\n  Press any key to exit...";
        std::cin.get();
        return 1;
    }
    PrintSuccess("DLL found");
    
    // Step 2: Check game
    PrintStep(2, 5, "Checking game");
    std::cout << "      Path: " << gamePath << std::endl;
    
    if (GetFileAttributesA(gamePath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        PrintError("Game not found at default location!");
        std::cout << "\n  Please enter the full path to " << game::PROCESS_NAME << ": ";
        std::getline(std::cin, gamePath);
        
        if (GetFileAttributesA(gamePath.c_str()) == INVALID_FILE_ATTRIBUTES) {
            PrintError("Game not found at specified path!");
            std::cout << "\n  Press any key to exit...";
            std::cin.get();
            return 1;
        }
    }
    PrintSuccess("Game found");
    
    std::cout << "\n";
    
    // Step 3-5: Launch and inject with progress tracking
    GameLoader loader(gamePath, game::PROCESS_NAME);
    
    bool success = loader.LaunchAndInject(dllPath, 
        [](GameLoader::State state, const std::string& message) {
            switch (state) {
                case GameLoader::State::LAUNCHING_GAME:
                    if (message.find("started") != std::string::npos) {
                        PrintStep(3, 5, "Launching game");
                        PrintSuccess(message);
                    }
                    break;
                    
                case GameLoader::State::WAITING_FOR_PROCESS:
                    if (message.find("found") != std::string::npos) {
                        PrintStep(3, 5, "Waiting for game process");
                        PrintSuccess(message);
                    } else {
                        UpdateProgress(message);
                    }
                    break;
                    
                case GameLoader::State::WAITING_FOR_WINDOW:
                    if (message.find("found") != std::string::npos) {
                        std::cout << std::endl;
                        PrintStep(4, 5, "Waiting for game window");
                        PrintSuccess(message);
                    } else {
                        UpdateProgress(message);
                    }
                    break;
                    
                case GameLoader::State::WAITING_FOR_MODULES:
                    if (message.find("loaded") != std::string::npos) {
                        std::cout << std::endl;
                        PrintStep(4, 5, "Waiting for game modules");
                        PrintSuccess(message);
                    } else {
                        UpdateProgress(message);
                    }
                    break;
                    
                case GameLoader::State::READY_TO_INJECT:
                    std::cout << std::endl;
                    PrintSuccess(message);
                    std::cout << std::endl;
                    break;
                    
                case GameLoader::State::INJECTING:
                    PrintStep(5, 5, "Injecting DLL");
                    UpdateProgress(message);
                    break;
                    
                case GameLoader::State::COMPLETED:
                    std::cout << std::endl;
                    PrintSuccess(message);
                    break;
                    
                case GameLoader::State::FAILED:
                    std::cout << std::endl;
                    PrintError(message);
                    break;
                    
                default:
                    break;
            }
        }
    );

    std::cout << "\n";
    
    if (success) {
        std::cout << "  ========================================\n";
        std::cout << "    SUCCESS! Trainer injected!\n";
        std::cout << "  ========================================\n";
        std::cout << "\n";
        std::cout << "  Press INSERT in-game to toggle the menu.\n";
        std::cout << "\n";
        std::cout << "  Log file: " << exeDir << "\\trainer_log.txt\n";
        std::cout << "  (You should see a message box confirming DLL loaded)\n";
        std::cout << "\n";
        return 0; // auto-close on success
    } else {
        std::cout << "  ========================================\n";
        std::cout << "    FAILED! Injection failed!\n";
        std::cout << "  ========================================\n";
        std::cout << "\n";
        std::cout << "  Error: " << loader.GetLastError() << "\n";
        std::cout << "  Log file: " << exeDir << "\\trainer_log.txt\n";
        std::cout << "\n";
    }

    // auto-close even on failure (return code signals status)
    return success ? 0 : 1;
}
