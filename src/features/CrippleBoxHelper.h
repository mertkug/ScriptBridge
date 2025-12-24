// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\features\CrippleBoxHelper.h
#pragma once

// Math types must be included first as other headers depend on them
#include <Glacier/ZMath.h>

#include <Glacier/ZEntity.h>
#include <Glacier/ZHitman5.h>
#include <cstdint>

class ZHM5CrippleBox;

/**
 * @brief Enum for tracking which CrippleBox features are active
 */
enum class CrippleBoxFeature : uint64_t {
    None = 0,

    // ---------------------------------------------------------------------
    // Core / Special semantics
    // ---------------------------------------------------------------------
    InfiniteAmmo                  = 1ull << 0,  // m_bLimitedAmmo (inverted: disabled = enabled)
    MovementDisabled              = 1ull << 1,  // m_bMovementAllowed
    FiberwireKillDisabled         = 1ull << 2,  // m_bFiberWireKill

    // ---------------------------------------------------------------------
    // Traversal & Environment
    // ---------------------------------------------------------------------
    LedgesDisabled                = 1ull << 3,  // m_bLedges
    LadderDisabled                = 1ull << 4,  // m_bLadder
    ClimbWindowDisabled           = 1ull << 5,  // m_bClimbWindow
    PullVictimFromWindowDisabled  = 1ull << 6,  // m_bPullVictimFromWindow

    // ---------------------------------------------------------------------
    // Cover
    // ---------------------------------------------------------------------
    CoverDisabled                 = 1ull << 7,  // m_bCover
    CoverTakedownDisabled         = 1ull << 8,  // m_bCoverTakedown
    CoverScaleDisabled            = 1ull << 9,  // m_bCoverScale
    CoverToCoverDisabled          = 1ull << 10, // m_bCoverToCover
    BlindFireDisabled             = 1ull << 11, // m_bBlindFire

    // ---------------------------------------------------------------------
    // NPC / Body interactions
    // ---------------------------------------------------------------------
    TakeClothesDisabled           = 1ull << 12, // m_bTakeClothes
    ThrowBodyOverRailDisabled     = 1ull << 13, // m_bThrowBodyOverRail
    DumpBodyDisabled              = 1ull << 14, // m_bDumpBody
    DragBodyDisabled              = 1ull << 15, // m_bDragBody
    GrabVictimDisabled            = 1ull << 16, // m_bGrabVictim
    PushVictimThroughWindowDisabled = 1ull << 17, // m_bPushVictimThroughWindowAndRail
    KickVictimOverLedgeDisabled   = 1ull << 18, // m_bKickVictimOverLedge

    // ---------------------------------------------------------------------
    // Doors / Hiding / World interactions
    // ---------------------------------------------------------------------
    OperateCPDoorDisabled         = 1ull << 19, // m_bOperateCPDoor
    HideInClosetDisabled          = 1ull << 20, // m_bHideInCloset
    InteractionsDisabled          = 1ull << 21, // m_bInteractions

    // ---------------------------------------------------------------------
    // Item usage
    // ---------------------------------------------------------------------
    ItemsDisabled                 = 1ull << 22, // m_bItems
    PickupItemDisabled            = 1ull << 23, // m_bPickupItem
    DropItemDisabled              = 1ull << 24, // m_bDropItem
    ThrowItemDisabled             = 1ull << 25, // m_bThrowItem
    PlaceItemDisabled             = 1ull << 26, // m_bPlaceItem
    CanHolsterItemsDisabled       = 1ull << 27, // m_bCanHolsterItems

    // ---------------------------------------------------------------------
    // Close Combat (general + sub-actions)
    // ---------------------------------------------------------------------
    CloseCombatDisabled           = 1ull << 28, // m_bCloseCombat
    CloseCombatSnapNeckDisabled   = 1ull << 29, // m_bCloseCombatSnapNeck
    CloseCombatChokeDisabled      = 1ull << 30, // m_bCloseCombatChoke
    CloseCombatPistolFinishDisabled = 1ull << 31, // m_bCloseCombatPistolFinish
    CloseCombatPropsDisabled      = 1ull << 32, // m_bCloseCombatProps
    CloseCombatStandardDisabled   = 1ull << 33, // m_bCloseCombatStandard
    CloseCombatFakeSwingDisabled  = 1ull << 34, // m_bCloseCombatFakeSwing

    // ---------------------------------------------------------------------
    // Aiming / Shooting
    // ---------------------------------------------------------------------
    AimDisabled                   = 1ull << 35, // m_bAim
    HairTriggerDisabled           = 1ull << 36, // m_bHairTrigger
    FireDisabled                  = 1ull << 37, // m_bFire

    // ---------------------------------------------------------------------
    // Camera / Presentation
    // ---------------------------------------------------------------------
    GameCameraAutoAlignDisabled   = 1ull << 38, // m_bGameCameraAutoAlign
    CameraSideDisabled            = 1ull << 39, // m_bCameraSide
    SelfieModeDisabled            = 1ull << 40, // m_bNotSelfieMode (name is a bit weird; adjust if you prefer)
    UseDeathAnimationDisabled     = 1ull << 41, // m_bUseDeathAnimation

    // ---------------------------------------------------------------------
    // Instinct / UI actions
    // ---------------------------------------------------------------------
    InstinctDisabled              = 1ull << 42, // m_bInstinct
    OpenLogbookDisabled           = 1ull << 43, // m_bOpenLogbook
    OpenPauseMenuDisabled         = 1ull << 44, // m_bOpenPauseMenu

    // ---------------------------------------------------------------------
    // VR
    // ---------------------------------------------------------------------
    VRTurnDisabled                = 1ull << 45, // m_bVRTurn
    VRThrowDisabled               = 1ull << 46,  // m_bVRThrow

    // ---------------------------------------------------------------------
    // Movement Input Permissions
    // ---------------------------------------------------------------------
    RunDisabled            = 1ull << 47, // m_bRun
    FastWalkDisabled       = 1ull << 48, // m_bFastWalk
    SneakDisabled          = 1ull << 49, // m_bSneak
    NoSnapSneakDisabled    = 1ull << 50, // m_bNoSnapSneak
    StandUpDisabled        = 1ull << 51, // m_bStandUp
    TurnDisabled           = 1ull << 52, // m_bTurn
};



// Bitwise operators for CrippleBoxFeature
inline CrippleBoxFeature operator|(CrippleBoxFeature a, CrippleBoxFeature b) {
    return static_cast<CrippleBoxFeature>(static_cast<uint64_t>(a) | static_cast<uint64_t>(b));
}

inline CrippleBoxFeature operator&(CrippleBoxFeature a, CrippleBoxFeature b) {
    return static_cast<CrippleBoxFeature>(static_cast<uint64_t>(a) & static_cast<uint64_t>(b));
}

inline CrippleBoxFeature operator~(CrippleBoxFeature a) {
    return static_cast<CrippleBoxFeature>(~static_cast<uint64_t>(a));
}

inline CrippleBoxFeature& operator|=(CrippleBoxFeature& a, CrippleBoxFeature b) {
    return a = a | b;
}

inline CrippleBoxFeature& operator&=(CrippleBoxFeature& a, CrippleBoxFeature b) {
    return a = a & b;
}

/**
 * @brief Helper class for managing ZHM5CrippleBox entity
 *
 * This class handles creation, destruction and property application
 * for the CrippleBox entity used for various player cheats.
 * It also tracks active features and only destroys the entity when
 * no features are active.
 */
class CrippleBoxHelper {
public:
    // Singleton access
    static CrippleBoxHelper& Get();

    /**
     * @brief Ensure the CrippleBox entity exists
     * @return true if entity is ready to use
     */
    bool EnsureEntity();

    /**
     * @brief Destroy the CrippleBox entity and reset all features
     */
    void DestroyEntity();

    /**
     * @brief Check if entity exists
     */
    bool HasEntity() const;

    /**
     * @brief Apply a property to the CrippleBox
     * @param applyFn Function that sets properties on ZHM5CrippleBox
     * @return true if successful
     */
    template<typename Func>
    bool ApplyProperty(Func applyFn);

    /**
     * @brief Get the entity reference
     */
    ZEntityRef& GetEntityRef() { return m_Entity; }

    // -------------------------------------------------------------------------
    // FEATURE TRACKING
    // -------------------------------------------------------------------------

    /**
     * @brief Enable a feature flag
     */
    void EnableFeature(CrippleBoxFeature feature);

    /**
     * @brief Disable a feature flag
     * If no features remain active, the entity is destroyed
     */
    void DisableFeature(CrippleBoxFeature feature);

    /**
     * @brief Check if a specific feature is enabled
     */
    bool IsFeatureEnabled(CrippleBoxFeature feature) const;

    /**
     * @brief Check if any features are active
     */
    bool HasActiveFeatures() const;

    /**
     * @brief Destroy entity only if no features are active
     * @return true if entity was destroyed, false if features still active
     */
    bool TryDestroyEntity();

private:
    CrippleBoxHelper() = default;
    ~CrippleBoxHelper() = default;

    CrippleBoxHelper(const CrippleBoxHelper&) = delete;
    CrippleBoxHelper& operator=(const CrippleBoxHelper&) = delete;

    bool CreateEntity();

    ZEntityRef m_Entity;
    CrippleBoxFeature m_ActiveFeatures = CrippleBoxFeature::None;
};

// Template implementation must be in header for lambda support
#include <Logging.h>
#include <IModSDK.h>
#include <Glacier/ZHM5CrippleBox.h>

template<typename Func>
bool CrippleBoxHelper::ApplyProperty(Func applyFn) {
    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        Logger::Debug("[CrippleBoxHelper] Local player is not alive.");
        return false;
    }

    if (!EnsureEntity()) {
        return false;
    }

    ZHM5CrippleBox* s_CrippleBox = m_Entity.QueryInterface<ZHM5CrippleBox>();

    s_CrippleBox->m_bActivateOnStart = true;
    s_CrippleBox->m_rHitmanCharacter = s_LocalHitman;

    // Apply the specific property
    applyFn(s_CrippleBox);

    s_CrippleBox->Activate(0);

    return true;
}
