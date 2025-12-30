cmake_minimum_required(VERSION 3.15)

project(ScriptBridge CXX)

# Find latest version at https://github.com/OrfeasZ/ZHMModSDK/releases
# Set ZHMMODSDK_DIR variable to a local directory to use a local copy of the ZHMModSDK.
set(ZHMMODSDK_VER "v4.0.0-rc.2")
include(cmake/setup-zhmmodsdk.cmake)

# Set C++ standard to C++23.
set(CMAKE_CXX_STANDARD 23)

# LuaJIT configuration (static library - embedded in ScriptBridge.dll)
set(LUAJIT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/LuaJIT/src")
add_library(LuaJIT STATIC IMPORTED)
set_target_properties(LuaJIT PROPERTIES
    IMPORTED_LOCATION "${LUAJIT_DIR}/lua51.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${LUAJIT_DIR}"
)

# Sol2 configuration (single header - recommended)
set(SOL2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/sol2/single/single")

# sol_ImGui configuration (ImGui bindings for sol2)
set(SOL_IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/sol_ImGui")

# Create the ScriptBridge mod library.
add_library(ScriptBridge SHARED
    # Core
    src/ScriptBridge.cpp
    src/ScriptBridge.h

    # Features (High-level APIs)
    src/features/PlayerFeatures.cpp
    src/features/PlayerFeatures.h
    src/features/ActorFeatures.cpp
    src/features/ActorFeatures.h
    src/features/EntityFeatures.cpp
    src/features/EntityFeatures.h

    src/helpers/CrippleBoxHelper.cpp
    src/helpers/CrippleBoxHelper.h
    src/helpers/EntitySpawner.cpp
    src/helpers/EntitySpawner.h
    src/helpers/EntityResolver.cpp
    src/helpers/EntityResolver.h
    src/helpers/OutfitHelper.cpp
    src/helpers/OutfitHelper.h
    src/helpers/ResourceLibLoader.h
    src/helpers/SafeMemory.h

    # Scripting (Lua bindings & management)
    src/scripting/LuaBinder.cpp
    src/scripting/LuaBinder.h
    src/scripting/LuaValidator.cpp
    src/scripting/LuaValidator.h
    src/scripting/ImGuiStackTracker.h
    src/scripting/ScriptManager.cpp
    src/scripting/ScriptManager.h
    src/scripting/TimerSystem.cpp
    src/scripting/TimerSystem.h
    src/scripting/BindCamera.cpp
    src/scripting/BindPlayer.cpp
    src/scripting/BindActors.cpp
    src/scripting/BindEntity.cpp
    src/scripting/BindImGui.cpp
)

# Sol2 requires these defines for LuaJIT
target_compile_definitions(ScriptBridge PRIVATE
    SOL_LUAJIT=1
    SOL_ALL_SAFETIES_ON=1
)

# Add Sol2 include path (single header version)
target_include_directories(ScriptBridge PRIVATE
    "${SOL2_DIR}/include"
    "${SOL_IMGUI_DIR}"
)

# Set UTF-8 flag.
set_target_properties(ScriptBridge PROPERTIES COMPILE_FLAGS "/utf-8")

# Add SDK and DX headers dependencies.
find_package(directx-headers CONFIG REQUIRED)

target_link_libraries(ScriptBridge
    ZHMModSDK
    Microsoft::DirectX-Guids
    Microsoft::DirectX-Headers
    LuaJIT
)

install(TARGETS ScriptBridge
    RUNTIME DESTINATION bin
)

# Install example scripts to the build output folder
# These will be copied to: bin/ScriptBridge/scripts/
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/scripts/"
    DESTINATION bin/ScriptBridge/scripts
    FILES_MATCHING
    PATTERN "*.lua"
    PATTERN "*.txt"
)

# Install the mod to the game folder when the `GAME_INSTALL_PATH` variable is set.
zhmmodsdk_install(ScriptBridge)

# Also install scripts to game folder if GAME_INSTALL_PATH is set
if(DEFINED GAME_INSTALL_PATH)
    # Convert Windows path to CMake path (forward slashes)
    file(TO_CMAKE_PATH "${GAME_INSTALL_PATH}/mods/ScriptBridge/scripts" GAME_SCRIPTS_PATH)

    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/scripts/"
        DESTINATION "${GAME_SCRIPTS_PATH}"
        FILES_MATCHING
        PATTERN "*.lua"
        PATTERN "*.txt"
    )
endif()

