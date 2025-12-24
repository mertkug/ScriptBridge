#include "LuaBinder.h"

#include <Logging.h>
#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>

#include "../features/PlayerFeatures.h"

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
    // INVINCIBILITY & INVISIBILITY & AI related
    // =========================================================================
    player_ns.set_function("SetInvincible", [](const bool enabled) -> bool {
        return PlayerFeatures::Get().SetInvincible(enabled);
    });

    player_ns.set_function("IsInvincible", []() -> bool {
        return PlayerFeatures::Get().IsInvincible();
    });

    player_ns.set_function("SetInvisible", [](const bool enabled) -> bool {
        return PlayerFeatures::Get().SetInvisible(enabled);
    });

    player_ns.set_function("IsInvisible", []() -> bool {
        return PlayerFeatures::Get().IsInvisible();
    });

    player_ns.set_function("SetAIBehaviorsDisabled", [](const bool enabled) -> bool {
        return PlayerFeatures::Get().SetAIBehaviorsDisabled(enabled);
    });

    player_ns.set_function("IsAIBehaviorsDisabled", []() -> bool {
        return PlayerFeatures::Get().IsAIBehaviorsDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: CORE / SPECIAL
    // =========================================================================
    player_ns.set_function("SetInfiniteAmmoEnabled", [](bool enabled) -> bool {
        return PlayerFeatures::SetInfiniteAmmoEnabled(enabled);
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

    // =========================================================================
    // CRIPPLE BOX: TRAVERSAL & ENVIRONMENT
    // =========================================================================
    player_ns.set_function("SetLedgesDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetLedgesDisabled(disabled);
    });
    player_ns.set_function("IsLedgesDisabled", []() -> bool {
        return PlayerFeatures::IsLedgesDisabled();
    });

    player_ns.set_function("SetLadderDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetLadderDisabled(disabled);
    });
    player_ns.set_function("IsLadderDisabled", []() -> bool {
        return PlayerFeatures::IsLadderDisabled();
    });

    player_ns.set_function("SetClimbWindowDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetClimbWindowDisabled(disabled);
    });
    player_ns.set_function("IsClimbWindowDisabled", []() -> bool {
        return PlayerFeatures::IsClimbWindowDisabled();
    });

    player_ns.set_function("SetPullVictimFromWindowDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetPullVictimFromWindowDisabled(disabled);
    });
    player_ns.set_function("IsPullVictimFromWindowDisabled", []() -> bool {
        return PlayerFeatures::IsPullVictimFromWindowDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: MOVEMENT INPUT PERMISSIONS
    // =========================================================================
    player_ns.set_function("SetRunDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetRunDisabled(disabled);
    });
    player_ns.set_function("IsRunDisabled", []() -> bool {
        return PlayerFeatures::IsRunDisabled();
    });

    player_ns.set_function("SetFastWalkDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetFastWalkDisabled(disabled);
    });
    player_ns.set_function("IsFastWalkDisabled", []() -> bool {
        return PlayerFeatures::IsFastWalkDisabled();
    });

    player_ns.set_function("SetSneakDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetSneakDisabled(disabled);
    });
    player_ns.set_function("IsSneakDisabled", []() -> bool {
        return PlayerFeatures::IsSneakDisabled();
    });

    player_ns.set_function("SetNoSnapSneakDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetNoSnapSneakDisabled(disabled);
    });
    player_ns.set_function("IsNoSnapSneakDisabled", []() -> bool {
        return PlayerFeatures::IsNoSnapSneakDisabled();
    });

    player_ns.set_function("SetStandUpDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetStandUpDisabled(disabled);
    });
    player_ns.set_function("IsStandUpDisabled", []() -> bool {
        return PlayerFeatures::IsStandUpDisabled();
    });

    player_ns.set_function("SetTurnDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetTurnDisabled(disabled);
    });
    player_ns.set_function("IsTurnDisabled", []() -> bool {
        return PlayerFeatures::IsTurnDisabled();
    });


    // =========================================================================
    // CRIPPLE BOX: COVER
    // =========================================================================
    player_ns.set_function("SetCoverDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCoverDisabled(disabled);
    });
    player_ns.set_function("IsCoverDisabled", []() -> bool {
        return PlayerFeatures::IsCoverDisabled();
    });

    player_ns.set_function("SetCoverTakedownDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCoverTakedownDisabled(disabled);
    });
    player_ns.set_function("IsCoverTakedownDisabled", []() -> bool {
        return PlayerFeatures::IsCoverTakedownDisabled();
    });

    player_ns.set_function("SetCoverScaleDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCoverScaleDisabled(disabled);
    });
    player_ns.set_function("IsCoverScaleDisabled", []() -> bool {
        return PlayerFeatures::IsCoverScaleDisabled();
    });

    player_ns.set_function("SetCoverToCoverDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCoverToCoverDisabled(disabled);
    });
    player_ns.set_function("IsCoverToCoverDisabled", []() -> bool {
        return PlayerFeatures::IsCoverToCoverDisabled();
    });

    player_ns.set_function("SetBlindFireDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetBlindFireDisabled(disabled);
    });
    player_ns.set_function("IsBlindFireDisabled", []() -> bool {
        return PlayerFeatures::IsBlindFireDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: NPC / BODY INTERACTIONS
    // =========================================================================
    player_ns.set_function("SetTakeClothesDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetTakeClothesDisabled(disabled);
    });
    player_ns.set_function("IsTakeClothesDisabled", []() -> bool {
        return PlayerFeatures::IsTakeClothesDisabled();
    });

    player_ns.set_function("SetThrowBodyOverRailDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetThrowBodyOverRailDisabled(disabled);
    });
    player_ns.set_function("IsThrowBodyOverRailDisabled", []() -> bool {
        return PlayerFeatures::IsThrowBodyOverRailDisabled();
    });

    player_ns.set_function("SetDumpBodyDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetDumpBodyDisabled(disabled);
    });
    player_ns.set_function("IsDumpBodyDisabled", []() -> bool {
        return PlayerFeatures::IsDumpBodyDisabled();
    });

    player_ns.set_function("SetDragBodyDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetDragBodyDisabled(disabled);
    });
    player_ns.set_function("IsDragBodyDisabled", []() -> bool {
        return PlayerFeatures::IsDragBodyDisabled();
    });

    player_ns.set_function("SetGrabVictimDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetGrabVictimDisabled(disabled);
    });
    player_ns.set_function("IsGrabVictimDisabled", []() -> bool {
        return PlayerFeatures::IsGrabVictimDisabled();
    });

    player_ns.set_function("SetPushVictimThroughWindowDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetPushVictimThroughWindowDisabled(disabled);
    });
    player_ns.set_function("IsPushVictimThroughWindowDisabled", []() -> bool {
        return PlayerFeatures::IsPushVictimThroughWindowDisabled();
    });

    player_ns.set_function("SetKickVictimOverLedgeDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetKickVictimOverLedgeDisabled(disabled);
    });
    player_ns.set_function("IsKickVictimOverLedgeDisabled", []() -> bool {
        return PlayerFeatures::IsKickVictimOverLedgeDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: DOORS / HIDING / WORLD INTERACTIONS
    // =========================================================================
    player_ns.set_function("SetOperateCPDoorDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetOperateCPDoorDisabled(disabled);
    });
    player_ns.set_function("IsOperateCPDoorDisabled", []() -> bool {
        return PlayerFeatures::IsOperateCPDoorDisabled();
    });

    player_ns.set_function("SetHideInClosetDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetHideInClosetDisabled(disabled);
    });
    player_ns.set_function("IsHideInClosetDisabled", []() -> bool {
        return PlayerFeatures::IsHideInClosetDisabled();
    });

    player_ns.set_function("SetInteractionsDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetInteractionsDisabled(disabled);
    });
    player_ns.set_function("IsInteractionsDisabled", []() -> bool {
        return PlayerFeatures::IsInteractionsDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: ITEMS
    // =========================================================================
    player_ns.set_function("SetItemsDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetItemsDisabled(disabled);
    });
    player_ns.set_function("IsItemsDisabled", []() -> bool {
        return PlayerFeatures::IsItemsDisabled();
    });

    player_ns.set_function("SetPickupItemDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetPickupItemDisabled(disabled);
    });
    player_ns.set_function("IsPickupItemDisabled", []() -> bool {
        return PlayerFeatures::IsPickupItemDisabled();
    });

    player_ns.set_function("SetDropItemDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetDropItemDisabled(disabled);
    });
    player_ns.set_function("IsDropItemDisabled", []() -> bool {
        return PlayerFeatures::IsDropItemDisabled();
    });

    player_ns.set_function("SetThrowItemDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetThrowItemDisabled(disabled);
    });
    player_ns.set_function("IsThrowItemDisabled", []() -> bool {
        return PlayerFeatures::IsThrowItemDisabled();
    });

    player_ns.set_function("SetPlaceItemDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetPlaceItemDisabled(disabled);
    });
    player_ns.set_function("IsPlaceItemDisabled", []() -> bool {
        return PlayerFeatures::IsPlaceItemDisabled();
    });

    player_ns.set_function("SetCanHolsterItemsDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCanHolsterItemsDisabled(disabled);
    });
    player_ns.set_function("IsCanHolsterItemsDisabled", []() -> bool {
        return PlayerFeatures::IsCanHolsterItemsDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: CLOSE COMBAT
    // =========================================================================
    player_ns.set_function("SetCloseCombatDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCloseCombatDisabled(disabled);
    });
    player_ns.set_function("IsCloseCombatDisabled", []() -> bool {
        return PlayerFeatures::IsCloseCombatDisabled();
    });

    player_ns.set_function("SetCloseCombatSnapNeckDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCloseCombatSnapNeckDisabled(disabled);
    });
    player_ns.set_function("IsCloseCombatSnapNeckDisabled", []() -> bool {
        return PlayerFeatures::IsCloseCombatSnapNeckDisabled();
    });

    player_ns.set_function("SetCloseCombatChokeDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCloseCombatChokeDisabled(disabled);
    });
    player_ns.set_function("IsCloseCombatChokeDisabled", []() -> bool {
        return PlayerFeatures::IsCloseCombatChokeDisabled();
    });

    player_ns.set_function("SetCloseCombatPistolFinishDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCloseCombatPistolFinishDisabled(disabled);
    });
    player_ns.set_function("IsCloseCombatPistolFinishDisabled", []() -> bool {
        return PlayerFeatures::IsCloseCombatPistolFinishDisabled();
    });

    player_ns.set_function("SetCloseCombatPropsDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCloseCombatPropsDisabled(disabled);
    });
    player_ns.set_function("IsCloseCombatPropsDisabled", []() -> bool {
        return PlayerFeatures::IsCloseCombatPropsDisabled();
    });

    player_ns.set_function("SetCloseCombatStandardDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCloseCombatStandardDisabled(disabled);
    });
    player_ns.set_function("IsCloseCombatStandardDisabled", []() -> bool {
        return PlayerFeatures::IsCloseCombatStandardDisabled();
    });

    player_ns.set_function("SetCloseCombatFakeSwingDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCloseCombatFakeSwingDisabled(disabled);
    });
    player_ns.set_function("IsCloseCombatFakeSwingDisabled", []() -> bool {
        return PlayerFeatures::IsCloseCombatFakeSwingDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: AIMING / SHOOTING
    // =========================================================================
    player_ns.set_function("SetAimDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetAimDisabled(disabled);
    });
    player_ns.set_function("IsAimDisabled", []() -> bool {
        return PlayerFeatures::IsAimDisabled();
    });

    player_ns.set_function("SetHairTriggerDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetHairTriggerDisabled(disabled);
    });
    player_ns.set_function("IsHairTriggerDisabled", []() -> bool {
        return PlayerFeatures::IsHairTriggerDisabled();
    });

    player_ns.set_function("SetFireDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetFireDisabled(disabled);
    });
    player_ns.set_function("IsFireDisabled", []() -> bool {
        return PlayerFeatures::IsFireDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: CAMERA / PRESENTATION
    // =========================================================================
    player_ns.set_function("SetGameCameraAutoAlignDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetGameCameraAutoAlignDisabled(disabled);
    });
    player_ns.set_function("IsGameCameraAutoAlignDisabled", []() -> bool {
        return PlayerFeatures::IsGameCameraAutoAlignDisabled();
    });

    player_ns.set_function("SetCameraSideDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetCameraSideDisabled(disabled);
    });
    player_ns.set_function("IsCameraSideDisabled", []() -> bool {
        return PlayerFeatures::IsCameraSideDisabled();
    });

    player_ns.set_function("SetSelfieModeDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetSelfieModeDisabled(disabled);
    });
    player_ns.set_function("IsSelfieModeDisabled", []() -> bool {
        return PlayerFeatures::IsSelfieModeDisabled();
    });

    player_ns.set_function("SetUseDeathAnimationDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetUseDeathAnimationDisabled(disabled);
    });
    player_ns.set_function("IsUseDeathAnimationDisabled", []() -> bool {
        return PlayerFeatures::IsUseDeathAnimationDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: INSTINCT / UI
    // =========================================================================
    player_ns.set_function("SetInstinctDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetInstinctDisabled(disabled);
    });
    player_ns.set_function("IsInstinctDisabled", []() -> bool {
        return PlayerFeatures::IsInstinctDisabled();
    });

    player_ns.set_function("SetOpenLogbookDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetOpenLogbookDisabled(disabled);
    });
    player_ns.set_function("IsOpenLogbookDisabled", []() -> bool {
        return PlayerFeatures::IsOpenLogbookDisabled();
    });

    player_ns.set_function("SetOpenPauseMenuDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetOpenPauseMenuDisabled(disabled);
    });
    player_ns.set_function("IsOpenPauseMenuDisabled", []() -> bool {
        return PlayerFeatures::IsOpenPauseMenuDisabled();
    });

    // =========================================================================
    // CRIPPLE BOX: VR
    // =========================================================================
    player_ns.set_function("SetVRTurnDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetVRTurnDisabled(disabled);
    });
    player_ns.set_function("IsVRTurnDisabled", []() -> bool {
        return PlayerFeatures::IsVRTurnDisabled();
    });

    player_ns.set_function("SetVRThrowDisabled", [](bool disabled) -> bool {
        return PlayerFeatures::SetVRThrowDisabled(disabled);
    });
    player_ns.set_function("IsVRThrowDisabled", []() -> bool {
        return PlayerFeatures::IsVRThrowDisabled();
    });

    // =========================================================================
    // POSITION & MOVEMENT (SpatialEntity)
    // =========================================================================
    player_ns.set_function("GetPosition", []() -> SVector3 {
        return PlayerFeatures::Get().GetPosition();
    });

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
        sol::state_view lua2(s);
        auto outfits = PlayerFeatures::Get().GetAvailableOutfits();
        sol::table result = lua2.create_table();
        for (size_t i = 0; i < outfits.size(); ++i) {
            sol::table outfit_table = lua2.create_table();
            outfit_table["name"] = outfits[i].name;
            outfit_table["id"] = outfits[i].id;
            result[i + 1] = outfit_table;
        }
        return result;
    });

    player_ns.set_function("SetOutfit", [](const std::string& outfitId) -> bool {
        Logger::Info("[BindPlayer] SetOutfit called with ID: {}", outfitId);
        return PlayerFeatures::Get().SetOutfit(outfitId);
    });

    // Bind OutfitInfo struct (optional; you’re returning tables anyway)
    lua.new_usertype<PlayerFeatures::OutfitInfo>("OutfitInfo",
        "name", &PlayerFeatures::OutfitInfo::name,
        "id", &PlayerFeatures::OutfitInfo::id
    );
}
