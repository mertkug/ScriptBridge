#include "ScriptBridge.h"

#include <Glacier/ZMath.h>

#include "scripting/LuaBinder.h"
#include "scripting/ScriptManager.h"
#include "scripting/TimerSystem.h"
#include "features/PlayerFeatures.h"
#include "features/EntityFeatures.h"

#include <Logging.h>
#include <IconsMaterialDesign.h>
#include <Globals.h>
#include <Functions.h>
#include <Glacier/ZGameLoopManager.h>
#include <Glacier/ZScene.h>
#include <Glacier/ZModule.h>
#include <filesystem>
#include <cstring>

// -------------------------------------------------------------------------
// UI IMPLEMENTATION
// -------------------------------------------------------------------------
void ScriptBridge::OnDrawUI(bool p_HasFocus) {
    // Don't draw if shutting down or menu not focused/visible
    if (m_PendingShutdown || !p_HasFocus || !m_ShowMessage) {
        return;
    }
    // First, let loaded scripts draw their UIs
    ScriptManager::Get().DrawScriptUIs();

    const auto s_menuOpened = ImGui::Begin("ScriptBridge", &m_ShowMessage);

    // Then draw the main ScriptBridge window
    if (s_menuOpened) {
        ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_FirstUseEver);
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
                ShellExecuteA(nullptr, "open", path.string().c_str(), NULL, NULL, SW_SHOWDEFAULT);
            }

            ImGui::Separator();
            ImGui::Text("Scripts Path: %s", scriptMgr.GetScriptsPath().string().c_str());
            ImGui::Text("Scripts Found: %d", static_cast<int>(scripts.size()));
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

                    ImGui::SameLine(ImGui::GetWindowWidth() - 200);

                    // UI Toggle button (only if script has OnDrawUI)
                    if (script.isLoaded && scriptMgr.HasScriptUI(script.name)) {
                        if (script.showUI) {
                            if (ImGui::SmallButton(ICON_MD_VISIBILITY)) {
                                scriptMgr.ToggleScriptUI(script.name);
                            }
                        } else {
                            if (ImGui::SmallButton(ICON_MD_VISIBILITY_OFF)) {
                                scriptMgr.ToggleScriptUI(script.name);
                            }
                        }
                        if (ImGui::IsItemHovered()) {
                            ImGui::SetTooltip(script.showUI ? "Hide UI" : "Show UI");
                        }
                        ImGui::SameLine();
                    }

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
    }
    ImGui::End();
}
// -------------------------------------------------------------------------
// BOILERPLATE
// -------------------------------------------------------------------------
void ScriptBridge::OnEngineInitialized() {
    Logger::Info("ScriptBridge initialized...");

    // Patch to prevent freeing of entity blueprint data
    uint8_t s_Nop[0x45] = {};
    std::memset(s_Nop, 0x90, sizeof(s_Nop));

    if (!SDK()->PatchCode(
        "\x48\x85\xDB\x74\x00\xE8\x00\x00\x00\x00\x48\x8B\x08\x48\x85\xC9\x75\x00\xE8\x00\x00\x00\x00\x48\x8B\x48\x10\x48\x8B\x01\xEB\x00\x48\x8B\x01\x48\x8B\xD3\xFF\x50\x48\x48\x8B\xC8\x48\x85\xC0\x74\x00\x48\x8B\x00\x48\x8B\xD3\xFF\x50\x48\x48\xC7\x86\xA0\x01\x00\x00",
        "xxxx?x????xxxxxxx?x????xxxxxxxx?xxxxxxxxxxxxxxxx?xxxxxxxxxxxxxxxx",
        s_Nop,
        sizeof(s_Nop),
        0
    )) {
        Logger::Error("[ScriptBridge] Could not patch ZTemplateEntityBlueprintFactory data freeing.");
    }

    if (!SDK()->PatchCode(
        "\x48\x85\xFF\x74\x00\xE8\x00\x00\x00\x00\x48\x8B\x08\x48\x85\xC9\x75\x00\xE8\x00\x00\x00\x00\x48\x8B\x48\x10\x48\x8B\x01\xEB\x00\x48\x8B\x01\x48\x8B\xD7\xFF\x50\x48\x48\x8B\xC8\x48\x85\xC0\x74\x00\x48\x8B\x00\x48\x8B\xD7\xFF\x50\x48\x48\xC7\x83\xA0\x01\x00\x00",
        "xxxx?x????xxxxxxx?x????xxxxxxxx?xxxxxxxxxxxxxxxx?xxxxxxxxxxxxxxxx",
        s_Nop,
        sizeof(s_Nop),
        0
    )) {
        Logger::Error("[ScriptBridge] Could not patch ZTemplateEntityBlueprintFactory brick data freeing.");
    }

    // Create Lua state as unique_ptr
    m_Lua = std::make_unique<sol::state>();
    
    // Initialize Lua
    m_Lua->open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::package, sol::lib::table, sol::lib::io);
    LuaBinder::BindAll(*m_Lua);

    // Initialize Timer System
    TimerSystem::Get().Initialize(*m_Lua);

    // Initialize Script Manager (loads .lua files from scripts folder)
    ScriptManager::Get().Initialize(*m_Lua);

    // Register frame update for hot-reload checking
    const ZMemberDelegate<ScriptBridge, void(const SGameUpdateEvent&)> s_Delegate(this, &ScriptBridge::OnFrameUpdate);
    Globals::GameLoopManager->RegisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);

    Hooks::ZEntitySceneContext_LoadScene->AddDetour(this, &ScriptBridge::OnLoadScene);
    Hooks::ZEntitySceneContext_ClearScene->AddDetour(this, &ScriptBridge::OnClearScene);
    Hooks::ZActor_ZActor->AddDetour(this, &ScriptBridge::OnActorCreated);
    Hooks::ZSecuritySystemCameraManager_OnFrameUpdate->AddDetour(this, &ScriptBridge::ZSecuritySystemCameraManager_OnFrameUpdate);
    Hooks::ZSecuritySystemCamera_FrameUpdate->AddDetour(this, &ScriptBridge::ZSecuritySystemCamera_FrameUpdate);
}

ScriptBridge::~ScriptBridge() {
    m_PendingShutdown.store(true);

    int waitCount = 0;
    while (!m_ShutdownComplete.load() && waitCount < 100) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        waitCount++;
    }
    
    const ZMemberDelegate<ScriptBridge, void(const SGameUpdateEvent&)> s_Delegate(this, &ScriptBridge::OnFrameUpdate);
    Globals::GameLoopManager->UnregisterFrameUpdate(s_Delegate, 1, EUpdateMode::eUpdatePlayMode);
}

void ScriptBridge::OnDrawMenu() {
    if (ImGui::Button(ICON_MD_LOCAL_FIRE_DEPARTMENT " ScriptBridge")) {
        m_ShowMessage = !m_ShowMessage;
    }
}

void ScriptBridge::OnFrameUpdate(const SGameUpdateEvent &p_UpdateEvent) {
    if (m_PendingShutdown.load()) {
        TimerSystem::Get().Shutdown();
        ScriptManager::Get().Shutdown();
        m_LuaGetCameraData = sol::protected_function();
        m_LuaSetCameraFov = sol::protected_function();
        m_Lua.reset();


        m_ShutdownComplete.store(true);
        return;
    }

    float deltaTime = p_UpdateEvent.m_RealTimeDelta.ToSeconds();
    TimerSystem::Get().Update(deltaTime);

    static float checkTimer = 0.0f;
    checkTimer += deltaTime;

    if (checkTimer >= 1.0f) {
        checkTimer = 0.0f;
        ScriptManager::Get().CheckForChanges();
    }
}

// -------------------------------------------------------------------------
// SCENE HOOKS
// -------------------------------------------------------------------------

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnLoadScene, ZEntitySceneContext* th, SSceneInitParameters& p_Params) {
    Logger::Debug("[ScriptBridge] Loading scene: {}", p_Params.m_SceneResource.c_str());

    // Invalidate entity cache on new scene
    EntityFeatures::Get().InvalidateCache();

    // Initialize PlayerFeatures when scene loads
    PlayerFeatures::Get().Initialize();

    // Load autorun scripts
    ScriptManager::Get().LoadAutorunScripts();

    return {HookAction::Continue()};
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnClearScene, ZEntitySceneContext* th, bool p_FullyUnloadScene) {
    Logger::Debug("[ScriptBridge] Clearing scene");

    // Invalidate entity cache when scene is cleared
    EntityFeatures::Get().InvalidateCache();

    // Cleanup PlayerFeatures when scene is cleared
    PlayerFeatures::Get().Shutdown();

    return {HookAction::Continue()};
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, OnActorCreated, ZActor* p_Actor, ZComponentCreateInfo* p_CreateInfo) {
    // Notify script manager for Lua callbacks
    ScriptManager::Get().OnActorCreated(p_Actor);
    return HookResult<void>(HookAction::Continue());
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, ZSecuritySystemCameraManager_OnFrameUpdate, ZSecuritySystemCameraManager* th, const SGameUpdateEvent* const updateEvent) {
    if (PlayerFeatures::Get().IsInvisible()) {
        return HookResult<void>(HookAction::Return());
    }
    return HookResult<void>(HookAction::Continue());
}

DEFINE_PLUGIN_DETOUR(ScriptBridge, void, ZSecuritySystemCamera_FrameUpdate, ZSecuritySystemCamera* th, const SGameUpdateEvent* const updateEvent) {
    if (PlayerFeatures::Get().IsInvisible()) {
        return HookResult<void>(HookAction::Return());
    }
    return HookResult<void>(HookAction::Continue());
}

DEFINE_ZHM_PLUGIN(ScriptBridge);
