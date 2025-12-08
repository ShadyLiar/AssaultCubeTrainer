#pragma once

#include "../../base/HookStrategy.hpp"
#include "../../../memory/InternalMemory.hpp"
#include "../../../shellcode/ShellCodeBuilder.hpp"
#include "../../../utils/Offsets.hpp"
#include "../../../utils/Logger.hpp"
#include <cstring>

namespace trainer {
namespace features {

/**
 * @brief Hook-based Zero Spawn - patches spawn coordinate functions
 * 
 * Hooks three locations in the spawn function:
 * - +2642A: fstp dword ptr [ebp+04] (X coordinate)
 * - +26439: fstp dword ptr [ebp+08] (Y coordinate)
 * - +26448: fstp dword ptr [ebp+0C] (Z coordinate)
 * 
 * Each hook:
 * 1. Pops the FPU stack (fstp st(0))
 * 2. Writes 0 to the coordinate
 * 3. Continues original code
 */
class ZeroSpawnHook : public HookStrategy {
public:
    ZeroSpawnHook() 
        : HookStrategy("Spawn Position Hook", "Hooks spawn to force coords to (0,0,0)") 
    {}
    
    ~ZeroSpawnHook() override {
        OnDeactivate();
        CleanupTrampolines();
    }
    
    void RenderUI() override {
        if (s_playersSpawned > 0) {
            ImGui::Text("Players spawned at zero: %d", s_playersSpawned);
        }
    }
    
protected:
    void SetupHooks() override {}
    
    bool OnActivate() override {
        return InstallAllHooks();
    }
    
    void OnDeactivate() override {
        UninstallAllHooks();
    }
    
    bool IsWorking() const override {
        return s_hookXInstalled && s_hookYInstalled && s_hookZInstalled;
    }
    
private:
    // Hook X (position X coordinate)
    static inline void* s_trampolineX = nullptr;
    static inline uint8_t s_originalBytesX[7] = {0};
    static inline uintptr_t s_hookAddressX = 0;
    static inline bool s_hookXInstalled = false;
    
    // Hook Y (position Y coordinate)
    static inline void* s_trampolineY = nullptr;
    static inline uint8_t s_originalBytesY[7] = {0};
    static inline uintptr_t s_hookAddressY = 0;
    static inline bool s_hookYInstalled = false;
    
    // Hook Z (position Z coordinate)
    static inline void* s_trampolineZ = nullptr;
    static inline uint8_t s_originalBytesZ[7] = {0};
    static inline uintptr_t s_hookAddressZ = 0;
    static inline bool s_hookZInstalled = false;
    
    static inline int s_playersSpawned = 0;
    
    bool InstallAllHooks() {
        if (s_hookXInstalled && s_hookYInstalled && s_hookZInstalled) return true;
        
        auto& mem = memory::InternalMemory::Instance();
        uintptr_t moduleBase = mem.GetModuleBase();
        
        utils::Logger::Log("[ZeroSpawn] Module base: 0x%X", moduleBase);
        
        // Install all three hooks
        if (!InstallHookX(moduleBase)) {
            utils::Logger::Log("[ZeroSpawn] Failed to install X hook");
            return false;
        }
        
        if (!InstallHookY(moduleBase)) {
            utils::Logger::Log("[ZeroSpawn] Failed to install Y hook");
            UninstallHookX();
            return false;
        }
        
        if (!InstallHookZ(moduleBase)) {
            utils::Logger::Log("[ZeroSpawn] Failed to install Z hook");
            UninstallHookX();
            UninstallHookY();
            return false;
        }
        
        utils::Logger::Log("[ZeroSpawn] All hooks installed successfully");
        return true;
    }
    
    void UninstallAllHooks() {
        UninstallHookX();
        UninstallHookY();
        UninstallHookZ();
        s_playersSpawned = 0;
        utils::Logger::Log("[ZeroSpawn] All hooks uninstalled");
    }
    
    void CleanupTrampolines() {
        if (s_trampolineX) { VirtualFree(s_trampolineX, 0, MEM_RELEASE); s_trampolineX = nullptr; }
        if (s_trampolineY) { VirtualFree(s_trampolineY, 0, MEM_RELEASE); s_trampolineY = nullptr; }
        if (s_trampolineZ) { VirtualFree(s_trampolineZ, 0, MEM_RELEASE); s_trampolineZ = nullptr; }
    }
    
    // ========================================================================
    // Hook X - Spawn X coordinate
    // Original: fstp dword ptr [ebp+04]; movsx edx,word ptr [eax+02]
    // ========================================================================
    
    bool InstallHookX(uintptr_t moduleBase) {
        s_hookAddressX = moduleBase + offsets::functions::SPAWN_SET_X;
        uintptr_t returnAddress = s_hookAddressX + 7;
        
        // Save original bytes (7 bytes: fstp + movsx)
        std::memcpy(s_originalBytesX, reinterpret_cast<void*>(s_hookAddressX), 7);
        
        // Allocate trampoline
        s_trampolineX = VirtualAlloc(nullptr, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!s_trampolineX) return false;
        
        // Build trampoline:
        // fstp st(0)              ; Pop FPU stack (D9 D8)
        // mov dword [ebp+04], 0   ; Set X to 0 (C7 45 04 00 00 00 00)
        // inc [playersSpawned]    ; Counter (only on X hook)
        // movsx edx, [eax+02]     ; Original bytes we overwrote (0F BF 50 02)
        // jmp return
        
        using namespace shellcode;
        ShellCodeBuilder builder;
        
        uintptr_t counterAddr = reinterpret_cast<uintptr_t>(&s_playersSpawned);
        
        builder
            // Pop FPU stack without storing
            .fstp(FpuReg::ST0)
            // Set X coordinate to 0
            .mov(Mem(Reg::EBP, 0x04), static_cast<uint32_t>(0), MemSize::Dword)
            // Increment counter
            .inc(Mem::Abs(static_cast<uint32_t>(counterAddr)))
            // Original: movsx edx, word ptr [eax+02]
            .db({0x0F, 0xBF, 0x50, 0x02});
        
        // Build and copy to trampoline
        std::vector<uint8_t> code = builder.db(0xE9).dd(0).build();
        std::memcpy(s_trampolineX, code.data(), code.size());
        
        // Fix up JMP address
        size_t jmpOffset = code.size() - 4;
        uint8_t* trampolinePtr = reinterpret_cast<uint8_t*>(s_trampolineX);
        uintptr_t jmpFrom = reinterpret_cast<uintptr_t>(trampolinePtr + code.size());
        *reinterpret_cast<int32_t*>(trampolinePtr + jmpOffset) = 
            static_cast<int32_t>(returnAddress - jmpFrom);
        
        // Write JMP to trampoline
        return WriteHook(s_hookAddressX, s_trampolineX, 7, s_hookXInstalled);
    }
    
    void UninstallHookX() {
        if (!s_hookXInstalled) return;
        s_hookXInstalled = false;
        RestoreOriginalBytes(s_hookAddressX, s_originalBytesX, 7);
        Sleep(10);
        if (s_trampolineX) { VirtualFree(s_trampolineX, 0, MEM_RELEASE); s_trampolineX = nullptr; }
    }
    
    // ========================================================================
    // Hook Y - Spawn Y coordinate
    // Original: fstp dword ptr [ebp+08]; movsx ecx,word ptr [eax+04]
    // ========================================================================
    
    bool InstallHookY(uintptr_t moduleBase) {
        s_hookAddressY = moduleBase + offsets::functions::SPAWN_SET_Y;
        uintptr_t returnAddress = s_hookAddressY + 7;
        
        std::memcpy(s_originalBytesY, reinterpret_cast<void*>(s_hookAddressY), 7);
        
        s_trampolineY = VirtualAlloc(nullptr, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!s_trampolineY) return false;
        
        using namespace shellcode;
        ShellCodeBuilder builder;
        
        builder
            .fstp(FpuReg::ST0)
            .mov(Mem(Reg::EBP, 0x08), static_cast<uint32_t>(0), MemSize::Dword)
            // Original: movsx ecx, word ptr [eax+04]
            .db({0x0F, 0xBF, 0x48, 0x04});
        
        std::vector<uint8_t> code = builder.db(0xE9).dd(0).build();
        std::memcpy(s_trampolineY, code.data(), code.size());
        
        size_t jmpOffset = code.size() - 4;
        uint8_t* trampolinePtr = reinterpret_cast<uint8_t*>(s_trampolineY);
        uintptr_t jmpFrom = reinterpret_cast<uintptr_t>(trampolinePtr + code.size());
        *reinterpret_cast<int32_t*>(trampolinePtr + jmpOffset) = 
            static_cast<int32_t>(returnAddress - jmpFrom);
        
        return WriteHook(s_hookAddressY, s_trampolineY, 7, s_hookYInstalled);
    }
    
    void UninstallHookY() {
        if (!s_hookYInstalled) return;
        s_hookYInstalled = false;
        RestoreOriginalBytes(s_hookAddressY, s_originalBytesY, 7);
        Sleep(10);
        if (s_trampolineY) { VirtualFree(s_trampolineY, 0, MEM_RELEASE); s_trampolineY = nullptr; }
    }
    
    // ========================================================================
    // Hook Z - Spawn Z coordinate  
    // Original: fstp dword ptr [ebp+0C]; movsx edx,word ptr [eax+06]
    // ========================================================================
    
    bool InstallHookZ(uintptr_t moduleBase) {
        s_hookAddressZ = moduleBase + offsets::functions::SPAWN_SET_Z;
        uintptr_t returnAddress = s_hookAddressZ + 7;
        
        std::memcpy(s_originalBytesZ, reinterpret_cast<void*>(s_hookAddressZ), 7);
        
        s_trampolineZ = VirtualAlloc(nullptr, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!s_trampolineZ) return false;
        
        using namespace shellcode;
        ShellCodeBuilder builder;
        
        builder
            .fstp(FpuReg::ST0)
            .mov(Mem(Reg::EBP, 0x0C), static_cast<uint32_t>(0), MemSize::Dword)
            // Original: movsx edx, word ptr [eax+06]
            .db({0x0F, 0xBF, 0x50, 0x06});
        
        std::vector<uint8_t> code = builder.db(0xE9).dd(0).build();
        std::memcpy(s_trampolineZ, code.data(), code.size());
        
        size_t jmpOffset = code.size() - 4;
        uint8_t* trampolinePtr = reinterpret_cast<uint8_t*>(s_trampolineZ);
        uintptr_t jmpFrom = reinterpret_cast<uintptr_t>(trampolinePtr + code.size());
        *reinterpret_cast<int32_t*>(trampolinePtr + jmpOffset) = 
            static_cast<int32_t>(returnAddress - jmpFrom);
        
        return WriteHook(s_hookAddressZ, s_trampolineZ, 7, s_hookZInstalled);
    }
    
    void UninstallHookZ() {
        if (!s_hookZInstalled) return;
        s_hookZInstalled = false;
        RestoreOriginalBytes(s_hookAddressZ, s_originalBytesZ, 7);
        Sleep(10);
        if (s_trampolineZ) { VirtualFree(s_trampolineZ, 0, MEM_RELEASE); s_trampolineZ = nullptr; }
    }
    
    // ========================================================================
    // Shared utilities
    // ========================================================================
    
    bool WriteHook(uintptr_t address, void* trampoline, size_t size, bool& installedFlag) {
        DWORD oldProtect;
        if (!VirtualProtect(reinterpret_cast<void*>(address), size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            return false;
        }
        
        uint8_t* hookPtr = reinterpret_cast<uint8_t*>(address);
        
        // JMP rel32 to trampoline
        hookPtr[0] = 0xE9;
        *reinterpret_cast<int32_t*>(hookPtr + 1) = 
            static_cast<int32_t>(reinterpret_cast<uintptr_t>(trampoline) - address - 5);
        
        // NOP remaining bytes
        for (size_t i = 5; i < size; ++i) {
            hookPtr[i] = 0x90;
        }
        
        VirtualProtect(reinterpret_cast<void*>(address), size, oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), size);
        
        installedFlag = true;
        return true;
    }
    
    void RestoreOriginalBytes(uintptr_t address, const uint8_t* originalBytes, size_t size) {
        DWORD oldProtect;
        if (VirtualProtect(reinterpret_cast<void*>(address), size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            std::memcpy(reinterpret_cast<void*>(address), originalBytes, size);
            VirtualProtect(reinterpret_cast<void*>(address), size, oldProtect, &oldProtect);
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), size);
        }
    }
};

} // namespace features
} // namespace trainer

