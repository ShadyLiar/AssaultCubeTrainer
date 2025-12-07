# AssaultCube Trainer

Internal trainer for AssaultCube with ImGui overlay.

Credits:
- ImGui: https://github.com/ocornut/imgui
- Microsoft Detours: https://github.com/microsoft/Detours

## Architecture

Modern SOLID architecture:

```
src/trainer/
├── core/           # Application orchestration, detach
├── hooks/          # WglSwapBuffers, WndProc, mid-function hooks
├── input/          # Input management & game input blocking
├── overlay/        # ImGui backend & widgets
├── features/       # Cheats (Strategy pattern, hook/memory strategies)
├── game/           # Game objects (LocalPlayer, GameWorld)
├── memory/         # Internal memory access + pattern scanner
└── shellcode/      # ShellCodeBuilder for inline ASM
```

## Build

### Requirements
- Visual Studio 2022 Build Tools
- CMake 3.16+

### Quick Build
```batch
rebuild.bat
```

### Clean Rebuild
```batch
clean_rebuild.bat
```

### Rebuild DLL Only
```batch
rebuild_dll.bat
```

### Clean Rebuild
```batch
clean_rebuild.bat
```

## Usage

1. Run `launch.bat` or `build\Release\injector.exe`
2. Game will be launched automatically if not running
3. Press **INSERT** to toggle menu
4. Use **Unload Trainer** button in menu to detach DLL without closing the game (fast re-inject)

## Features

- **God Mode** (StrategyFeature)
  - Strategy 1: Memory — постоянно пишет HP
  - Strategy 2: Hook — патчит функцию урона (чистый подход)
- **Infinite Armor** — постоянно пишет броню

## Output Files

- `build/Release/trainer_overlay.dll` - Injected DLL
- `build/Release/injector.exe` - Auto-injector with game launcher

## Design notes (как расширять)

### Добавить фичу (без стратегий)
1) Наследуйся от `features::Feature` (или реализуй `IFeature`/`IUpdatable`/`IRenderable`).
2) Реализуй `Update` и/или `RenderUI`.
3) Зарегистрируй в `Application::SetupFeatures()` через `FeatureManager::Register(...)`.

### Добавить фичу со стратегиями
1) Наследуйся от `features::StrategyFeature`.
2) Создай стратегии:
   - Memory: `features::MemoryStrategy`
   - Hook: `features::HookStrategy` (или свой троймплин)
3) В конструкторе фичи добавь `AddStrategy(std::make_unique<...Strategy>())`.
4) UI сам покажет переключатель стратегий.

### Добавить хук
1) Экспорт: Detours (`hooks/`).
2) Mid-function: `MidFunctionHook` + `PatternScanner`.
3) Кастомный ASM: `ShellCodeBuilder` (fluent API):
   ```cpp
   using namespace shellcode;
   auto code = ShellCodeBuilder()
       .push(Reg::ECX)
       .mov(Reg::ECX, Mem::Abs(addr))
       .cmp(Reg::EBX, Reg::ECX)
       .jne("skip")
       .xor_(Reg::EDI, Reg::EDI)
       .label("skip")
       // append jmp rel32 manually: .db(0xE9).dd(0)
       .db(0xE9).dd(0)
       .build();
   ```
4) Патчи всегда восстанавливай и освобождай троймплин на отключении.

### Добавить виджет
1) Наследуйся от `overlay::IWidget`, реализуй `Render`.
2) Добавь через `OverlayController::AddWidget`.
