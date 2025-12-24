#include "PlayerFeatures.h"
#include "CrippleBoxHelper.h"

// Math types first
#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>

#include <Logging.h>
#include <Globals.h>
#include <Functions.h>
#include <IModSDK.h>

#include <Glacier/ZModule.h>
#include <Glacier/ZResource.h>
#include <Glacier/ZOutfit.h>
#include <Glacier/SExternalReferences.h>
#include <Glacier/ZContentKitManager.h>
#include <Glacier/ZSpatialEntity.h>

// =============================================================================
// SINGLETON
// =============================================================================

class ZSecuritySystemCamera;

PlayerFeatures& PlayerFeatures::Get() {
    static PlayerFeatures instance;
    return instance;
}

// =============================================================================
// LIFECYCLE
// =============================================================================

void PlayerFeatures::Initialize() {
    Logger::Info("[PlayerFeatures] Initializing...");
    m_IsInvincible = false;
    m_IsInvisible = false;
}

void PlayerFeatures::Shutdown() {
    Logger::Info("[PlayerFeatures] Shutting down...");

    // Cleanup AICrippleEntity
    if (m_AICrippleEntity.m_pEntity) {
        // Ensure we reset the state on the player before deleting the entity
        if (m_IsInvincible) {
            m_AICrippleEntity.SignalInputPin("SetHeroVulnerable");
        }
        if (m_IsInvisible) {
            m_AICrippleEntity.SignalInputPin("SetHeroVisible");
        }

        Functions::ZEntityManager_DeleteEntity->Call(
            Globals::EntityManager,
            m_AICrippleEntity,
            {}
        );
        m_AICrippleEntity = {};
    }

    // Cleanup CrippleBox via helper
    CrippleBoxHelper::Get().DestroyEntity();

    m_IsInvincible = false;
    m_IsInvisible = false;
}

// =============================================================================
// PLAYER STATE
// =============================================================================

bool PlayerFeatures::IsValid() const {
    if (!SDK()) return false;

    TEntityRef<ZHitman5> playerRef = SDK()->GetLocalPlayer();
    return playerRef.m_pInterfaceRef != nullptr;
}

ZHitman5* PlayerFeatures::GetRawPlayer() const {
    if (!SDK()) return nullptr;

    TEntityRef<ZHitman5> playerRef = SDK()->GetLocalPlayer();
    return playerRef.m_pInterfaceRef;
}

// =============================================================================
// INTERNAL HELPERS
// =============================================================================

bool PlayerFeatures::EnsureAICrippleEntity() {
    // Already exists?
    if (m_AICrippleEntity.m_pEntity) {
        return true;
    }

    // Get current scene
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;
    if (!s_Scene) {
        Logger::Error("[PlayerFeatures] Scene not loaded!");
        return false;
    }

    // Load the AICrippleEntity factory
    constexpr auto s_AICrippleEntityFactoryId = ResId<"[modules:/zaicrippleentity.class].pc_entitytype">;

    TResourcePtr<ZTemplateEntityFactory> s_AICrippleEntityFactory;
    Globals::ResourceManager->GetResourcePtr(s_AICrippleEntityFactory, s_AICrippleEntityFactoryId, 0);

    if (!s_AICrippleEntityFactory) {
        Logger::Error("[PlayerFeatures] AICrippleEntity resource not loaded!");
        return false;
    }

    SExternalReferences s_ExternalRefs;

    // Spawn the entity
    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager,
        m_AICrippleEntity,
        "",
        s_AICrippleEntityFactory,
        s_Scene.m_ref,
        s_ExternalRefs,
        -1
    );

    if (!m_AICrippleEntity) {
        Logger::Error("[PlayerFeatures] Failed to spawn AICrippleEntity!");
        return false;
    }

    Logger::Info("[PlayerFeatures] AICrippleEntity created successfully");
    return true;
}

ZSpatialEntity* PlayerFeatures::GetSpatialEntity() const {
    ZHitman5* player = GetRawPlayer();
    if (!player) return nullptr;

    ZEntityRef ref;
    player->GetID(ref);

    return ref.QueryInterface<ZSpatialEntity>();
}


// =============================================================================
// INVINCIBILITY & INVISIBILITY
// =============================================================================

bool PlayerFeatures::SetInvincible(bool enabled) {
    if (!EnsureAICrippleEntity()) {
        return false;
    }

    const std::string pinName = enabled ? "SetHeroInvincible" : "SetHeroVulnerable";
    m_AICrippleEntity.SignalInputPin(pinName);
    m_IsInvincible = enabled;

    Logger::Info("[PlayerFeatures] Invincibility: {}", enabled ? "ON" : "OFF");
    return true;
}

bool PlayerFeatures::IsInvincible() const {
    return m_IsInvincible;
}

bool PlayerFeatures::SetInvisible(bool enabled) {
    if (!EnsureAICrippleEntity()) {
        return false;
    }

    const std::string pinName = enabled ? "SetHeroHidden" : "SetHeroVisible";
    m_AICrippleEntity.SignalInputPin(pinName);
    m_IsInvisible = enabled;

    Logger::Info("[PlayerFeatures] Invisibility: {}", enabled ? "ON" : "OFF");
    return true;
}

bool PlayerFeatures::IsInvisible() const {
    return m_IsInvisible;
}

bool PlayerFeatures::SetAIBehaviorsDisabled(bool enabled) {
    if (!EnsureAICrippleEntity()) {
        return false;
    }

    const std::string pinName = enabled ? "DisableBehaviors" : "EnableBehaviors";
    m_AICrippleEntity.SignalInputPin(pinName);
    m_IsAIBehavioursDisabled = enabled;

    Logger::Info("[PlayerFeatures] Invisibility: {}", enabled ? "ON" : "OFF");
    return true;
}

bool PlayerFeatures::IsAIBehaviorsDisabled() const {
    return m_IsAIBehavioursDisabled;
}


// =============================================================================
// CORE/GROUP EXCLUDED
// =============================================================================

bool PlayerFeatures::IsInfiniteAmmoEnabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::InfiniteAmmo);
}

bool PlayerFeatures::SetInfiniteAmmoEnabled(bool enabled) {
    // Infinite ammo ON => limited ammo OFF (so we "disable" limited ammo)
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bLimitedAmmo>(
        CrippleBoxFeature::InfiniteAmmo,
        enabled,
        "Infinite Ammo"
    );
}

bool PlayerFeatures::SetMovementDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bMovementAllowed>(
        CrippleBoxFeature::MovementDisabled,
        disabled,
        "Movement"
    );
}

bool PlayerFeatures::IsMovementDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::MovementDisabled);
}

bool PlayerFeatures::SetFiberwireKillDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bFiberWireKill>(
        CrippleBoxFeature::FiberwireKillDisabled,
        disabled,
        "Fiberwire Kill"
    );
}
bool PlayerFeatures::IsFiberwireKillDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::FiberwireKillDisabled);
}

// =============================================================================
// TRAVERSAL/ENV
// =============================================================================

bool PlayerFeatures::SetLedgesDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bLedges>(
        CrippleBoxFeature::LedgesDisabled, disabled, "Ledge Grab");
}
bool PlayerFeatures::IsLedgesDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::LedgesDisabled);
}

bool PlayerFeatures::SetLadderDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bLadder>(
        CrippleBoxFeature::LadderDisabled, disabled, "Ladder");
}
bool PlayerFeatures::IsLadderDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::LadderDisabled);
}

bool PlayerFeatures::SetClimbWindowDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bClimbWindow>(
        CrippleBoxFeature::ClimbWindowDisabled, disabled, "Climb Window");
}
bool PlayerFeatures::IsClimbWindowDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::ClimbWindowDisabled);
}

bool PlayerFeatures::SetPullVictimFromWindowDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bPullVictimFromWindow>(
        CrippleBoxFeature::PullVictimFromWindowDisabled, disabled, "Pull Victim From Window");
}
bool PlayerFeatures::IsPullVictimFromWindowDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::PullVictimFromWindowDisabled);
}

bool PlayerFeatures::SetCoverDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCover>(
        CrippleBoxFeature::CoverDisabled, disabled, "Cover");
}
bool PlayerFeatures::IsCoverDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CoverDisabled);
}

bool PlayerFeatures::SetCoverTakedownDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCoverTakedown>(
        CrippleBoxFeature::CoverTakedownDisabled, disabled, "Cover Takedown");
}
bool PlayerFeatures::IsCoverTakedownDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CoverTakedownDisabled);
}

bool PlayerFeatures::SetCoverScaleDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCoverScale>(
        CrippleBoxFeature::CoverScaleDisabled, disabled, "Cover Scale");
}
bool PlayerFeatures::IsCoverScaleDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CoverScaleDisabled);
}

bool PlayerFeatures::SetCoverToCoverDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCoverToCover>(
        CrippleBoxFeature::CoverToCoverDisabled, disabled, "Cover To Cover");
}
bool PlayerFeatures::IsCoverToCoverDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CoverToCoverDisabled);
}

bool PlayerFeatures::SetBlindFireDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bBlindFire>(
        CrippleBoxFeature::BlindFireDisabled, disabled, "Blind Fire");
}
bool PlayerFeatures::IsBlindFireDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::BlindFireDisabled);
}

// =============================================================================
// NPC & BODY Interactions
// =============================================================================

bool PlayerFeatures::SetTakeClothesDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bTakeClothes>(
        CrippleBoxFeature::TakeClothesDisabled, disabled, "Take Clothes");
}
bool PlayerFeatures::IsTakeClothesDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::TakeClothesDisabled);
}

bool PlayerFeatures::SetThrowBodyOverRailDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bThrowBodyOverRail>(
        CrippleBoxFeature::ThrowBodyOverRailDisabled, disabled, "Throw Body Over Rail");
}
bool PlayerFeatures::IsThrowBodyOverRailDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::ThrowBodyOverRailDisabled);
}

bool PlayerFeatures::SetDumpBodyDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bDumpBody>(
        CrippleBoxFeature::DumpBodyDisabled, disabled, "Dump Body");
}
bool PlayerFeatures::IsDumpBodyDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::DumpBodyDisabled);
}

bool PlayerFeatures::SetDragBodyDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bDragBody>(
        CrippleBoxFeature::DragBodyDisabled, disabled, "Drag Body");
}
bool PlayerFeatures::IsDragBodyDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::DragBodyDisabled);
}

bool PlayerFeatures::SetGrabVictimDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bGrabVictim>(
        CrippleBoxFeature::GrabVictimDisabled, disabled, "Grab Victim");
}
bool PlayerFeatures::IsGrabVictimDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::GrabVictimDisabled);
}

bool PlayerFeatures::SetPushVictimThroughWindowDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bPushVictimThroughWindowAndRail>(
        CrippleBoxFeature::PushVictimThroughWindowDisabled, disabled, "Push Victim Through Window/Rail");
}
bool PlayerFeatures::IsPushVictimThroughWindowDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::PushVictimThroughWindowDisabled);
}

bool PlayerFeatures::SetKickVictimOverLedgeDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bKickVictimOverLedge>(
        CrippleBoxFeature::KickVictimOverLedgeDisabled, disabled, "Kick Victim Over Ledge");
}
bool PlayerFeatures::IsKickVictimOverLedgeDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::KickVictimOverLedgeDisabled);
}

// =============================================================================
// DOORs & HIDING & WORLD INTERACTIONS
// =============================================================================
bool PlayerFeatures::SetOperateCPDoorDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bOperateCPDoor>(
        CrippleBoxFeature::OperateCPDoorDisabled, disabled, "Operate CP Door");
}
bool PlayerFeatures::IsOperateCPDoorDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::OperateCPDoorDisabled);
}

bool PlayerFeatures::SetHideInClosetDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bHideInCloset>(
        CrippleBoxFeature::HideInClosetDisabled, disabled, "Hide In Closet");
}
bool PlayerFeatures::IsHideInClosetDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::HideInClosetDisabled);
}

bool PlayerFeatures::SetInteractionsDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bInteractions>(
        CrippleBoxFeature::InteractionsDisabled, disabled, "Interactions");
}
bool PlayerFeatures::IsInteractionsDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::InteractionsDisabled);
}

// =============================================================================
// ITEM USAGE
// =============================================================================
bool PlayerFeatures::SetItemsDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bItems>(
        CrippleBoxFeature::ItemsDisabled, disabled, "Items");
}
bool PlayerFeatures::IsItemsDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::ItemsDisabled);
}

bool PlayerFeatures::SetPickupItemDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bPickupItem>(
        CrippleBoxFeature::PickupItemDisabled, disabled, "Pickup Item");
}
bool PlayerFeatures::IsPickupItemDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::PickupItemDisabled);
}

bool PlayerFeatures::SetDropItemDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bDropItem>(
        CrippleBoxFeature::DropItemDisabled, disabled, "Drop Item");
}
bool PlayerFeatures::IsDropItemDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::DropItemDisabled);
}

bool PlayerFeatures::SetThrowItemDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bThrowItem>(
        CrippleBoxFeature::ThrowItemDisabled, disabled, "Throw Item");
}
bool PlayerFeatures::IsThrowItemDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::ThrowItemDisabled);
}

bool PlayerFeatures::SetPlaceItemDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bPlaceItem>(
        CrippleBoxFeature::PlaceItemDisabled, disabled, "Place Item");
}
bool PlayerFeatures::IsPlaceItemDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::PlaceItemDisabled);
}

bool PlayerFeatures::SetCanHolsterItemsDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCanHolsterItems>(
        CrippleBoxFeature::CanHolsterItemsDisabled, disabled, "Holster Items");
}
bool PlayerFeatures::IsCanHolsterItemsDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CanHolsterItemsDisabled);
}

// =============================================================================
// CLOSE COMBAT
// =============================================================================

bool PlayerFeatures::SetCloseCombatDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCloseCombat>(
        CrippleBoxFeature::CloseCombatDisabled, disabled, "Close Combat");
}
bool PlayerFeatures::IsCloseCombatDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CloseCombatDisabled);
}

bool PlayerFeatures::SetCloseCombatSnapNeckDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCloseCombatSnapNeck>(
        CrippleBoxFeature::CloseCombatSnapNeckDisabled, disabled, "CC Snap Neck");
}
bool PlayerFeatures::IsCloseCombatSnapNeckDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CloseCombatSnapNeckDisabled);
}

bool PlayerFeatures::SetCloseCombatChokeDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCloseCombatChoke>(
        CrippleBoxFeature::CloseCombatChokeDisabled, disabled, "CC Choke");
}
bool PlayerFeatures::IsCloseCombatChokeDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CloseCombatChokeDisabled);
}

bool PlayerFeatures::SetCloseCombatPistolFinishDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCloseCombatPistolFinish>(
        CrippleBoxFeature::CloseCombatPistolFinishDisabled, disabled, "CC Pistol Finish");
}
bool PlayerFeatures::IsCloseCombatPistolFinishDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CloseCombatPistolFinishDisabled);
}

bool PlayerFeatures::SetCloseCombatPropsDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCloseCombatProps>(
        CrippleBoxFeature::CloseCombatPropsDisabled, disabled, "CC Props");
}
bool PlayerFeatures::IsCloseCombatPropsDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CloseCombatPropsDisabled);
}

bool PlayerFeatures::SetCloseCombatStandardDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCloseCombatStandard>(
        CrippleBoxFeature::CloseCombatStandardDisabled, disabled, "CC Standard");
}
bool PlayerFeatures::IsCloseCombatStandardDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CloseCombatStandardDisabled);
}

bool PlayerFeatures::SetCloseCombatFakeSwingDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCloseCombatFakeSwing>(
        CrippleBoxFeature::CloseCombatFakeSwingDisabled, disabled, "CC Fake Swing");
}
bool PlayerFeatures::IsCloseCombatFakeSwingDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CloseCombatFakeSwingDisabled);
}

// =============================================================================
// AIMING & SHOOTING
// =============================================================================

bool PlayerFeatures::SetAimDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bAim>(
        CrippleBoxFeature::AimDisabled, disabled, "Aim");
}
bool PlayerFeatures::IsAimDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::AimDisabled);
}

bool PlayerFeatures::SetHairTriggerDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bHairTrigger>(
        CrippleBoxFeature::HairTriggerDisabled, disabled, "Hair Trigger");
}
bool PlayerFeatures::IsHairTriggerDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::HairTriggerDisabled);
}

bool PlayerFeatures::SetFireDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bFire>(
        CrippleBoxFeature::FireDisabled, disabled, "Fire");
}
bool PlayerFeatures::IsFireDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::FireDisabled);
}


// =============================================================================
// CAMERA
// =============================================================================
bool PlayerFeatures::SetGameCameraAutoAlignDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bGameCameraAutoAlign>(
        CrippleBoxFeature::GameCameraAutoAlignDisabled, disabled, "Camera Auto Align");
}
bool PlayerFeatures::IsGameCameraAutoAlignDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::GameCameraAutoAlignDisabled);
}

bool PlayerFeatures::SetCameraSideDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bCameraSide>(
        CrippleBoxFeature::CameraSideDisabled, disabled, "Camera Side");
}
bool PlayerFeatures::IsCameraSideDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::CameraSideDisabled);
}

bool PlayerFeatures::SetSelfieModeDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bNotSelfieMode>(
        CrippleBoxFeature::SelfieModeDisabled, disabled, "Selfie Mode");
}
bool PlayerFeatures::IsSelfieModeDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::SelfieModeDisabled);
}

bool PlayerFeatures::SetUseDeathAnimationDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bUseDeathAnimation>(
        CrippleBoxFeature::UseDeathAnimationDisabled, disabled, "Death Animation");
}
bool PlayerFeatures::IsUseDeathAnimationDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::UseDeathAnimationDisabled);
}

// =============================================================================
// INSTINCT & UI
// =============================================================================

bool PlayerFeatures::SetInstinctDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bInstinct>(
        CrippleBoxFeature::InstinctDisabled, disabled, "Instinct");
}
bool PlayerFeatures::IsInstinctDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::InstinctDisabled);
}

bool PlayerFeatures::SetOpenLogbookDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bOpenLogbook>(
        CrippleBoxFeature::OpenLogbookDisabled, disabled, "Open Logbook");
}
bool PlayerFeatures::IsOpenLogbookDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::OpenLogbookDisabled);
}

bool PlayerFeatures::SetOpenPauseMenuDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bOpenPauseMenu>(
        CrippleBoxFeature::OpenPauseMenuDisabled, disabled, "Open Pause Menu");
}
bool PlayerFeatures::IsOpenPauseMenuDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::OpenPauseMenuDisabled);
}

// =============================================================================
// VR
// =============================================================================
bool PlayerFeatures::SetVRTurnDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bVRTurn>(
        CrippleBoxFeature::VRTurnDisabled, disabled, "VR Turn");
}
bool PlayerFeatures::IsVRTurnDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::VRTurnDisabled);
}

bool PlayerFeatures::SetVRThrowDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bVRThrow>(
        CrippleBoxFeature::VRThrowDisabled, disabled, "VR Throw");
}
bool PlayerFeatures::IsVRThrowDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::VRThrowDisabled);
}

// =============================================================================
// Various Movement related permissions
// =============================================================================

bool PlayerFeatures::SetRunDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bRun>(
        CrippleBoxFeature::RunDisabled, disabled, "Run");
}
bool PlayerFeatures::IsRunDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::RunDisabled);
}

bool PlayerFeatures::SetFastWalkDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bFastWalk>(
        CrippleBoxFeature::FastWalkDisabled, disabled, "Fast Walk");
}
bool PlayerFeatures::IsFastWalkDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::FastWalkDisabled);
}

bool PlayerFeatures::SetSneakDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bSneak>(
        CrippleBoxFeature::SneakDisabled, disabled, "Sneak");
}
bool PlayerFeatures::IsSneakDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::SneakDisabled);
}

bool PlayerFeatures::SetNoSnapSneakDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bNoSnapSneak>(
        CrippleBoxFeature::NoSnapSneakDisabled, disabled, "No-Snap Sneak");
}
bool PlayerFeatures::IsNoSnapSneakDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::NoSnapSneakDisabled);
}

bool PlayerFeatures::SetStandUpDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bStandUp>(
        CrippleBoxFeature::StandUpDisabled, disabled, "Stand Up");
}
bool PlayerFeatures::IsStandUpDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::StandUpDisabled);
}

bool PlayerFeatures::SetTurnDisabled(bool disabled) {
    return ToggleCrippleBoxFeature<&ZHM5CrippleBox::m_bTurn>(
        CrippleBoxFeature::TurnDisabled, disabled, "Turn");
}
bool PlayerFeatures::IsTurnDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::TurnDisabled);
}

// =============================================================================
// POSITION & MOVEMENT
// =============================================================================

SVector3 PlayerFeatures::GetPosition() const {
    ZSpatialEntity* spatial = GetSpatialEntity();
    if (!spatial) {
        return SVector3{0, 0, 0};
    }

    SMatrix worldMatrix = spatial->GetWorldMatrix();
    return SVector3{
        worldMatrix.Trans.x,
        worldMatrix.Trans.y,
        worldMatrix.Trans.z
    };
}

bool PlayerFeatures::SetPosition(float x, float y, float z) {
    return SetPosition(SVector3{x, y, z});
}

bool PlayerFeatures::SetPosition(const SVector3& pos) {
    ZSpatialEntity* spatial = GetSpatialEntity();
    if (!spatial) {
        Logger::Error("[PlayerFeatures] Cannot set position - no spatial entity");
        return false;
    }

    SMatrix worldMatrix = spatial->GetWorldMatrix();
    worldMatrix.Trans.x = pos.x;
    worldMatrix.Trans.y = pos.y;
    worldMatrix.Trans.z = pos.z;

    spatial->SetWorldMatrix(worldMatrix);

    Logger::Debug("[PlayerFeatures] Teleported to ({:.2f}, {:.2f}, {:.2f})", pos.x, pos.y, pos.z);
    return true;
}

SVector3 PlayerFeatures::GetForward() const {
    ZSpatialEntity* spatial = GetSpatialEntity();
    if (!spatial) {
        return SVector3{0, 0, 1};
    }

    SMatrix worldMatrix = spatial->GetWorldMatrix();
    return SVector3{
        worldMatrix.ZAxis.x,
        worldMatrix.ZAxis.y,
        worldMatrix.ZAxis.z
    };
}

SVector3 PlayerFeatures::GetRotation() const {
    ZSpatialEntity* spatial = GetSpatialEntity();
    if (!spatial) {
        return SVector3{0, 0, 0};
    }

    SMatrix worldMatrix = spatial->GetWorldMatrix();

    // Extract yaw from rotation matrix (simplified)
    float yaw = atan2(worldMatrix.XAxis.y, worldMatrix.XAxis.x) * (180.0f / 3.14159f);

    return SVector3{0, 0, yaw};
}

bool PlayerFeatures::SetRotation(float yaw) {
    ZSpatialEntity* spatial = GetSpatialEntity();
    if (!spatial) {
        return false;
    }

    SMatrix worldMatrix = spatial->GetWorldMatrix();

    // Convert yaw to radians
    float rad = yaw * (3.14159f / 180.0f);
    float c = cos(rad);
    float s = sin(rad);

    // Rotate around Z axis
    worldMatrix.XAxis.x = c;
    worldMatrix.XAxis.y = s;
    worldMatrix.YAxis.x = -s;
    worldMatrix.YAxis.y = c;

    spatial->SetWorldMatrix(worldMatrix);
    return true;
}

// =============================================================================
// OUTFIT
// =============================================================================

std::string PlayerFeatures::GetOutfitName() const {
    ZHitman5* player = GetRawPlayer();
    if (!player) return "";

    if (!player->m_rOutfitKit.m_pInterfaceRef) return "";

    return player->m_rOutfitKit.m_pInterfaceRef->m_sCommonName.c_str();
}

int PlayerFeatures::GetOutfitCharset() const {
    ZHitman5* player = GetRawPlayer();
    if (!player) return 0;

    return player->m_nOutfitCharset;
}

int PlayerFeatures::GetOutfitVariation() const {
    ZHitman5* player = GetRawPlayer();
    if (!player) return 0;

    return player->m_nOutfitVariation;
}

std::vector<PlayerFeatures::OutfitInfo> PlayerFeatures::GetAvailableOutfits() const {
    std::vector<OutfitInfo> outfits;

    if (!Globals::ContentKitManager) {
        return outfits;
    }

    auto& repo = Globals::ContentKitManager->m_repositoryGlobalOutfitKits;

    // Iterate through the repository map
    // The map key is ZRepositoryID, value is TEntityRef<ZGlobalOutfitKit>
    // We need to iterate manually as standard iterators might not work directly with the custom map type if it's not std::map
    // Assuming it behaves like a standard container or we can access it via SDK methods

    // Based on Player mod usage:
    // s_ContentKitManager->m_repositoryGlobalOutfitKits is likely a ZMap or std::map

    for (const auto& pair : repo) {
        const ZRepositoryID& id = pair.first;
        const TEntityRef<ZGlobalOutfitKit>& kit = pair.second;

        if (kit.m_pInterfaceRef) {
            OutfitInfo info;
            info.name = kit.m_pInterfaceRef->m_sCommonName.c_str();
            info.id = id.ToString().c_str();
            outfits.push_back(info);
        }
    }

    return outfits;
}

bool PlayerFeatures::SetOutfit(const std::string& outfitId) {
    ZHitman5* player = GetRawPlayer();
    if (!player) return false;

    if (!Globals::ContentKitManager) return false;


    ZRepositoryID targetId(ZString::AllocateFromCStr(outfitId.c_str()));

    // Find the outfit kit
    auto it = Globals::ContentKitManager->m_repositoryGlobalOutfitKits.find(targetId);
    if (it == Globals::ContentKitManager->m_repositoryGlobalOutfitKits.end()) {
        Logger::Error("[PlayerFeatures] Outfit ID not found: {}", outfitId);
        return false;
    }

    TEntityRef<ZGlobalOutfitKit> kit = it->second;
    if (!kit.m_pInterfaceRef) {
        return false;
    }

    // Use default variation (0) and charset (0) for now
    // We could expose these later if needed
    uint8_t charSetIndex = 0;
    uint8_t variationIndex = 0;

    // Call the SDK function to set outfit
    Functions::ZHitman5_SetOutfit->Call(
        player,
        kit,
        charSetIndex,
        variationIndex,
        false, // bForce
        false  // bInstant
    );

    Logger::Info("[PlayerFeatures] Set outfit to: {}", kit.m_pInterfaceRef->m_sCommonName.c_str());
    return true;
}
