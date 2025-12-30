#include "LuaValidator.h"
#include <Logging.h>
#include <regex>
#include <algorithm>

std::set<std::string> LuaValidator::s_AllowedGlobals;
std::set<std::string> LuaValidator::s_BlockedFunctions;
bool LuaValidator::s_Initialized = false;

void LuaValidator::Initialize(sol::state& lua) {
    if (s_Initialized) return;
    
    InitializeAllowedGlobals();
    InitializeBlockedFunctions();
    s_Initialized = true;
    
    Logger::Info("[LuaValidator] Initialized with {} allowed globals, {} blocked functions",
        s_AllowedGlobals.size(), s_BlockedFunctions.size());
}

void LuaValidator::InitializeAllowedGlobals() {
    // Lua built-in safe functions
    s_AllowedGlobals = {
        // Core functions
        "print", "tostring", "tonumber", "type", "typeof",
        "pairs", "ipairs", "next", "select",
        "pcall", "xpcall", "error", "assert",
        "unpack", "setmetatable", "getmetatable",
        
        // Safe tables (will be copied selectively)
        "table", "string", "math", "coroutine",
        
        // Safe os functions only (timing)
        "os",  // Will filter to only clock/date/time/difftime
        
        // ScriptBridge APIs
        "Game",         // Game.Player, Game.Camera, Game.Actors, Game.Entity
        "ImGui",        // UI framework
        "Timer",        // Timer system
        "Vector3",      // Math type
        "Actor",        // Actor usertype
        "Entity",       // Entity usertype
        "DamageEvent",  // Enum
        "DeathBehavior",// Enum
        "OutfitInfo",   // Struct
        
        // Script-specific globals
        "SCRIPT_NAME",
        "SCRIPT_PATH",
        
        // Standard callbacks (scripts can define these)
        "OnLoad",
        "OnUnload",
        "OnDrawUI",
        "OnUpdate",
        "OnActorCreated",
        
        // Allow defining functions
        "_VERSION",
    };
}

void LuaValidator::InitializeBlockedFunctions() {
    s_BlockedFunctions = {
        // File I/O - completely blocked
        "io.open", "io.close", "io.read", "io.write", "io.lines",
        "io.input", "io.output", "io.flush", "io.popen", "io.tmpfile",
        "io.type", "file:read", "file:write", "file:close", "file:seek",
        "file:setvbuf", "file:flush", "file:lines",
        
        // OS - dangerous functions blocked (safe timing functions allowed)
        "os.execute", "os.exit", "os.getenv", "os.remove", 
        "os.rename", "os.setlocale", "os.tmpname",
        
        // Module loading - prevents loading external code
        "require", "dofile", "loadfile", "load", "loadstring",
        "package.loadlib", "package.searchpath",
        
        // Debug - can escape sandbox
        "debug.debug", "debug.getfenv", "debug.setfenv", 
        "debug.getinfo", "debug.getlocal", "debug.setlocal",
        "debug.getmetatable", "debug.setmetatable",
        "debug.getupvalue", "debug.setupvalue",
        "debug.getuservalue", "debug.setuservalue",
        "debug.sethook", "debug.gethook", "debug.traceback",
        
        // Raw access - can bypass metatables/sandbox
        "rawget", "rawset", "rawequal", "rawlen",
        
        // Global manipulation
        "_G", "getfenv", "setfenv",
    };
}

const std::set<std::string>& LuaValidator::GetAllowedGlobals() {
    return s_AllowedGlobals;
}

const std::set<std::string>& LuaValidator::GetBlockedFunctions() {
    return s_BlockedFunctions;
}

bool LuaValidator::CheckForBlockedFunctions(
    const std::string& code, 
    ValidationResult& result
) {
    bool foundBlocked = false;
    
    for (const auto& blocked : s_BlockedFunctions) {
        // Simple pattern matching - look for blocked function calls
        // Match: io.open, io . open, etc.
        std::regex pattern("\\b" + std::regex_replace(blocked, std::regex("\\."), "\\s*\\.\\s*") + "\\s*\\(");
        
        if (std::regex_search(code, pattern)) {
            result.AddError("Blocked function call: " + blocked + " (security restriction)");
            foundBlocked = true;
        }
    }
    
    // Also check for direct references to blocked tables
    std::vector<std::string> blockedTables = {"io", "debug", "package"};
    for (const auto& table : blockedTables) {
        // Check for standalone table access (not as part of a longer word)
        std::regex tablePattern("\\b" + table + "\\s*\\.");
        if (std::regex_search(code, tablePattern)) {
            // Exclude safe os.* functions
            if (table == "os") continue; // os is partially allowed
            
            result.AddError("Blocked module access: " + table + ".* (security restriction)");
            foundBlocked = true;
        }
    }
    
    return !foundBlocked;
}

LuaValidator::ValidationResult LuaValidator::ValidateScript(
    sol::state& lua, 
    const std::string& code,
    const std::string& scriptName
) {
    ValidationResult result;
    
    if (!s_Initialized) {
        Initialize(lua);
    }
    
    // Step 1: Syntax check via luaL_loadstring
    lua_State* L = lua.lua_state();
    int syntaxResult = luaL_loadstring(L, code.c_str());
    
    if (syntaxResult != LUA_OK) {
        const char* error = lua_tostring(L, -1);
        result.AddError(std::string("Syntax error: ") + (error ? error : "unknown"));
        lua_pop(L, 1);
        return result;
    }
    lua_pop(L, 1); // Pop the compiled function
    
    // Step 2: Check for blocked function calls (static analysis)
    CheckForBlockedFunctions(code, result);

    Logger::Debug("[LuaValidator] Script '{}' validated: {} errors, {} warnings",
        scriptName, result.errors.size(), result.warnings.size());

    return result;
}

sol::environment LuaValidator::CreateSandboxedEnvironment(sol::state& lua) {
    if (!s_Initialized) {
        Initialize(lua);
    }
    
    sol::environment env(lua, sol::create);
    
    // Copy all allowed globals
    for (const auto& name : s_AllowedGlobals) {
        if (lua.globals()[name].valid()) {
            env[name] = lua.globals()[name];
        }
    }
    
    // Create filtered 'os' table with only safe functions (if os library exists)
    if (lua["os"].valid() && lua["os"].get_type() == sol::type::table) {
        sol::table osTable = lua["os"];
        sol::table safeOs = lua.create_table();
        if (osTable["clock"].valid()) safeOs["clock"] = osTable["clock"];
        if (osTable["date"].valid()) safeOs["date"] = osTable["date"];
        if (osTable["difftime"].valid()) safeOs["difftime"] = osTable["difftime"];
        if (osTable["time"].valid()) safeOs["time"] = osTable["time"];
        env["os"] = safeOs;
    }
    
    // Set up metatable to catch undefined global access at runtime
    sol::table meta = lua.create_table();
    meta[sol::meta_function::index] = [](
        sol::this_state s,
        sol::table t,
        const std::string& key
    ) -> sol::object {
        // Don't warn for allowed globals (callbacks like OnActorCreated may not be defined)
        if (s_AllowedGlobals.count(key) == 0) {
            Logger::Warn("[LuaValidator] Script attempted to access undefined global: {}", key);
        }
        return sol::nil;
    };
    meta[sol::meta_function::new_index] = [](
        sol::this_state s,
        sol::table t,
        sol::object key,
        sol::object value
    ) {
        sol::state_view lua(s);
        t.raw_set(key, value);
    };
    env[sol::metatable_key] = meta;

    return env;
}

LuaValidator::ValidationResult LuaValidator::ValidateStructure(
    sol::environment& env,
    const std::string& scriptName
) {
    ValidationResult result;

    // Check for callback typos (case sensitivity issues)
    const char* typos[] = {"onLoad", "onUnload", "onDrawUI", "onUpdate", "onActorCreated",
                           "Onload", "OnDrawUi", "OnDrawui"};
    const char* correct[] = {"OnLoad", "OnUnload", "OnDrawUI", "OnUpdate", "OnActorCreated"};

    for (const char* typo : typos) {
        sol::object obj = env.raw_get<sol::object>(typo);
        if (obj.valid() && obj.get_type() != sol::type::nil) {
            // Find closest correct callback
            std::string hint = "Lua is case-sensitive.";
            std::string typoLower = typo;
            std::transform(typoLower.begin(), typoLower.end(), typoLower.begin(), ::tolower);
            for (const char* c : correct) {
                std::string cLower = c;
                std::transform(cLower.begin(), cLower.end(), cLower.begin(), ::tolower);
                if (typoLower == cLower) {
                    hint += " Did you mean '" + std::string(c) + "'?";
                    break;
                }
            }
            result.AddError(std::string("Callback typo: '") + typo + "' - " + hint);
        }
    }

    // Check that callbacks are functions if defined
    for (const char* callback : correct) {
        sol::object obj = env.raw_get<sol::object>(callback);
        if (obj.valid() && obj.get_type() != sol::type::nil && obj.get_type() != sol::type::function) {
            const char* typeName = lua_typename(env.lua_state(), static_cast<int>(obj.get_type()));
            result.AddError(std::string(callback) + " must be a function, got " + typeName);
        }
    }

    return result;
}

std::string LuaValidator::EnhanceError(const std::string& rawError) {
    std::string enhanced = rawError;

    // Add hints for common errors
    if (rawError.find("attempt to index a nil value") != std::string::npos) {
        enhanced += "\n  Hint: Check if the variable exists before accessing its properties";
    }
    else if (rawError.find("attempt to call a nil value") != std::string::npos) {
        enhanced += "\n  Hint: The function doesn't exist. Check spelling and API docs";
    }
    else if (rawError.find("attempt to perform arithmetic") != std::string::npos) {
        enhanced += "\n  Hint: You're trying to do math on a non-number value";
    }
    else if (rawError.find("'end' expected") != std::string::npos) {
        enhanced += "\n  Hint: Missing 'end' to close a function, if, for, or while block";
    }
    else if (rawError.find("'then' expected") != std::string::npos) {
        enhanced += "\n  Hint: Missing 'then' after 'if' condition";
    }
    else if (rawError.find("unexpected symbol") != std::string::npos) {
        enhanced += "\n  Hint: Check for missing commas, brackets, or quotes";
    }
    else if (rawError.find("entity is invalid") != std::string::npos) {
        enhanced += "\n  Hint: Entity was destroyed. Check entity:IsValid() before use";
    }
    else if (rawError.find("actor is invalid") != std::string::npos) {
        enhanced += "\n  Hint: Actor was killed or never spawned. Check actor:IsValid()";
    }

    return enhanced;
}
