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
 * @brief Hook-based God Mode - patches damage function to ignore damage for local player
 * 
 * Hooks at: ac_client.exe+29D1F (sub [ebx+04], edi - damage subtraction)
 * Logic: If ebx (PlayerInfo*+8) == LocalPlayer's PlayerInfo+8, set edi (damage) to 0
 * 
 * Pros: Clean, no health fluctuation, harder to detect
 * Cons: More complex, requires correct offsets
 */
class GodModeHook : public HookStrategy {
public:
    GodModeHook() 
        : HookStrategy("Damage Hook", "Hooks damage function to block damage (cleaner)") 
    {}
    
    ~GodModeHook() override {
        OnDeactivate();
        
        if (s_trampoline) {
            VirtualFree(s_trampoline, 0, MEM_RELEASE);
            s_trampoline = nullptr;
        }
    }
    
    void RenderUI() override {
        if (s_damageBlocked > 0) {
            ImGui::Text("Damage blocked: %d", s_damageBlocked);
        }
    }
    
protected:
    void SetupHooks() override {}
    
    bool OnActivate() override {
        return InstallDamageHook();
    }
    
    void OnDeactivate() override {
        UninstallDamageHook();
    }
    
    bool IsWorking() const override {
        return s_hookInstalled;
    }
    
private:
    static inline void* s_trampoline = nullptr;
    static inline uint8_t s_originalBytes[5] = {0};
    static inline uintptr_t s_hookAddress = 0;
    static inline uintptr_t s_returnAddress = 0;
    static inline bool s_hookInstalled = false;
    static inline int s_damageBlocked = 0;
    
    bool InstallDamageHook() {
        if (s_hookInstalled) return true;
        
        auto& mem = memory::InternalMemory::Instance();
        uintptr_t moduleBase = mem.GetModuleBase();
        
        s_hookAddress = moduleBase + offsets::functions::DAMAGE_FUNCTION;
        s_returnAddress = s_hookAddress + 5;
        
        utils::Logger::Log("[GodModeHook] Module base: 0x%X", moduleBase);
        utils::Logger::Log("[GodModeHook] Hook address: 0x%X", s_hookAddress);
        
        // Save original bytes
        std::memcpy(s_originalBytes, reinterpret_cast<void*>(s_hookAddress), 5);
        
        // Allocate trampoline
        s_trampoline = VirtualAlloc(nullptr, 256, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!s_trampoline) {
            utils::Logger::Log("[GodModeHook] Failed to allocate trampoline");
            return false;
        }
        
        // Build trampoline using ShellCodeBuilder
        if (!BuildTrampoline(moduleBase)) {
            VirtualFree(s_trampoline, 0, MEM_RELEASE);
            s_trampoline = nullptr;
            return false;
        }
        
        // Write JMP to trampoline
        DWORD oldProtect;
        if (!VirtualProtect(reinterpret_cast<void*>(s_hookAddress), 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            utils::Logger::Log("[GodModeHook] VirtualProtect failed");
            VirtualFree(s_trampoline, 0, MEM_RELEASE);
            s_trampoline = nullptr;
            return false;
        }
        
        uint8_t* hookPtr = reinterpret_cast<uint8_t*>(s_hookAddress);
        hookPtr[0] = 0xE9;
        *reinterpret_cast<int32_t*>(hookPtr + 1) = 
            static_cast<int32_t>(reinterpret_cast<uintptr_t>(s_trampoline) - s_hookAddress - 5);
        
        VirtualProtect(reinterpret_cast<void*>(s_hookAddress), 5, oldProtect, &oldProtect);
        
        // Flush instruction cache to ensure CPU sees the new code
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(s_hookAddress), 5);
        
        s_hookInstalled = true;
        utils::Logger::Log("[GodModeHook] Hook installed successfully");
        return true;
    }
    
    void UninstallDamageHook() {
        if (!s_hookInstalled) return;
        
        // Mark as uninstalled first to prevent re-entry
        s_hookInstalled = false;
        
        DWORD oldProtect;
        if (VirtualProtect(reinterpret_cast<void*>(s_hookAddress), 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            std::memcpy(reinterpret_cast<void*>(s_hookAddress), s_originalBytes, 5);
            VirtualProtect(reinterpret_cast<void*>(s_hookAddress), 5, oldProtect, &oldProtect);
            
            // Flush instruction cache to ensure CPU sees restored code
            FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(s_hookAddress), 5);
        }

        // Small delay to allow any in-flight execution to complete
        // This is critical: trampoline might still be executing!
        Sleep(10);

        // Free trampoline memory so no leftover shellcode remains
        if (s_trampoline) {
            VirtualFree(s_trampoline, 0, MEM_RELEASE);
            s_trampoline = nullptr;
        }

        // Reset counters/state
        s_damageBlocked = 0;
        s_hookAddress = 0;
        s_returnAddress = 0;

        utils::Logger::Log("[GodModeHook] Hook uninstalled");
    }
    
    bool BuildTrampoline(uintptr_t moduleBase) {
        using namespace shellcode;
        
        uintptr_t localPlayerPtrAddr = moduleBase + offsets::statics::LOCAL_PLAYER_PTR;
        uintptr_t damageBlockedAddr = reinterpret_cast<uintptr_t>(&s_damageBlocked);
        
        /*
         * Trampoline logic:
         * 
         *   push ecx
         *   mov ecx, [LOCAL_PLAYER_PTR]     ; Get LocalPlayer*
         *   add ecx, 0xF4                    ; LocalPlayer + 0xEC + 0x08 (ebx = PlayerInfo+8)
         *   cmp ebx, ecx                     ; Is this the local player?
         *   pop ecx
         *   jne skip_godmode
         *   xor edi, edi                     ; Zero damage
         *   inc [damageBlocked]              ; Statistics
         * skip_godmode:
         *   sub [ebx+04], edi                ; Original: subtract health
         *   mov eax, edi                     ; Original: return value
         *   jmp returnAddress                ; Back to original code
         */
        
        ShellCodeBuilder builder;
        builder
            // Save ecx (we'll use it for comparison)
            .push(Reg::ECX)

            // Get LocalPlayer* and calculate PlayerInfo+8 address
            .mov(Reg::ECX, Mem::Abs(static_cast<uint32_t>(localPlayerPtrAddr)))
            .add(Reg::ECX, offsets::player::PLAYER_INFO_PTR + 0x08)

            // Compare with ebx (damage target)
            .cmp(Reg::EBX, Reg::ECX)

            // Restore ecx
            .pop(Reg::ECX)

            // If not local player, skip to original code
            .jne("skip_godmode")

            // Zero the damage for local player
            .xor_(Reg::EDI, Reg::EDI)

            // Increment blocked damage counter
            .inc(Mem::Abs(static_cast<uint32_t>(damageBlockedAddr)))

            .label("skip_godmode")

            // Original code: sub [ebx+04], edi
            .sub(Mem(Reg::EBX, 0x04), Reg::EDI)

            // Original code: mov eax, edi
            .mov(Reg::EAX, Reg::EDI);

        // Manually append JMP back (E9 rel32)
        std::vector<uint8_t> code = builder.db(0xE9).dd(0).build();
        
        // Copy code to trampoline
        std::memcpy(s_trampoline, code.data(), code.size());
        
        // Fix up the final JMP address
        size_t jmpOffset = code.size() - 4;
        uint8_t* trampolinePtr = reinterpret_cast<uint8_t*>(s_trampoline);
        uintptr_t jmpFrom = reinterpret_cast<uintptr_t>(trampolinePtr + code.size());
        *reinterpret_cast<int32_t*>(trampolinePtr + jmpOffset) = 
            static_cast<int32_t>(s_returnAddress - jmpFrom);
        
        utils::Logger::Log("[GodModeHook] Trampoline built with ShellCodeBuilder, size: %zu bytes", code.size());
        return true;
    }
};

} // namespace features
} // namespace trainer
