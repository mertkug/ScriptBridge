#pragma once

// Math types must be included first as other headers depend on them
#include <Glacier/ZMath.h>

#include <Glacier/ZEntity.h>
#include <Glacier/ZHitman5.h>
#include <vector>
#include <string>

#include "../helpers/CrippleBoxHelper.h"

/**
 * @brief High-level Player Features API
 *
 * This class provides a clean, safe interface for manipulating the player
 * character in HITMAN 3. It abstracts away the low-level SDK details and
 * provides reliable methods that handle all the edge cases.
 *
 * Usage from Lua:
 *   Game.Player.SetInvincible(true)
 *   Game.Player.Teleport(100, 200, 50)
 *   local pos = Game.Player.GetPosition()
 */
class PlayerFeatures {
public:
    // Singleton access
    static PlayerFeatures& Get();
    // -------------------------------------------------------------------------
    // LIFECYCLE
    // -------------------------------------------------------------------------

    /// Initialize the player features system (called when the scene is loaded)
    void Initialize();

    /// Cleanup resources when scene is cleared
    void Shutdown();

    // -------------------------------------------------------------------------
    // PLAYER STATE
    // -------------------------------------------------------------------------

    /// Check if player exists and is valid
    bool IsValid() const;

    /// Get the raw player pointer (for advanced usage)
    ZHitman5* GetRawPlayer() const;

    // -------------------------------------------------------------------------
    // INVINCIBILITY & INVISIBILITY (AICrippleEntity)
    // -------------------------------------------------------------------------

    /// Set player invincibility (no damage)
    bool SetInvincible(bool enabled);

    /// Check if player is currently invincible
    bool IsInvincible() const;

    /// Set player invisibility (NPCs can't see)
    bool SetInvisible(bool enabled);

    /// Check if player is currently invisible
    bool IsInvisible() const;

    bool SetAIBehaviorsDisabled(bool enabled);

    bool IsAIBehaviorsDisabled() const;

    // -------------------------------------------------------------------------
    // CRIPPLE BOX FEATURES (ZHM5CrippleBox)
    // -------------------------------------------------------------------------

    /**
     * @brief Set infinite ammo mode
     * Infinite ammo ON => limited ammo OFF (m_bLimitedAmmo = false)
     */
    static bool SetInfiniteAmmoEnabled(bool enabled);

    /// Check if infinite ammo is currently enabled
    static bool IsInfiniteAmmoEnabled();

    /// Disable or enable player movement
    static bool SetMovementDisabled(bool disabled);
    static bool IsMovementDisabled();

    /// Disable or enable fiberwire kill
    static bool SetFiberwireKillDisabled(bool disabled);
    static bool IsFiberwireKillDisabled();

    /// Disable or enable ledge grabs
    static bool SetLedgesDisabled(bool disabled);
    static bool IsLedgesDisabled();

    static bool SetLadderDisabled(bool disabled);
    static bool IsLadderDisabled();

    static bool SetClimbWindowDisabled(bool disabled);
    static bool IsClimbWindowDisabled();

    static bool SetPullVictimFromWindowDisabled(bool disabled);
    static bool IsPullVictimFromWindowDisabled();

    // Cover
    static bool SetCoverDisabled(bool disabled);
    static bool IsCoverDisabled();

    static bool SetCoverTakedownDisabled(bool disabled);
    static bool IsCoverTakedownDisabled();

    static bool SetCoverScaleDisabled(bool disabled);
    static bool IsCoverScaleDisabled();

    static bool SetCoverToCoverDisabled(bool disabled);
    static bool IsCoverToCoverDisabled();

    static bool SetBlindFireDisabled(bool disabled);
    static bool IsBlindFireDisabled();

    // NPC / Body interactions
    static bool SetTakeClothesDisabled(bool disabled);
    static bool IsTakeClothesDisabled();

    static bool SetThrowBodyOverRailDisabled(bool disabled);
    static bool IsThrowBodyOverRailDisabled();

    static bool SetDumpBodyDisabled(bool disabled);
    static bool IsDumpBodyDisabled();

    static bool SetDragBodyDisabled(bool disabled);
    static bool IsDragBodyDisabled();

    static bool SetGrabVictimDisabled(bool disabled);
    static bool IsGrabVictimDisabled();

    static bool SetPushVictimThroughWindowDisabled(bool disabled);
    static bool IsPushVictimThroughWindowDisabled();

    static bool SetKickVictimOverLedgeDisabled(bool disabled);
    static bool IsKickVictimOverLedgeDisabled();

    // Doors / Hiding / interactions
    static bool SetOperateCPDoorDisabled(bool disabled);
    static bool IsOperateCPDoorDisabled();

    static bool SetHideInClosetDisabled(bool disabled);
    static bool IsHideInClosetDisabled();

    static bool SetInteractionsDisabled(bool disabled);
    static bool IsInteractionsDisabled();

    // Items
    static bool SetItemsDisabled(bool disabled);
    static bool IsItemsDisabled();

    static bool SetPickupItemDisabled(bool disabled);
    static bool IsPickupItemDisabled();

    static bool SetDropItemDisabled(bool disabled);
    static bool IsDropItemDisabled();

    static bool SetThrowItemDisabled(bool disabled);
    static bool IsThrowItemDisabled();

    static bool SetPlaceItemDisabled(bool disabled);
    static bool IsPlaceItemDisabled();

    static bool SetCanHolsterItemsDisabled(bool disabled);
    static bool IsCanHolsterItemsDisabled();

    // Close Combat
    static bool SetCloseCombatDisabled(bool disabled);
    static bool IsCloseCombatDisabled();

    static bool SetCloseCombatSnapNeckDisabled(bool disabled);
    static bool IsCloseCombatSnapNeckDisabled();

    static bool SetCloseCombatChokeDisabled(bool disabled);
    static bool IsCloseCombatChokeDisabled();

    static bool SetCloseCombatPistolFinishDisabled(bool disabled);
    static bool IsCloseCombatPistolFinishDisabled();

    static bool SetCloseCombatPropsDisabled(bool disabled);
    static bool IsCloseCombatPropsDisabled();

    static bool SetCloseCombatStandardDisabled(bool disabled);
    static bool IsCloseCombatStandardDisabled();

    static bool SetCloseCombatFakeSwingDisabled(bool disabled);
    static bool IsCloseCombatFakeSwingDisabled();

    // Aiming / Shooting
    static bool SetAimDisabled(bool disabled);
    static bool IsAimDisabled();

    static bool SetHairTriggerDisabled(bool disabled);
    static bool IsHairTriggerDisabled();

    static bool SetFireDisabled(bool disabled);
    static bool IsFireDisabled();

    // Camera / Presentation
    static bool SetGameCameraAutoAlignDisabled(bool disabled);
    static bool IsGameCameraAutoAlignDisabled();

    static bool SetCameraSideDisabled(bool disabled);
    static bool IsCameraSideDisabled();

    static bool SetSelfieModeDisabled(bool disabled);
    static bool IsSelfieModeDisabled();

    static bool SetUseDeathAnimationDisabled(bool disabled);
    static bool IsUseDeathAnimationDisabled();

    // Instinct / UI
    static bool SetInstinctDisabled(bool disabled);
    static bool IsInstinctDisabled();

    static bool SetOpenLogbookDisabled(bool disabled);
    static bool IsOpenLogbookDisabled();

    static bool SetOpenPauseMenuDisabled(bool disabled);
    static bool IsOpenPauseMenuDisabled();

    // VR
    static bool SetVRTurnDisabled(bool disabled);
    static bool IsVRTurnDisabled();

    static bool SetVRThrowDisabled(bool disabled);
    static bool IsVRThrowDisabled();

    // Movement input permissions
    static bool SetRunDisabled(bool disabled);
    static bool IsRunDisabled();

    static bool SetFastWalkDisabled(bool disabled);
    static bool IsFastWalkDisabled();

    static bool SetSneakDisabled(bool disabled);
    static bool IsSneakDisabled();

    static bool SetNoSnapSneakDisabled(bool disabled);
    static bool IsNoSnapSneakDisabled();

    static bool SetStandUpDisabled(bool disabled);
    static bool IsStandUpDisabled();

    static bool SetTurnDisabled(bool disabled);
    static bool IsTurnDisabled();


    // -------------------------------------------------------------------------
    // POSITION & MOVEMENT (SpatialEntity)
    // -------------------------------------------------------------------------

    SVector3 GetPosition() const;

    bool SetPosition(float x, float y, float z);
    bool SetPosition(const SVector3& pos);

    SVector3 GetForward() const;
    SVector3 GetRotation() const;
    bool SetRotation(float yaw);

    // -------------------------------------------------------------------------
    // OUTFIT
    // -------------------------------------------------------------------------

    std::string GetOutfitName() const;
    int GetOutfitCharset() const;
    int GetOutfitVariation() const;

    struct OutfitInfo {
        std::string name;
        std::string id; // Resource ID as string
    };

    std::vector<OutfitInfo> GetAvailableOutfits() const;
    bool SetOutfit(const std::string& outfitId);

private:
    PlayerFeatures() = default;
    ~PlayerFeatures() = default;

    PlayerFeatures(const PlayerFeatures&) = delete;
    PlayerFeatures& operator=(const PlayerFeatures&) = delete;

    // -------------------------------------------------------------------------
    // INTERNAL HELPERS
    // -------------------------------------------------------------------------

    bool EnsureAICrippleEntity();
    ZSpatialEntity* GetSpatialEntity() const;

    // -------------------------------------------------------------------------
    // STATE
    // -------------------------------------------------------------------------

    ZEntityRef m_AICrippleEntity;
    ZEntityRef m_bodyContainer;
    bool m_IsInvincible = false;
    bool m_IsInvisible  = false;
    bool m_IsAIBehavioursDisabled = false;

    // -------------------------------------------------------------------------
    // INTERNAL
    // -------------------------------------------------------------------------
    template <bool ZHM5CrippleBox::*Member>
    static bool ToggleCrippleBoxFeature(
        CrippleBoxFeature feature,
        bool disabled,
        const char* logName
    );
};

#include "PlayerFeatures.inl"
