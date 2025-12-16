#include "LuaBinder.h"

#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>

#include "../features/PlayerFeatures.h"

/**
 * @brief Bind Player features to Lua
 *
 * Creates the Game.Player namespace with high-level player manipulation functions.
 *
 * Lua Usage:
 *   -- Check if player exists
 *   if Game.Player.IsValid() then
 *       -- Get position
 *       local pos = Game.Player.GetPosition()
 *       print(pos.x, pos.y, pos.z)
 *
 *       -- Teleport
 *       Game.Player.SetPosition(100, 200, 50)
 *
 *       -- Invincibility
 *       Game.Player.SetInvincible(true)
 *
 *       -- Invisibility
 *       Game.Player.SetInvisible(true)
 *   end
 */
void BindPlayerModule(sol::table& game_ns) {
    sol::state_view lua = game_ns.lua_state();

    // Create Game.Player namespace
    sol::table player_ns = game_ns.create_named("Player");

    // =========================================================================
    // PLAYER STATE
    // =========================================================================

    player_ns.set_function("IsValid", []() -> bool {
        return PlayerFeatures::Get().IsValid();
    });

    // =========================================================================
    // INVINCIBILITY & INVISIBILITY
    // =========================================================================

    player_ns.set_function("SetInvincible", [](bool enabled) -> bool {
        return PlayerFeatures::Get().SetInvincible(enabled);
    });

    player_ns.set_function("IsInvincible", []() -> bool {
        return PlayerFeatures::Get().IsInvincible();
    });

    player_ns.set_function("SetInvisible", [](bool enabled) -> bool {
        return PlayerFeatures::Get().SetInvisible(enabled);
    });

    player_ns.set_function("IsInvisible", []() -> bool {
        return PlayerFeatures::Get().IsInvisible();
    });

    // =========================================================================
    // POSITION & MOVEMENT
    // =========================================================================

    player_ns.set_function("GetPosition", []() -> SVector3 {
        return PlayerFeatures::Get().GetPosition();
    });

    // Overloaded SetPosition
    player_ns.set_function("SetPosition", sol::overload(
        [](float x, float y, float z) -> bool {
            return PlayerFeatures::Get().SetPosition(x, y, z);
        },
        [](const SVector3& pos) -> bool {
            return PlayerFeatures::Get().SetPosition(pos);
        }
    ));

    // Teleport alias
    player_ns.set_function("Teleport", sol::overload(
        [](float x, float y, float z) -> bool {
            return PlayerFeatures::Get().SetPosition(x, y, z);
        },
        [](const SVector3& pos) -> bool {
            return PlayerFeatures::Get().SetPosition(pos);
        }
    ));

    player_ns.set_function("GetForward", []() -> SVector3 {
        return PlayerFeatures::Get().GetForward();
    });

    player_ns.set_function("GetRotation", []() -> SVector3 {
        return PlayerFeatures::Get().GetRotation();
    });

    player_ns.set_function("SetRotation", [](float yaw) -> bool {
        return PlayerFeatures::Get().SetRotation(yaw);
    });

    // =========================================================================
    // OUTFIT
    // =========================================================================

    player_ns.set_function("GetOutfitName", []() -> std::string {
        return PlayerFeatures::Get().GetOutfitName();
    });

    player_ns.set_function("GetOutfitCharset", []() -> int {
        return PlayerFeatures::Get().GetOutfitCharset();
    });

    player_ns.set_function("GetOutfitVariation", []() -> int {
        return PlayerFeatures::Get().GetOutfitVariation();
    });
}

