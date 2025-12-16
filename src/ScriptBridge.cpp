#include "ScriptBridge.h"

#include <Glacier/ZMath.h>

#include "scripting/LuaBinder.h"
#include "scripting/ScriptManager.h"
#include "features/PlayerFeatures.h"

#include <Logging.h>
#include <IconsMaterialDesign.h>
#include <Globals.h>
#include <Functions.h>
#include <Glacier/ZGameLoopManager.h>
#include <Glacier/ZScene.h>
#include <Glacier/ZModule.h>
#include <filesystem>

// -------------------------------------------------------------------------
// UI IMPLEMENTATION
// -------------------------------------------------------------------------
void ScriptBridge::OnDrawUI(bool p_HasFocus) {
    // First, let loaded scripts draw their UIs
    ScriptManager::Get().DrawScriptUIs();

    // Then draw the main ScriptBridge window
    if (m_ShowMessage) {
        ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("ScriptBridge Mod", &m_ShowMessage)) {

            // ---------------------------------------------------------
            // PLAYER FEATURES SECTION (Built-in C++ features)
            // ---------------------------------------------------------
            /*if (ImGui::CollapsingHeader("Player Features", ImGuiTreeNodeFlags_DefaultOpen)) {
                auto& player = PlayerFeatures::Get();

                if (player.IsValid()) {
                    ImGui::TextColored(ImVec4(0, 1, 0, 1), "Player Active");
                    ImGui::Separator();

                    // Position
                    SVector3 pos = player.GetPosition();
                    ImGui::Text("Position: (%.2f, %.2f, %.2f)", pos.x, pos.y, pos.z);

                    // Outfit
                    ImGui::Text("Outfit: %s", player.GetOutfitName().c_str());
                    ImGui::Text("Outfit Charset: %d | Variation: %d",
                        player.GetOutfitCharset(), player.GetOutfitVariation());

                    ImGui::Separator();

                    // Status
                    ImGui::Text("Invincible: %s", player.IsInvincible() ? "Yes" : "No");
                    ImGui::Text("Invisible: %s", player.IsInvisible() ? "Yes" : "No");

                    ImGui::Separator();

                    // Toggle Buttons
                    if (ImGui::Button(player.IsInvincible() ? "Disable Invincibility" : "Enable Invincibility")) {
                        player.SetInvincible(!player.IsInvincible());
                    }

                    ImGui::SameLine();

                    if (ImGui::Button(player.IsInvisible() ? "Disable Invisibility" : "Enable Invisibility")) {
                        player.SetInvisible(!player.IsInvisible());
                    }

                    ImGui::Separator();

                    // Teleport
                    static float teleportPos[3] = {0, 0, 0};
                    ImGui::InputFloat3("Teleport To", teleportPos);
                    if (ImGui::Button("Teleport")) {
                        player.SetPosition(teleportPos[0], teleportPos[1], teleportPos[2]);
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Copy Current Pos")) {
                        SVector3 currentPos = player.GetPosition();
                        teleportPos[0] = currentPos.x;
                        teleportPos[1] = currentPos.y;
                        teleportPos[2] = currentPos.z;
                    }

                } else {
                    ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "No Player Found");
                    ImGui::TextWrapped("Load into a level to use player features.");
                }
            }*/

            // ---------------------------------------------------------
            // LUA SCRIPTS SECTION
            // ---------------------------------------------------------
            if (ImGui::CollapsingHeader("Lua Scripts", ImGuiTreeNodeFlags_DefaultOpen)) {
                auto& scriptMgr = ScriptManager::Get();
                const auto& scripts = scriptMgr.GetScripts();

                // Hot reload toggle
                bool hotReload = scriptMgr.IsHotReloadEnabled();
                if (ImGui::Checkbox("Hot Reload", &hotReload)) {
                    scriptMgr.SetHotReloadEnabled(hotReload);
                }

                ImGui::SameLine();
                if (ImGui::Button("Refresh")) {
                    scriptMgr.RefreshScriptList();
                }

                ImGui::SameLine();
                if (ImGui::Button("Open Folder")) {
                    // Create folder if it doesn't exist, then open in explorer
                    auto path = scriptMgr.GetScriptsPath();
                    try {
                        if (!std::filesystem::exists(path)) {
                            std::filesystem::create_directories(path);
                            std::filesystem::create_directories(path / "autorun");
                        }
                    } catch (...) {}
                    ShellExecuteA(NULL, "open", path.string().c_str(), NULL, NULL, SW_SHOWDEFAULT);
                }

                ImGui::Separator();
                ImGui::Text("Scripts Path: %s", scriptMgr.GetScriptsPath().string().c_str());
                ImGui::Text("Scripts Found: %d", (int)scripts.size());
                ImGui::Separator();

                if (scripts.empty()) {
                    ImGui::TextColored(ImVec4(1, 1, 0, 1), "No scripts found.");
                    ImGui::TextWrapped("Place .lua files in the scripts folder.");
                    ImGui::TextWrapped("Scripts in 'autorun/' subfolder will load automatically.");
                } else {
                    // List scripts
                    for (const auto& script : scripts) {
                        ImGui::PushID(script.name.c_str());

                        // Status icon
                        if (script.hasError) {
                            ImGui::TextColored(ImVec4(1, 0, 0, 1), ICON_MD_ERROR);
                        } else if (script.isLoaded) {
                            ImGui::TextColored(ImVec4(0, 1, 0, 1), ICON_MD_CHECK_CIRCLE);
                        } else {
                            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), ICON_MD_CIRCLE);
                        }

                        ImGui::SameLine();

                        // Script name (with autorun badge)
                        if (script.isAutorun) {
                            ImGui::Text("%s [autorun]", script.name.c_str());
                        } else {
                            ImGui::Text("%s", script.name.c_str());
                        }

                        ImGui::SameLine(ImGui::GetWindowWidth() - 150);

                        // Load/Unload button
                        if (script.isLoaded) {
                            if (ImGui::SmallButton("Unload")) {
                                scriptMgr.UnloadScript(script.name);
                            }
                            ImGui::SameLine();
                            if (ImGui::SmallButton("Reload")) {
                                scriptMgr.ReloadScript(script.name);
                            }
                        } else {
                            if (ImGui::SmallButton("Load")) {
                                scriptMgr.LoadScript(script.name);
                            }
                        }

                        // Show error if any
                        if (script.hasError && !script.lastError.empty()) {
                            ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "  Error: %s", script.lastError.c_str());
                        }

                        ImGui::PopID();
                    }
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

    // Initialize Lua
    m_Lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::package, sol::lib::table, sol::lib::io);
    LuaBinder::BindAll(m_Lua);

    // Initialize Script Manager (loads .lua files from scripts folder)
    ScriptManager::Get().Initialize(m_Lua);


    // Register frame update for hot-reload checking
    const ZMemberDelegate<ScriptBridge, void(const SGameUpdateEvent&)> s_Delegate(this, &ScriptBridge::OnFrameUpdate);
    Globals::GameLoopManager->RegisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);

    Hooks::ZEntitySceneContext_LoadScene->AddDetour(this, &ScriptBridge::OnLoadScene);
    Hooks::ZEntitySceneContext_ClearScene->AddDetour(this, &ScriptBridge::OnClearScene);
    Hooks::ZActor_ZActor->AddDetour(this, &ScriptBridge::OnActorCreated);
}

ScriptBridge::~ScriptBridge() {
    // Shutdown Script Manager
    ScriptManager::Get().Shutdown();

    const ZMemberDelegate<ScriptBridge, void(const SGameUpdateEvent&)> s_Delegate(this, &ScriptBridge::OnFrameUpdate);
    Globals::GameLoopManager->UnregisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);
}

void ScriptBridge::OnDrawMenu() {
    if (ImGui::Button(ICON_MD_LOCAL_FIRE_DEPARTMENT " ScriptBridge")) {
        m_ShowMessage = !m_ShowMessage;
    }
}

void ScriptBridge::OnFrameUpdate(const SGameUpdateEvent &p_UpdateEvent) {
    // Check for script file changes (hot-reload)
    static float checkTimer = 0.0f;
    checkTimer += p_UpdateEvent.m_RealTimeDelta.ToSeconds();

    if (checkTimer >= 1.0f) { // Check every second
        checkTimer = 0.0f;
        ScriptManager::Get().CheckForChanges();
    }
}

// -------------------------------------------------------------------------
// SCENE HOOKS
// -------------------------------------------------------------------------

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnLoadScene, ZEntitySceneContext* th, SSceneInitParameters& p_Params) {
    Logger::Debug("[ScriptBridge] Loading scene: {}", p_Params.m_SceneResource.c_str());

    // Initialize PlayerFeatures when scene loads
    PlayerFeatures::Get().Initialize();

    // Load autorun scripts
    ScriptManager::Get().LoadAutorunScripts();

    return HookResult<void>(HookAction::Continue());
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene) {
    Logger::Debug("[ScriptBridge] Clearing scene");

    // Cleanup PlayerFeatures when scene is cleared
    PlayerFeatures::Get().Shutdown();

    return HookResult<void>(HookAction::Continue());
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnActorCreated, ZActor* th, ZComponentCreateInfo* createInfo) {
    p_Hook->CallOriginal(th, createInfo);
    return HookResult<void>(HookAction::Return());
}

DEFINE_ZHM_PLUGIN(ScriptBridge);
