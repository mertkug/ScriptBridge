#include "ScriptManager.h"
#include "LuaValidator.h"
#include "ImGuiStackTracker.h"
#include "TimerSystem.h"
#include <Logging.h>
#include <fstream>
#include <sstream>
#include <Glacier/ZActor.h>
#include <imgui.h>

ScriptManager& ScriptManager::Get() {
    static ScriptManager instance;
    return instance;
}

void ScriptManager::Initialize(sol::state& lua, const std::filesystem::path& scriptsPath) {
    m_Lua = &lua;

    // Determine scripts path
    if (scriptsPath.empty()) {
        // Default: mods/ScriptBridge/scripts/
        // Get the DLL location (ScriptBridge.dll is in mods/ folder)
        char modulePath[MAX_PATH] = {0};
        HMODULE hModule = GetModuleHandleA("ScriptBridge.dll");

        if (hModule) {
            GetModuleFileNameA(hModule, modulePath, MAX_PATH);
            std::filesystem::path dllPath(modulePath);
            // DLL is at: mods/ScriptBridge.dll
            // Scripts should be at: mods/ScriptBridge/scripts/
            m_ScriptsPath = dllPath.parent_path() / "ScriptBridge" / "scripts";
        } else {
            // Fallback: use current working directory
            m_ScriptsPath = std::filesystem::current_path() / "mods" / "ScriptBridge" / "scripts";
            Logger::Warn("[ScriptManager] Could not find ScriptBridge.dll handle, using fallback path");
        }
    } else {
        m_ScriptsPath = scriptsPath;
    }

    Logger::Info("[ScriptManager] Scripts folder: {}", m_ScriptsPath.string());

    // Try to create directories, but don't fail if we can't
    try {
        if (!std::filesystem::exists(m_ScriptsPath)) {
            std::filesystem::create_directories(m_ScriptsPath);
            Logger::Info("[ScriptManager] Created scripts directory");
        }

        auto autorunPath = m_ScriptsPath / "autorun";
        if (!std::filesystem::exists(autorunPath)) {
            std::filesystem::create_directories(autorunPath);
        }
    } catch (const std::exception& e) {
        // Not a fatal error - scripts are optional
        Logger::Warn("[ScriptManager] Could not create scripts directory: {} (scripts are optional)", e.what());
    }

    // Initial scan (will just find nothing if folder doesn't exist)
    RefreshScriptList();

    if (m_Scripts.empty()) {
        Logger::Info("[ScriptManager] Initialized. No scripts found (this is OK - scripts are optional)");
    } else {
        Logger::Info("[ScriptManager] Initialized. Found {} scripts.", m_Scripts.size());
    }
}

void ScriptManager::Shutdown() {
    // Don't log here - logger might already be destroyed during mod unload

    // Call OnUnload for all loaded scripts (without logging)
    for (auto& script : m_Scripts) {
        if (script.isLoaded) {
            // Don't call UnloadScript as it logs - just clear state
            script.isLoaded = false;
        }
    }

    m_Scripts.clear();
    m_Environments.clear();
    m_Lua = nullptr;
}

void ScriptManager::RefreshScriptList() {
    // Keep track of currently loaded scripts
    std::unordered_map<std::string, bool> wasLoaded;
    for (const auto& script : m_Scripts) {
        wasLoaded[script.name] = script.isLoaded;
    }

    m_Scripts.clear();

    // Scan main scripts folder
    if (std::filesystem::exists(m_ScriptsPath)) {
        ScanDirectory(m_ScriptsPath, false);
    }

    // Scan autorun folder
    auto autorunPath = m_ScriptsPath / "autorun";
    if (std::filesystem::exists(autorunPath)) {
        ScanDirectory(autorunPath, true);
    }

    // Restore loaded state
    for (auto& script : m_Scripts) {
        auto it = wasLoaded.find(script.name);
        if (it != wasLoaded.end()) {
            script.isLoaded = it->second;
        }
    }

    Logger::Debug("[ScriptManager] Refreshed. {} scripts found.", m_Scripts.size());
}

void ScriptManager::ScanDirectory(const std::filesystem::path& dir, bool isAutorun) {
    try {
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".lua") {
                ScriptInfo info;
                info.name = entry.path().stem().string();
                info.path = entry.path();
                info.isAutorun = isAutorun;
                info.lastModified = std::filesystem::last_write_time(entry.path());
                info.showUI = false;  // UI varsayılan olarak kapalı

                m_Scripts.push_back(info);

                Logger::Debug("[ScriptManager] Found script: {} (autorun: {})",
                    info.name, isAutorun ? "yes" : "no");
            }
        }
    } catch (const std::exception& e) {
        Logger::Error("[ScriptManager] Error scanning {}: {}", dir.string(), e.what());
    }
}

bool ScriptManager::LoadScript(const std::string& scriptName) {
    if (!m_Lua) {
        Logger::Error("[ScriptManager] Lua state not initialized!");
        return false;
    }

    ScriptInfo* script = FindScript(scriptName);
    if (!script) {
        Logger::Error("[ScriptManager] Script not found: {}", scriptName);
        return false;
    }

    // Read file contents
    std::ifstream file(script->path);
    if (!file.is_open()) {
        script->hasError = true;
        script->lastError = "Failed to open file";
        Logger::Error("[ScriptManager] Failed to open: {}", script->path.string());
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string code = buffer.str();
    file.close();

    // =========================================================================
    // VALIDATION STEP (Security & Correctness)
    // =========================================================================
    if (m_ValidationMode != ValidationMode::Disabled) {
        auto validationResult = LuaValidator::ValidateScript(*m_Lua, code, script->name);
        
        // Log warnings regardless of mode
        for (const auto& warning : validationResult.warnings) {
            Logger::Warn("[ScriptManager] Script '{}': {}", scriptName, warning);
        }
        
        // Handle errors based on validation mode
        if (!validationResult.isValid) {
            if (m_ValidationMode == ValidationMode::Strict) {
                script->hasError = true;
                script->lastError = "Validation failed:\n";
                for (const auto& error : validationResult.errors) {
                    script->lastError += "  - " + error + "\n";
                    Logger::Error("[ScriptManager] Script '{}': {}", scriptName, error);
                }
                return false;
            } else {
                // WarnOnly mode - log but continue
                for (const auto& error : validationResult.errors) {
                    Logger::Warn("[ScriptManager] Script '{}' (warning): {}", scriptName, error);
                }
            }
        }
    }

    // =========================================================================
    // CREATE SANDBOXED ENVIRONMENT
    // =========================================================================
    sol::environment env = LuaValidator::CreateSandboxedEnvironment(*m_Lua);

    // Add script-specific globals
    env["SCRIPT_NAME"] = script->name;
    env["SCRIPT_PATH"] = script->path.string();

    // Execute script in sandbox
    auto result = m_Lua->safe_script(code, env, sol::script_pass_on_error);
    if (!result.valid()) {
        sol::error err = result;
        script->hasError = true;
        script->lastError = LuaValidator::EnhanceError(err.what());
        Logger::Error("[ScriptManager] Error loading '{}': {}", scriptName, script->lastError);
        return false;
    }

    // Structure validation (check callbacks are correct)
    if (m_ValidationMode != ValidationMode::Disabled) {
        auto structResult = LuaValidator::ValidateStructure(env, scriptName);
        if (!structResult.isValid) {
            if (m_ValidationMode == ValidationMode::Strict) {
                script->hasError = true;
                script->lastError = "Structure validation failed:\n";
                for (const auto& error : structResult.errors) {
                    script->lastError += "  - " + error + "\n";
                    Logger::Error("[ScriptManager] Script '{}': {}", scriptName, error);
                }
                return false;
            } else {
                for (const auto& error : structResult.errors) {
                    Logger::Warn("[ScriptManager] Script '{}': {}", scriptName, error);
                }
            }
        }
    }

    m_Environments[scriptName] = std::move(env);
    script->isLoaded = true;
    script->hasError = false;
    script->lastError.clear();
    script->lastModified = std::filesystem::last_write_time(script->path);

    // Call OnLoad
    auto& scriptEnv = m_Environments[scriptName];
    sol::optional<sol::function> onLoad = scriptEnv["OnLoad"];
    if (onLoad) {
        auto loadResult = onLoad.value()();
        if (!loadResult.valid()) {
            sol::error err = loadResult;
            Logger::Warn("[ScriptManager] OnLoad error in '{}': {}", scriptName, LuaValidator::EnhanceError(err.what()));
        }
    }

    Logger::Info("[ScriptManager] Loaded: {}", scriptName);
    return true;
}

bool ScriptManager::UnloadScript(const std::string& scriptName) {
    ScriptInfo* script = FindScript(scriptName);
    if (!script || !script->isLoaded) {
        return false;
    }

    // Cancel all timers for this script
    TimerSystem::Get().CancelAllForScript(scriptName);

    // Call OnUnload if exists
    auto it = m_Environments.find(scriptName);
    if (it != m_Environments.end()) {
        sol::optional<sol::function> onUnload = it->second["OnUnload"];
        if (onUnload) {
            auto result = onUnload.value()();
            if (!result.valid()) {
                sol::error err = result;
                Logger::Warn("[ScriptManager] OnUnload error in '{}': {}", scriptName, err.what());
            }
        }

        m_Environments.erase(it);
    }

    script->isLoaded = false;
    Logger::Info("[ScriptManager] Unloaded script: {}", scriptName);
    return true;
}

bool ScriptManager::ReloadScript(const std::string& scriptName) {
    UnloadScript(scriptName);
    return LoadScript(scriptName);
}

void ScriptManager::LoadAutorunScripts() {
    Logger::Info("[ScriptManager] Loading autorun scripts...");

    for (auto& script : m_Scripts) {
        if (script.isAutorun && !script.isLoaded) {
            LoadScript(script.name);
        }
    }
}

void ScriptManager::CheckForChanges() {
    if (!m_HotReloadEnabled) return;

    bool needsRefresh = false;

    // Check for modified or deleted files
    for (auto& script : m_Scripts) {
        try {
            // Check if file still exists
            if (!std::filesystem::exists(script.path)) {
                Logger::Info("[ScriptManager] Script '{}' was deleted, refreshing list...", script.name);
                needsRefresh = true;
                break;
            }

            // Check for modifications (only for loaded scripts)
            if (script.isLoaded) {
                auto currentModTime = std::filesystem::last_write_time(script.path);
                if (currentModTime != script.lastModified) {
                    Logger::Info("[ScriptManager] Detected change in '{}', reloading...", script.name);
                    ReloadScript(script.name);
                }
            }
        } catch (...) {
            // File might be temporarily unavailable during save
        }
    }

    // Check for new files by comparing directory contents
    if (!needsRefresh) {
        try {
            size_t fileCount = 0;

            if (std::filesystem::exists(m_ScriptsPath)) {
                for (const auto& entry : std::filesystem::directory_iterator(m_ScriptsPath)) {
                    if (entry.is_regular_file() && entry.path().extension() == ".lua") {
                        fileCount++;
                    }
                }
            }

            auto autorunPath = m_ScriptsPath / "autorun";
            if (std::filesystem::exists(autorunPath)) {
                for (const auto& entry : std::filesystem::directory_iterator(autorunPath)) {
                    if (entry.is_regular_file() && entry.path().extension() == ".lua") {
                        fileCount++;
                    }
                }
            }

            // If file count changed, refresh
            if (fileCount != m_Scripts.size()) {
                needsRefresh = true;
            }
        } catch (...) {}
    }

    if (needsRefresh) {
        RefreshScriptList();
    }
}

void ScriptManager::DrawScriptUIs() {
    if (!m_Lua) return;

    for (auto& script : m_Scripts) {
        if (!script.isLoaded || !script.showUI) continue;

        auto it = m_Environments.find(script.name);
        if (it == m_Environments.end()) continue;

        // Reset stack tracker before each script
        ImGuiStackTracker::Reset();

        // Check if script has OnDrawUI function
        sol::optional<sol::function> onDrawUI = it->second["OnDrawUI"];
        if (onDrawUI) {
            // showUI'ı reference olarak geçir ki script kapatabilsin
            auto result = onDrawUI.value()(std::ref(script.showUI));
            if (!result.valid()) {
                sol::error err = result;
                Logger::Warn("[ScriptManager] OnDrawUI error in '{}': {}", script.name, err.what());
            }
        }

        // Check for unbalanced ImGui Begin/End calls
        if (!ImGuiStackTracker::IsBalanced()) {
            int windowDepth = ImGuiStackTracker::GetWindowDepth();
            int childDepth = ImGuiStackTracker::GetChildDepth();
            int popupDepth = ImGuiStackTracker::GetPopupDepth();
            int comboDepth = ImGuiStackTracker::GetComboDepth();
            
            Logger::Warn("[ScriptManager] Script '{}' has unbalanced ImGui calls! "
                "Windows: {}, Children: {}, Popups: {}, Combos: {}",
                script.name, windowDepth, childDepth, popupDepth, comboDepth);
            
            // Auto-recovery: close unclosed elements
            while (ImGuiStackTracker::GetComboDepth() > 0) {
                ImGui::EndCombo();
                ImGuiStackTracker::OnEndCombo();
            }
            while (ImGuiStackTracker::GetPopupDepth() > 0) {
                ImGui::EndPopup();
                ImGuiStackTracker::OnEndPopup();
            }
            while (ImGuiStackTracker::GetChildDepth() > 0) {
                ImGui::EndChild();
                ImGuiStackTracker::OnEndChild();
            }
            while (ImGuiStackTracker::GetWindowDepth() > 0) {
                ImGui::End();
                ImGuiStackTracker::OnEnd();
            }
        }
    }
}

void ScriptManager::ToggleScriptUI(const std::string& scriptName) {
    ScriptInfo* script = FindScript(scriptName);
    if (script && script->isLoaded) {
        script->showUI = !script->showUI;
    }
}

bool ScriptManager::HasScriptUI(const std::string& scriptName) const {
    for (const auto& script : m_Scripts) {
        if (script.name == scriptName && script.isLoaded) {
            auto it = m_Environments.find(scriptName);
            if (it != m_Environments.end()) {
                sol::optional<sol::function> onDrawUI = it->second["OnDrawUI"];
                return onDrawUI.has_value();
            }
        }
    }
    return false;
}

void ScriptManager::OnActorCreated(ZActor* p_Actor) {
    // Forward to all scripts
    CallGlobal("OnActorCreated", p_Actor);
}

ScriptManager::ScriptInfo* ScriptManager::FindScript(const std::string& name) {
    for (auto& script : m_Scripts) {
        if (script.name == name) {
            return &script;
        }
    }
    return nullptr;
}
