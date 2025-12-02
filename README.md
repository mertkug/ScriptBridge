# ScriptBridge

A Lua scripting bridge for Hitman 3 using [ZHMModSDK](https://github.com/OrfeasZ/ZHMModSDK), powered by [LuaJIT](https://luajit.org/) and [Sol2](https://github.com/ThePhD/sol2).

## Features

- **LuaJIT Integration**: Fast, JIT-compiled Lua scripting
- **Sol2 Bindings**: Modern C++17 Lua bindings for easy C++/Lua interop
- **Hot Reloading**: (Coming soon) Reload Lua scripts without restarting the game

## Installation

1. Download and install [ZHMModSDK](https://github.com/OrfeasZ/ZHMModSDK/releases)
2. Download the latest `ScriptBridge` release
3. Copy `ScriptBridge.dll` and `lua51.dll` to the ZHMModSDK `mods` folder (e.g. `C:\Games\HITMAN 3\Retail\mods`)
4. Launch the game, press `~` (`^` on QWERTZ keyboards) and enable `ScriptBridge`

## Building from Source

### Prerequisites

- Visual Studio 2022 (with C++ and game development workloads)
- Python 3.x (for generating Sol2 single header)
- Git

### 1. Clone with submodules

```bash
git clone --recurse-submodules https://github.com/mertkug/ScriptBridge.git
cd ScriptBridge
```

Or if already cloned:
```bash
git submodule update --init --recursive
```

### 2. Build LuaJIT

Open a **Visual Studio Developer Command Prompt** and run:

```bash
cd libs/LuaJIT/src
msvcbuild.bat
```

### 3. Generate Sol2 single header

```bash
cd libs/sol2/single
python single.py
```

### 4. Build the project

Open the project in Visual Studio or use CMake:

```bash
cmake --preset x64-Debug
cmake --build _build/x64-Debug
```

The built files will be in `_build/x64-Debug/`:
- `ScriptBridge.dll` - The mod
- `lua51.dll` - LuaJIT runtime (auto-copied)

## Project Structure

```
ScriptBridge/
├── src/
│   ├── ScriptBridge.cpp    # Main mod implementation
│   └── ScriptBridge.h
├── libs/
│   ├── LuaJIT/             # LuaJIT submodule
│   └── sol2/               # Sol2 submodule
├── cmake/
├── vcpkg/                  # vcpkg submodule
└── CMakeLists.txt
```

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| [ZHMModSDK](https://github.com/OrfeasZ/ZHMModSDK) | v4.0.0-rc.1 | Hitman 3 modding framework |
| [LuaJIT](https://github.com/LuaJIT/LuaJIT) | Latest | Lua runtime |
| [Sol2](https://github.com/ThePhD/sol2) | v3.5.0 | C++ Lua bindings |

## License

See [LICENSE](LICENSE) for details.
