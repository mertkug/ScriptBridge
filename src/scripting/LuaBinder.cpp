#include "LuaBinder.h"

// Forward declare binding modules
void BindCameraModule(sol::table& root);
void BindPlayerModule(sol::table& root);
void BindActorsModule(sol::table& root);
void BindEntityModule(sol::table& root);
void BindImGuiModule(sol::state& lua);  // ImGui for script UIs

void LuaBinder::BindAll(sol::state& lua) {
    // Bind ImGui (global, not under Game namespace)
    BindImGuiModule(lua);

    // Create a "Game" namespace for game-related functions
    auto game_ns = lua["Game"].get_or_create<sol::table>();

    // Bind game modules
    BindCameraModule(game_ns);   // Lua: Game.Camera.GetCurrent()
    BindPlayerModule(game_ns);   // Lua: Game.Player.SetInvincible(true)
    BindActorsModule(game_ns);   // Lua: Game.Actors.Hash("prop"), Vector3 type
    BindEntityModule(game_ns);   // Lua: Game.Entity.FindByType("ZActor")
}