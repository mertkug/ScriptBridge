#include "ScriptBridge.h"

#include <Logging.h>
#include <IconsMaterialDesign.h>
#include <Globals.h>

#include <Glacier/ZGameLoopManager.h>
#include <Glacier/ZScene.h>

void ScriptBridge::OnEngineInitialized() {
    Logger::Info("ScriptBridge has been initialized!");

    // Initialize LuaJIT (persistent state)
    m_Lua.open_libraries(sol::lib::base, sol::lib::package, sol::lib::string, sol::lib::math, sol::lib::table, sol::lib::jit);
    m_Lua.script("print('LuaJIT initialized successfully!')");
    
    // Example: Register a C++ function callable from Lua
    m_Lua.set_function("log_info", [](const std::string& msg) {
        Logger::Info("[Lua] {}", msg);
    });

    // Register a function to be called on every game frame while the game is in play mode.
    const ZMemberDelegate<ScriptBridge, void(const SGameUpdateEvent&)> s_Delegate(this, &ScriptBridge::OnFrameUpdate);
    Globals::GameLoopManager->RegisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);

    // Install a hook to print the name of the scene every time the game loads a new one.
    Hooks::ZEntitySceneContext_LoadScene->AddDetour(this, &ScriptBridge::OnLoadScene);
}

ScriptBridge::~ScriptBridge() {
    // Unregister our frame update function when the mod unloads.
    const ZMemberDelegate<ScriptBridge, void(const SGameUpdateEvent&)> s_Delegate(this, &ScriptBridge::OnFrameUpdate);
    Globals::GameLoopManager->UnregisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);
}

void ScriptBridge::OnDrawMenu() {
    // Toggle our message when the user presses our button.
    if (ImGui::Button(ICON_MD_LOCAL_FIRE_DEPARTMENT " ScriptBridge")) {
        m_ShowMessage = !m_ShowMessage;
    }
}

void ScriptBridge::OnDrawUI(bool p_HasFocus) {
    if (m_ShowMessage) {
        // Show a window for our mod.
        if (ImGui::Begin("ScriptBridge", &m_ShowMessage)) {
            // Only show these when the window is expanded.
            ImGui::Text("Hello from ScriptBridge!");
        }
        ImGui::End();
    }
}

void ScriptBridge::OnFrameUpdate(const SGameUpdateEvent &p_UpdateEvent) {
    // This function is called every frame while the game is in play mode.
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnLoadScene, ZEntitySceneContext* th, SSceneInitParameters& p_Params) {
    Logger::Debug("Loading scene: {}", p_Params.m_SceneResource.c_str());
    return HookResult<void>(HookAction::Continue());
}

DECLARE_ZHM_PLUGIN(ScriptBridge);
