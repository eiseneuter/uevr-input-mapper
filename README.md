# Input Mapper – UEVR plugin

Play Unreal games that have no gamepad support with VR controllers. A plugin for [UEVR](https://github.com/praydog/UEVR): the left stick becomes W/A/S/D, the right stick moves the mouse, and every controller button can be mapped to a keyboard key or mouse button.

<img src="images/menu.png" width="480" alt="The Input Mapper page in the UEVR menu">

- Every button, trigger and stick direction can be set to a key, a mouse button, the mouse wheel or "Mouse Direction"
- Sliders for mouse sensitivity (X and Y) and the deadzones of both sticks
- Left-handed mode (swaps the sticks)
- On/off switch and reset; settings are saved per game

## Install

1. Download `UEVR-Input-Mapper-<version>.zip` from the [latest release](https://github.com/eiseneuter/uevr-input-mapper/releases/latest).
2. Extract it into the UEVR profile folder of the game, `%APPDATA%\UnrealVRMod\<GameExe>` (for example `%APPDATA%\UnrealVRMod\MyGame-Win64-Shipping`). The zip contains `plugins\UEVRInputMapperPlugin.dll` and `scripts\uevr_input_mapper.lua` + `scripts\mapper_config.cfg`.
3. Start the game and inject UEVR. In the UEVR menu, turn on *Show Advanced Options*, then open *LuaLoader → Script UI*: the Input Mapper page is there.

The DLL does the work; the Lua script only draws the settings page and passes your changes to the DLL. Settings live in `scripts\mapper_config.cfg` of the profile, so each game keeps its own mapping. If you already have a `mapper_config.cfg` in that profile, skip that file when extracting to keep your mapping.

Default mapping: left stick W/A/S/D, right stick mouse, RT left mouse, LT right mouse, A Space, B Tab, X R, Y F, LB Left Shift, RB E, L3 Left Ctrl, R3 Q, Start Escape, D-pad 1 / 2 / mouse wheel.

## Building

Requirements: Visual Studio 2022 or newer with the C++ workload, CMake 3.20+.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run it from a *x64 Native Tools* prompt. The result is `build\UEVRInputMapperPlugin.dll`. The UEVR plugin headers are bundled in `external/uevr`; set `-DUEVR_SDK_DIR=<path>` to build against another copy.

## More plugins

[Custom Combo Mapper](https://github.com/eiseneuter/uevr-custom-combo-mapper) · [UEVR Option Switcher](https://github.com/eiseneuter/uevr-option-switcher) · [VR Crosshair](https://github.com/eiseneuter/uevr-vr-crosshair)

## Credits

UEVR and its plugin headers (`external/uevr`, MIT) by [praydog](https://github.com/praydog/UEVR). This plugin is not affiliated with UEVR. More: [eisenvibe.vercel.app](https://eisenvibe.vercel.app/#uevr-plugins) · [youtube.com/@VR.Injektor](https://www.youtube.com/@VR.Injektor)

## License

[MIT](LICENSE) © 2026 Eisen
