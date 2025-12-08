# 🎮 AssaultCube Trainer

An internal trainer for [AssaultCube](https://assault.cubers.net/) featuring an ImGui overlay, SOLID architecture, and extensible feature system.

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![Windows](https://img.shields.io/badge/Platform-Windows-lightgrey)
![x86](https://img.shields.io/badge/Arch-x86-orange)

---

## 📚 Credits & Libraries

| Library | Author | Description |
|---------|--------|-------------|
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut ([@ocornut](https://github.com/ocornut)) | Bloat-free GUI for C++ |
| [Microsoft Detours](https://github.com/microsoft/Detours) | Microsoft | Software package for instrumenting Win32 functions |

---

## 🏗️ Architecture

Modern SOLID-compliant architecture with Strategy pattern for feature implementations:

```
src/trainer/
├── core/               # Application lifecycle & detach
├── hooks/              # WglSwapBuffers, WndProc hooks (Detours)
├── input/              # Input management & game input blocking
├── overlay/            # ImGui backend & widget system
│   └── widgets/        # UI widgets (MainMenu, etc.)
├── features/           # Cheat features
│   ├── base/           # Feature, StrategyFeature, HookStrategy
│   ├── interfaces/     # IFeature, IUpdatable, IRenderable
│   └── impl/           # Concrete implementations
│       ├── godmode/    # God Mode (Memory + Hook strategies)
│       ├── zerospawn/  # Zero Spawn exploit (Hook)
│       └── ...
├── game/               # Game abstractions (LocalPlayer, GameWorld)
├── memory/             # Internal memory access & pattern scanner
├── shellcode/          # ShellCodeBuilder for x86/x64 assembly
└── utils/              # Logger, Offsets, GlobalConfig
```

### Key Design Patterns

- **Strategy Pattern**: Features can have multiple implementations (Memory vs Hook)
- **Observer Pattern**: Input listeners for input handling
- **Singleton Pattern**: Managers (Application, FeatureManager, HookManager)
- **Dependency Injection**: Features registered via FeatureManager

---

## 🛠️ Build

### Requirements

- **Visual Studio 2022 Build Tools** (MSVC v143)
- **CMake 3.16+**
- **Windows SDK**

### Build Commands

| Command | Description |
|---------|-------------|
| `rebuild.bat` | Full rebuild (all targets) |
| `rebuild_dll.bat` | Rebuild DLL only (fast iteration) |
| `clean_rebuild.bat` | Clean + full rebuild |
| `launch.bat` | Build & launch injector |

### Manual Build

```batch
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A Win32
cmake --build . --config Release
```

---

## 🚀 Usage

1. **Run** `launch.bat` or `build\Release\injector.exe`
2. Game will launch automatically if not running
3. Press **INSERT** to toggle menu
4. Click **Unload Trainer** to safely detach DLL (for fast re-injection during dev)

---

## ✨ Features

| Feature | Type | Description |
|---------|------|-------------|
| **God Mode** | Strategy | Prevents damage to local player |
| ↳ Memory | Strategy | Continuously writes max HP |
| ↳ Hook | Strategy | Mid-function hook on damage calculation |
| **Infinite Armor** | Memory | Keeps armor at maximum |
| **Zero Spawn** | Hook | Forces all players to spawn at (0, 0, 0) |

---

## 📖 Design Document

### Adding a Simple Feature

1. Create header in `include/trainer/features/impl/`:

```cpp
#pragma once
#include "../base/Feature.hpp"
#include "../../memory/InternalMemory.hpp"

namespace trainer::features {

class MyFeature : public Feature {
public:
    MyFeature() : Feature("My Feature", "Description here") {}
    
    bool HasUpdate() const override { return true; }
    
    void Update(float deltaTime) override {
        if (!IsEnabled()) return;
        // Your logic here
    }
};

} // namespace trainer::features
```

2. Register in `Application::SetupFeatures()`:

```cpp
featureManager.Register(std::make_unique<features::MyFeature>());
```

### Adding a Feature with Strategies

1. Create the feature class extending `Feature`:

```cpp
class MyFeature : public Feature {
public:
    MyFeature() : Feature("My Feature", "...") {
        AddStrategy(std::make_unique<MyMemoryStrategy>());
        AddStrategy(std::make_unique<MyHookStrategy>());
        SetCurrentStrategy(0);
    }
};
```

2. Create strategies implementing `IFeatureStrategy`:

```cpp
// Memory-based strategy
class MyMemoryStrategy : public MemoryStrategy {
protected:
    void WriteValues() override {
        // Direct memory writes
    }
};

// Hook-based strategy  
class MyHookStrategy : public HookStrategy {
protected:
    void SetupHooks() override {
        // Setup hooks using ShellCodeBuilder
    }
    bool OnActivate() override { /* Install hooks */ }
    void OnDeactivate() override { /* Uninstall hooks */ }
};
```

### Using ShellCodeBuilder

The `ShellCodeBuilder` provides a fluent API for generating x86/x64 shellcode:

```cpp
using namespace trainer::shellcode;

auto code = ShellCodeBuilder()
    // Save registers
    .push(Reg::ECX)
    
    // Load value from absolute address
    .mov(Reg::ECX, Mem::Abs(0x12345678))
    
    // Compare registers
    .cmp(Reg::EBX, Reg::ECX)
    
    // Restore and conditional jump
    .pop(Reg::ECX)
    .jne("skip")
    
    // Zero a register
    .xor_(Reg::EDI, Reg::EDI)
    
    // Label for jump target
    .label("skip")
    
    // FPU operations
    .fldz()                              // Push 0.0
    .fstp(Mem(Reg::EBP, 0x04))           // Store to [ebp+04]
    .fstp(FpuReg::ST0)                   // Pop FPU stack
    
    // Memory operations
    .mov(Mem(Reg::EBP, 0x08), 0u, MemSize::Dword)  // mov [ebp+08], 0
    
    // Append JMP rel32 (address fixed up manually)
    .db(0xE9).dd(0)
    
    .build();
```

**Supported instruction categories:**
- Stack: `push`, `pop`, `pushad`, `popad`, `pushfd`, `popfd`
- MOV: `mov`, `movsx`, `movzx`, `lea`
- Arithmetic: `add`, `sub`, `inc`, `dec`, `neg`, `mul`, `imul`, `div`, `idiv`
- Bitwise: `and_`, `or_`, `xor_`, `not_`, `test`, `shl`, `shr`, `sar`, `rol`, `ror`
- Comparison: `cmp`
- Jumps: `jmp`, `je/jz`, `jne/jnz`, `jl`, `jle`, `jg`, `jge`, `ja`, `jae`, `jb`, `jbe`, etc.
- Calls: `call`, `ret`
- FPU: `fld`, `fild`, `fst`, `fstp`, `fist`, `fistp`, `fadd`, `fsub`, `fmul`, `fdiv`, `fldz`, `fld1`, etc.
- String: `movsb/w/d/q`, `stosb/w/d/q`, `lodsb/w/d/q`, `rep`, `repe`, `repne`
- Misc: `nop`, `int3`, `xchg`, `bswap`, `cpuid`, `rdtsc`, `cmovcc`, `setcc`, etc.

### Adding a Widget

1. Create widget class implementing `IWidget`:

```cpp
class MyWidget : public IWidget {
public:
    void Render() override {
        ImGui::Begin("My Widget");
        // ImGui calls here
        ImGui::End();
    }
};
```

2. Register in `Application::SetupOverlay()`:

```cpp
overlay.AddWidget(std::make_unique<MyWidget>());
```

### Hook Best Practices

1. **Always save original bytes** before patching
2. **Use `FlushInstructionCache`** after modifying code
3. **Add delay** before freeing trampoline memory (allow in-flight execution to complete)
4. **Restore original bytes** on deactivation

```cpp
void UninstallHook() {
    if (!m_installed) return;
    m_installed = false;  // Mark first to prevent re-entry
    
    // Restore original code
    DWORD oldProtect;
    VirtualProtect(addr, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy(addr, m_originalBytes, size);
    VirtualProtect(addr, size, oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), addr, size);
    
    Sleep(10);  // Let in-flight execution finish
    
    // Now safe to free trampoline
    VirtualFree(m_trampoline, 0, MEM_RELEASE);
}
```

---

## 📁 Output Files

| File | Description |
|------|-------------|
| `build/Release/trainer_overlay.dll` | Main DLL (inject this) |
| `build/Release/injector.exe` | Auto-injector with game launcher |
| `logs/trainer.log` | Runtime log file |
| `logs/loader.log` | Injector/loader log file |

---

## 🔧 Configuration

Game offsets are defined in `include/trainer/utils/Offsets.hpp`:

```cpp
namespace offsets {
    namespace statics {
        constexpr uintptr_t LOCAL_PLAYER_PTR = 0x10F4F4;
    }
    namespace player {
        constexpr uintptr_t HEALTH = 0xF8;
        constexpr uintptr_t ARMOR = 0xFC;
    }
    namespace functions {
        constexpr uintptr_t DAMAGE_FUNCTION = 0x29D1F;
        constexpr uintptr_t SPAWN_SET_X = 0x2642A;
        // ...
    }
}
```

Global config in `include/externaltrainer/utils/GlobalConfig.hpp`:

```cpp
namespace config {
    namespace paths {
        constexpr auto GAME_PATH = "D:/AssaultCubeGame/bin_win32/ac_client.exe";
    }
}
```

---

## 📝 License

Educational purposes only. Use responsibly.
