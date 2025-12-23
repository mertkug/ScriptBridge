#include "LuaBinder.h"

#include <Logging.h>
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
    // PLAYER VARIOUS
    // =========================================================================

    player_ns.set_function("SetInfiniteAmmo", [](bool enabled) -> bool {
        return PlayerFeatures::SetInfiniteAmmo(enabled);
    });

    player_ns.set_function("IsInfiniteAmmoEnabled", []() -> bool {
        return PlayerFeatures::IsInfiniteAmmoEnabled();
    });

    player_ns.set_function("SetMovementDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetMovementDisabled(disabled);
    });

    player_ns.set_function("IsMovementDisabled", []() -> bool {
        return PlayerFeatures::IsMovementDisabled();
    });

    player_ns.set_function("SetFiberwireKillDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetFiberwireKillDisabled(disabled);
    });

    player_ns.set_function("IsFiberwireKillDisabled", []() -> bool {
        return PlayerFeatures::IsFiberwireKillDisabled();
    });

    player_ns.set_function("SetLedgesDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetLedgesDisabled(disabled);
    });

    player_ns.set_function("IsLedgesDisabled", []() -> bool {
        return PlayerFeatures::IsLedgesDisabled();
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

    player_ns.set_function("GetAvailableOutfits", [](sol::this_state s) -> sol::table {
        sol::state_view lua(s);
        auto outfits = PlayerFeatures::Get().GetAvailableOutfits();
        sol::table result = lua.create_table();
        for (size_t i = 0; i < outfits.size(); ++i) {
            sol::table outfit_table = lua.create_table();
            outfit_table["name"] = outfits[i].name;
            outfit_table["id"] = outfits[i].id;
            result[i + 1] = outfit_table;  // Lua arrays are 1-indexed
        }
        return result;
    });

    player_ns.set_function("SetOutfit", [](const std::string& outfitId) -> bool {
        Logger::Info("[BindPlayer] SetOutfit called with ID: {}", outfitId);
        return PlayerFeatures::Get().SetOutfit(outfitId);
    });

    // Bind OutfitInfo struct
    lua.new_usertype<PlayerFeatures::OutfitInfo>("OutfitInfo",
        "name", &PlayerFeatures::OutfitInfo::name,
        "id", &PlayerFeatures::OutfitInfo::id
    );
}
