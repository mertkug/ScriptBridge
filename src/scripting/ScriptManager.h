#pragma once

#include <sol/sol.hpp>
#include <string>
#include <vector>
#include <filesystem>
#include <Logging.h>
#include <unordered_map>

/**
 * @brief Validation mode for Lua scripts
 */
enum class ValidationMode {
    Disabled,   // No validation (legacy behavior)
    WarnOnly,   // Log warnings but allow load
    Strict      // Block loading on any validation error
};

/**
 * @brief Manages Lua script files for ScriptBridge
 *
 * Features:
 * - Load .lua files from scripts/ directory
 * - Hot-reload on file change
 * - Script validation (security + correctness)
 * - Script enable/disable
 * - Error handling and reporting
 *
 * Directory Structure:
 *   mods/ScriptBridge/scripts/
 *     ├── autorun/          <- Scripts that run automatically on load
 *     │   └── godmode.lua
 *     ├── my_script.lua     <- Manual scripts
 *     └── another.lua
 */
class ScriptManager {
public:
    struct ScriptInfo {
        std::string name;           // Display name (filename without extension)
        std::filesystem::path path; // Full path to file
        bool isLoaded = false;      // Currently loaded?
        bool isAutorun = false;     // In autorun folder?
        bool hasError = false;      // Had error on last load?
        bool showUI = false;        // UI visibility state
        std::string lastError;      // Last error message
        std::filesystem::file_time_type lastModified; // For hot-reload
    };

    // Singleton
    static ScriptManager& Get();

    ScriptManager() = default; // Explicitly default constructor

    /**
     * @brief Initialize the script manager
     * @param lua Reference to the Lua state
     * @param scriptsPath Path to scripts folder (default: mods/ScriptBridge/scripts)
     */
    void Initialize(sol::state& lua, const std::filesystem::path& scriptsPath = "");

    /**
     * @brief Shutdown and cleanup
     */
    void Shutdown();

    /**
     * @brief Scan scripts directory and update script list
     */
    void RefreshScriptList();

    /**
     * @brief Load a specific script by name
     * @param scriptName Name of the script (without .lua extension)
     * @return true if loaded successfully
     */
    bool LoadScript(const std::string& scriptName);

    /**
     * @brief Unload a script (call its OnUnload if exists)
     */
    bool UnloadScript(const std::string& scriptName);

    /**
     * @brief Reload a script (unload then load)
     */
    bool ReloadScript(const std::string& scriptName);

    /**
     * @brief Load all scripts in autorun folder
     */
    void LoadAutorunScripts();

    /**
     * @brief Check for file changes and hot-reload if needed
     * Call this periodically (e.g., every frame or every second)
     */
    void CheckForChanges();

    /**
     * @brief Get list of all discovered scripts
     */
    const std::vector<ScriptInfo>& GetScripts() const { return m_Scripts; }

    /**
     * @brief Get scripts folder path
     */
    const std::filesystem::path& GetScriptsPath() const { return m_ScriptsPath; }

    /**
     * @brief Call a global function in all loaded scripts
     * e.g., CallGlobal("OnUpdate", deltaTime)
     */
    template<typename... Args>
    void CallGlobal(const std::string& functionName, Args&&... args) {
        for (auto& script : m_Scripts) {
            if (script.isLoaded && !script.hasError) {
                auto env = m_Environments[script.name];
                sol::protected_function func = env[functionName];
                if (func.valid()) {
                    auto result = func(std::forward<Args>(args)...);
                    if (!result.valid()) {
                        sol::error err = result;
                        script.hasError = true;
                        script.lastError = err.what();
                        Logger::Error("[ScriptManager] Error in script '{}' function '{}': {}", script.name, functionName, err.what());
                    }
                }
            }
        }
    }

    /**
     * @brief Called when an actor is created
     */
    void OnActorCreated(class ZActor* p_Actor);

    /**
     * @brief Enable/disable hot-reload
     */
    void SetHotReloadEnabled(bool enabled) { m_HotReloadEnabled = enabled; }
    bool IsHotReloadEnabled() const { return m_HotReloadEnabled; }

    /**
     * @brief Set/get validation mode
     */
    void SetValidationMode(ValidationMode mode) { m_ValidationMode = mode; }
    ValidationMode GetValidationMode() const { return m_ValidationMode; }

    /**
     * @brief Draw UI for all loaded scripts
     * Calls OnDrawUI() function in each loaded script's environment
     */
    void DrawScriptUIs();
    void ToggleScriptUI(const std::string& scriptName);
    bool HasScriptUI(const std::string& scriptName) const;

    ScriptManager(const ScriptManager&) = delete;
    ScriptManager& operator=(const ScriptManager&) = delete;

    void ScanDirectory(const std::filesystem::path& dir, bool isAutorun = false);
    ScriptInfo* FindScript(const std::string& name);

    sol::state* m_Lua = nullptr;
    std::filesystem::path m_ScriptsPath;
    std::vector<ScriptInfo> m_Scripts;
    std::unordered_map<std::string, sol::environment> m_Environments; // Sandboxed environments per script
    bool m_HotReloadEnabled = true;
    ValidationMode m_ValidationMode = ValidationMode::Strict;
    float m_LastCheckTime = 0.0f;
};
