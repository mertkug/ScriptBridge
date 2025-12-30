#pragma once

#include <sol/sol.hpp>
#include <string>
#include <vector>
#include <set>

class LuaValidator {
public:
    struct ValidationResult {
        bool isValid = true;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        
        void AddError(const std::string& msg) {
            isValid = false;
            errors.push_back(msg);
        }
        
        void AddWarning(const std::string& msg) {
            warnings.push_back(msg);
        }
    };

    enum class Mode { Disabled, WarnOnly, Strict };

    static ValidationResult ValidateScript(sol::state& lua, const std::string& code, const std::string& scriptName = "unknown");
    static sol::environment CreateSandboxedEnvironment(sol::state& lua);
    static const std::set<std::string>& GetAllowedGlobals();
    static const std::set<std::string>& GetBlockedFunctions();
    static void Initialize(sol::state& lua);
    static ValidationResult ValidateStructure(sol::environment& env, const std::string& scriptName);
    static std::string EnhanceError(const std::string& rawError);

private:
    static std::set<std::string> s_AllowedGlobals;
    static std::set<std::string> s_BlockedFunctions;
    static bool s_Initialized;

    static void InitializeAllowedGlobals();
    static void InitializeBlockedFunctions();
    static bool CheckForBlockedFunctions(const std::string& code, ValidationResult& result);
};
