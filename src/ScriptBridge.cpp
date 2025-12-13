#include "ScriptBridge.h"
#include "scripting/LuaBinder.h"

#include <Logging.h>
#include <IconsMaterialDesign.h>
#include <Globals.h>
#include <Functions.h>
#include <Glacier/ZGameLoopManager.h>
#include <Glacier/ZScene.h>
#include <Glacier/ZMath.h>
#include <Glacier/ZModule.h>
#include <Glacier/ZResource.h>
#include <Glacier/SExternalReferences.h>

// -------------------------------------------------------------------------
// UI IMPLEMENTATION
// -------------------------------------------------------------------------
// ... existing code ...
// UI IMPLEMENTATION
// -------------------------------------------------------------------------
void ScriptBridge::OnDrawUI(bool p_HasFocus) {
    if (m_ShowMessage) {
        ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_FirstUseEver); // Increased size
        if (ImGui::Begin("ScriptBridge Mod", &m_ShowMessage)) {

            if (ImGui::CollapsingHeader("Camera System", ImGuiTreeNodeFlags_DefaultOpen)) {
                // ---------------------------------------------------------
                // 1. READ DATA (Using Pre-compiled Function)
                // ---------------------------------------------------------
                if (!m_LuaGetCameraData.valid()) {
                    ImGui::TextColored(ImVec4(1, 0, 0, 1), "Lua Error: Getter script invalid");
                } else {
                    auto result = m_LuaGetCameraData();

                    if (result.valid()) {
                        std::tuple<float, float, float> values = result;
                        float currentFov = std::get<0>(values);
                        float nearZ      = std::get<1>(values);
                        float farZ       = std::get<2>(values);

                        if (currentFov != -1.0f) {
                            ImGui::TextColored(ImVec4(0, 1, 0, 1), "Camera Active");
                            ImGui::Text("FOV: %.2f deg", currentFov * 57.2958f);

                            static float degSlider = 45.0f;
                            if (!ImGui::IsItemActive()) degSlider = currentFov * 57.2958f;

                            if (ImGui::SliderFloat("FOV", &degSlider, 10.0f, 120.0f)) {
                                m_LuaSetCameraFov(degSlider * (3.14159f / 180.0f));
                            }
                        } else {
                            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Waiting for Camera...");
                        }
                    }
                }
            }

            // ---------------------------------------------------------
            // PLAYER DEBUG SECTION
            // ---------------------------------------------------------
            if (ImGui::CollapsingHeader("Player Debug", ImGuiTreeNodeFlags_DefaultOpen)) {
                // We run a small ephemeral script to check player status every frame
                // In production, cache this or use C++ checks, but this tests the binding.
                auto playerResult = m_Lua.script(R"(
                    local p = Game.GetPlayer()
                    if p and p:IsValid() then
                        return true
                    end
                    return false
                )", sol::script_pass_on_error);

                if (playerResult.valid()) {

                    if (playerResult) {

                        ImGui::Separator();
                        ImGui::Text("Player Data (Direct Member Access):");
                        ImGui::Separator();

                        static SVector3 s_Pos = { 0.f, 0.f, 0.f };
                        static std::string s_OutfitName = "N/A";
                        static bool s_IsInvincible = false;
                        static bool s_IsInvisible = false;
                        static int s_OutfitCharset = 0;
                        static int s_OutfitVariation = 0;
                        static bool s_DataFetched = false;

                        if (ImGui::Button("Fetch Player Data")) {
                            auto result = m_Lua.script(R"lua(
                                local player = Game.GetPlayer()
                                if player and player:IsValid() then
                                    local pos = player:GetPosition()
                                    local outfitName = player:GetOutfitName()
                                    local isInvincible = player:IsInvincible()
                                    local outfitCharset = player:GetOutfitCharset()
                                    local outfitVariation = player:GetOutfitVariation()
                                    return pos, outfitName, isInvincible, outfitCharset, outfitVariation
                                end
                                return nil
                            )lua", sol::script_pass_on_error);

                            if (result.valid() && result.return_count() >= 5) {
                                sol::object oPos = result[0];
                                sol::object oOutfitName = result[1];
                                sol::object oIsInvincible = result[2];
                                sol::object oOutfitCharset = result[3];
                                sol::object oOutfitVariation = result[4];

                                s_Pos = oPos.is<SVector3>() ? oPos.as<SVector3>() : SVector3{0,0,0};
                                s_OutfitName = oOutfitName.is<std::string>() ? oOutfitName.as<std::string>() : "N/A";
                                s_IsInvincible = oIsInvincible.is<bool>() ? oIsInvincible.as<bool>() : false;
                                s_OutfitCharset = oOutfitCharset.is<int>() ? oOutfitCharset.as<int>() : 0;
                                s_OutfitVariation = oOutfitVariation.is<int>() ? oOutfitVariation.as<int>() : 0;
                                s_DataFetched = true;
                            }
                        }

                        if (s_DataFetched) {
                            ImGui::Text("Position: (%.2f, %.2f, %.2f)", s_Pos.x, s_Pos.y, s_Pos.z);
                            ImGui::Text("Outfit: %s", s_OutfitName.c_str());
                            ImGui::Text("Outfit Charset: %d", s_OutfitCharset);
                            ImGui::Text("Outfit Variation: %d", s_OutfitVariation);
                            ImGui::Text("Invincible: %s", s_IsInvincible ? "Yes" : "No");
                            ImGui::Text("Invisible: %s", s_IsInvisible ? "Yes" : "No");

                            ImGui::Separator();

                            // Toggle Invincibility (no damage)
                            if (ImGui::Button(s_IsInvincible ? "Disable Invincibility" : "Enable Invincibility")) {
                                bool newState = !s_IsInvincible;
                                if (SetPlayerInvincible(newState)) {
                                    s_IsInvincible = newState;
                                    Logger::Info("[ScriptBridge] Invincibility set to: {}", newState ? "ON" : "OFF");
                                } else {
                                    Logger::Error("[ScriptBridge] Failed to toggle invincibility");
                                }
                            }

                            // Toggle Invisibility (NPCs can't see you)
                            if (ImGui::Button(s_IsInvisible ? "Disable Invisibility" : "Enable Invisibility")) {
                                bool newState = !s_IsInvisible;
                                if (SetPlayerInvisible(newState)) {
                                    s_IsInvisible = newState;
                                    Logger::Info("[ScriptBridge] Invisibility set to: {}", newState ? "ON" : "OFF");
                                } else {
                                    Logger::Error("[ScriptBridge] Failed to toggle invisibility");
                                }
                            }
                        }

                    } else {
                        ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "No Player Found");
                        ImGui::TextWrapped("Are you in-game (not menu)?");
                    }
                } else {
                    sol::error err = playerResult;
                    ImGui::TextColored(ImVec4(1, 0, 0, 1), "Lua Error: %s", err.what());
                }
            }
            ImGui::End();
        }
    }
}
// -------------------------------------------------------------------------
// BOILERPLATE
// -------------------------------------------------------------------------
void ScriptBridge::OnEngineInitialized() {
    Logger::Info("ScriptBridge initialized...");
    m_Lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::package);
    LuaBinder::BindAll(m_Lua);


    // Pre-compile Lua scripts for UI usage
    // 1. Getter Script
    const auto loadResultGet = m_Lua.load(R"(
        local cam = Game.Camera.GetCurrent()
        if cam and cam:IsValid() then
            return cam.Fov, cam.NearZ, cam.FarZ
        end
        return -1.0, -1.0, -1.0
    )");

    if (loadResultGet.valid()) {
        m_LuaGetCameraData = loadResultGet;
    } else {
        const sol::error err = loadResultGet;
        Logger::Error("Failed to compile camera getter: {}", err.what());
    }

    // 2. Setter Script (Takes 1 argument: newFov)
    auto loadResultSet = m_Lua.load(R"(
        local newFov = ...
        local c = Game.Camera.GetCurrent()
        if c then c.Fov = newFov end
    )");

    if (loadResultSet.valid()) {
        m_LuaSetCameraFov = loadResultSet;
    } else {
        sol::error err = loadResultSet;
        Logger::Error("Failed to compile camera setter: {}", err.what());
    }

    Hooks::ZEntitySceneContext_LoadScene->AddDetour(this, &ScriptBridge::OnLoadScene);
    Hooks::ZEntitySceneContext_ClearScene->AddDetour(this, &ScriptBridge::OnClearScene);
    Hooks::ZActor_ZActor->AddDetour(this, &ScriptBridge::OnActorCreated);
}

ScriptBridge::~ScriptBridge() {
    const ZMemberDelegate<ScriptBridge, void(const SGameUpdateEvent&)> s_Delegate(this, &ScriptBridge::OnFrameUpdate);
    Globals::GameLoopManager->UnregisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);
}

void ScriptBridge::OnDrawMenu() {
    if (ImGui::Button(ICON_MD_LOCAL_FIRE_DEPARTMENT " ScriptBridge")) {
        m_ShowMessage = !m_ShowMessage;
    }
}

void ScriptBridge::OnFrameUpdate(const SGameUpdateEvent &p_UpdateEvent) {
    // This function is called every frame while the game is in play mode.
}

// -------------------------------------------------------------------------
// INVINCIBILITY SYSTEM (from Player mod)
// -------------------------------------------------------------------------
bool ScriptBridge::CreateAICrippleEntity() {
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;

    if (!s_Scene) {
        Logger::Error("[ScriptBridge] Scene not loaded!");
        return false;
    }

    constexpr auto s_AICrippleEntityFactoryId = ResId<"[modules:/zaicrippleentity.class].pc_entitytype">;

    TResourcePtr<ZTemplateEntityFactory> s_AICrippleEntityFactory;
    Globals::ResourceManager->GetResourcePtr(s_AICrippleEntityFactory, s_AICrippleEntityFactoryId, 0);

    if (!s_AICrippleEntityFactory) {
        Logger::Error("[ScriptBridge] AICrippleEntity resource is not loaded!");
        return false;
    }

    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager,
        m_AICrippleEntity,
        "",
        s_AICrippleEntityFactory,
        s_Scene.m_ref,
        {},
        -1
    );

    if (!m_AICrippleEntity) {
        Logger::Error("[ScriptBridge] Failed to spawn AI Cripple Entity!");
        return false;
    }

    Logger::Info("[ScriptBridge] AI Cripple Entity created successfully");
    return true;
}

bool ScriptBridge::SetPlayerInvincible(bool invincible) {
    bool s_IsAICrippleEntityCreated = m_AICrippleEntity;

    if (!s_IsAICrippleEntityCreated) {
        s_IsAICrippleEntityCreated = CreateAICrippleEntity();
    }

    if (s_IsAICrippleEntityCreated) {
        const std::string s_PinName = invincible ? "SetHeroInvincible" : "SetHeroVulnerable";
        m_AICrippleEntity.SignalInputPin(s_PinName);
        Logger::Info("[ScriptBridge] Sent signal: {}", s_PinName);
        return true;
    }

    return false;
}

bool ScriptBridge::SetPlayerInvisible(bool invisible) {
    bool s_IsAICrippleEntityCreated = m_AICrippleEntity;

    if (!s_IsAICrippleEntityCreated) {
        s_IsAICrippleEntityCreated = CreateAICrippleEntity();
    }

    if (s_IsAICrippleEntityCreated) {
        const std::string s_PinName = invisible ? "SetHeroHidden" : "SetHeroVisible";
        m_AICrippleEntity.SignalInputPin(s_PinName);
        Logger::Info("[ScriptBridge] Sent signal: {}", s_PinName);
        return true;
    }

    return false;
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnLoadScene, ZEntitySceneContext* th, SSceneInitParameters& p_Params) {
    Logger::Debug("Loading scene: {}", p_Params.m_SceneResource.c_str());
    return HookResult<void>(HookAction::Continue());
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene) {
    // Clean up AICrippleEntity when scene is cleared
    if (m_AICrippleEntity.m_pEntity) {
        Functions::ZEntityManager_DeleteEntity->Call(Globals::EntityManager, m_AICrippleEntity, {});
        m_AICrippleEntity = {};
        Logger::Debug("[ScriptBridge] AI Cripple Entity cleaned up");
    }
    return HookResult<void>(HookAction::Continue());
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnActorCreated, ZActor* th, ZComponentCreateInfo* createInfo) {
    // Let the original constructor run first
    p_Hook->CallOriginal(th, createInfo);

    
    // Return without calling original again (we already called it above)
    return HookResult<void>(HookAction::Return());
}

DEFINE_ZHM_PLUGIN(ScriptBridge);
