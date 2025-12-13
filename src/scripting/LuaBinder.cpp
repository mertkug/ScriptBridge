#include "LuaBinder.h"

// Forward declare
void BindCameraModule(sol::table& root);
void BindActorsModule(sol::table& root);

void LuaBinder::BindAll(sol::state& lua) {
    // Let's create a global table "Game"
    auto game_ns = lua["Game"].get_or_create<sol::table>();

    BindCameraModule(game_ns);  // Lua: Game.Camera.Get()
    BindActorsModule(game_ns);
}