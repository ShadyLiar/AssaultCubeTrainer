cmake_minimum_required(VERSION 3.16)
project(trainer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ImGui sources
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/external/imgui")
file(GLOB IMGUI_SOURCES 
    "${IMGUI_DIR}/*.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp"
)

# Detours sources
set(DETOURS_DIR "${CMAKE_SOURCE_DIR}/external/Detours/src")
set(DETOURS_SOURCES
    "${DETOURS_DIR}/detours.cpp"
    "${DETOURS_DIR}/modules.cpp"
    "${DETOURS_DIR}/disasm.cpp"
    "${DETOURS_DIR}/image.cpp"
    "${DETOURS_DIR}/creatwth.cpp"
    "${DETOURS_DIR}/disolx86.cpp"
    "${DETOURS_DIR}/disolx64.cpp"
    "${DETOURS_DIR}/disolia64.cpp"
    "${DETOURS_DIR}/disolarm.cpp"
    "${DETOURS_DIR}/disolarm64.cpp"
)

# ============================================================================
# NEW ARCHITECTURE: Trainer DLL
# ============================================================================

set(TRAINER_SOURCES
    # Core
    src/trainer/core/Application.cpp
    src/trainer/DllMain.cpp
    
    # Hooks
    src/trainer/hooks/HookManager.cpp
    src/trainer/hooks/WglSwapBuffersHook.cpp
    src/trainer/hooks/WndProcHook.cpp
    
    # Input
    src/trainer/input/InputManager.cpp
    src/trainer/input/GameInputBlocker.cpp
    
    # Overlay
    src/trainer/overlay/ImGuiBackend.cpp
    src/trainer/overlay/OverlayController.cpp
    src/trainer/overlay/widgets/MainMenuWidget.cpp
    
    # Features (header-only implementations in impl/)
    src/trainer/features/FeatureManager.cpp
    
    # Game
    src/trainer/game/LocalPlayer.cpp
    src/trainer/game/GameWorld.cpp
    
    # Memory
    src/trainer/memory/InternalMemory.cpp
    src/trainer/memory/PatternScanner.cpp
    
    # Shellcode
    src/trainer/shellcode/ShellCodeBuilder.cpp
    
    # Hooks (additional)
    src/trainer/hooks/MidFunctionHook.cpp
)

add_library(trainer_dll SHARED
    ${TRAINER_SOURCES}
    ${IMGUI_SOURCES}
    ${DETOURS_SOURCES}
)

target_include_directories(trainer_dll PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${DETOURS_DIR}
)

target_link_libraries(trainer_dll PRIVATE
    opengl32
    psapi
)

set_target_properties(trainer_dll PROPERTIES
    OUTPUT_NAME "trainer_overlay"
)

# ============================================================================
# Injector (uses old code for now, can be refactored later)
# ============================================================================

add_executable(injector
    src/injector/main.cpp
    src/core/GameLoader.cpp
    src/core/ExternalChecker.cpp
)

target_include_directories(injector PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ============================================================================
# OLD OVERLAY (kept for reference, can be removed later)
# ============================================================================

# add_library(trainer_overlay_old SHARED
#     src/overlay/dllmain.cpp
#     src/overlay/hooks.cpp
#     src/overlay/gui.cpp
#     src/core/memory.cpp
#     src/objects/GameObject.cpp
#     src/objects/LocalPlayer.cpp
#     ${IMGUI_SOURCES}
#     ${DETOURS_SOURCES}
# )
# 
# target_include_directories(trainer_overlay_old PRIVATE
#     ${CMAKE_CURRENT_SOURCE_DIR}/include
#     ${IMGUI_DIR}
#     ${IMGUI_DIR}/backends
#     ${DETOURS_DIR}
# )
# 
# target_link_libraries(trainer_overlay_old PRIVATE
#     opengl32
# )
