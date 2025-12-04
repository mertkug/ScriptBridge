#include "ScriptBridge.h"
#include "scripting/LuaBinder.h"

#include <Logging.h>
#include <IconsMaterialDesign.h>
#include <Globals.h>

#include <Glacier/ZGameLoopManager.h>
#include <Glacier/ZScene.h>

void ScriptBridge::OnEngineInitialized() {
    Logger::Info("ScriptBridge initializing...");

    // 1. Standard Libs
    m_Lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::package);

    LuaBinder::BindAll(m_Lua);

    // 4. Register Hooks/updates...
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
        ImGui::SetNextWindowSize(ImVec2(350, 200), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("ScriptBridge Matrix Hack", &m_ShowMessage)) {
            
            ImGui::Text("Projection Matrix Override");
            ImGui::Separator();

            // Check current Matrix Value
            auto result = m_Lua.safe_script(R"(
                local cam = Game.Camera.GetCurrent()
                if cam then return cam:GetMatrixY() end
                return 0.0
            )", sol::script_pass_on_error);

            if (result.valid()) {
                float matrixY = result;
                if (matrixY > 0.001f) {
                    ImGui::Text("Matrix Y (Scale): %.4f", matrixY);
                    
                    // Reverse calc to show "Current Degrees" for humans
                    // deg = 2 * atan(1/scale)
                    float currentDeg = 2.0f * std::atan(1.0f / matrixY) * 57.2958f;
                    ImGui::Text("Calculated FOV:   %.1f Deg", currentDeg);

                    ImGui::Separator();
                    
                    if (ImGui::Button("Set 90 Deg (Wide)")) {
                        m_Lua.script("Game.Camera.GetCurrent():SetFovDegrees(90.0)");
                    }
                    
                    ImGui::SameLine();
                    
                    if (ImGui::Button("Set 45 Deg (Default)")) {
                        m_Lua.script("Game.Camera.GetCurrent():SetFovDegrees(45.0)");
                    }
                    
                    // Slider
                    static float degSlider = currentDeg;
                    if (ImGui::SliderFloat("FOV", &degSlider, 30.0f, 120.0f)) {
                         std::string s = fmt::format("Game.Camera.GetCurrent():SetFovDegrees({})", degSlider);
                         m_Lua.script(s);
                    }

                } else {
                    ImGui::TextColored(ImVec4(1,1,0,1), "Camera NULL");
                }
            }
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
