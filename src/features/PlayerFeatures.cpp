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

// =============================================================================
// AMMO
// =============================================================================

bool PlayerFeatures::SetInfiniteAmmo(bool enabled) {
    auto& helper = CrippleBoxHelper::Get();

    if (enabled) {
        helper.EnableFeature(CrippleBoxFeature::InfiniteAmmo);
        bool success = helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->m_bLimitedAmmo = false;
        });

        if (success) {
            Logger::Info("[PlayerFeatures] Infinite Ammo: ON");
        }
        return success;
    }

    // When disabling
    helper.DisableFeature(CrippleBoxFeature::InfiniteAmmo);

    if (helper.HasActiveFeatures()) {
        // Other features still active, just reset this property
        helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->m_bLimitedAmmo = true;
        });
    } else {
        // No features active, destroy entity
        helper.TryDestroyEntity();
    }

    Logger::Info("[PlayerFeatures] Infinite Ammo: OFF");
    return true;
}

bool PlayerFeatures::IsInfiniteAmmoEnabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::InfiniteAmmo);
}

// =============================================================================
// MOVEMENT CONTROL
// =============================================================================

bool PlayerFeatures::SetMovementDisabled(bool disabled) {
    auto& helper = CrippleBoxHelper::Get();

    if (disabled) {
        helper.EnableFeature(CrippleBoxFeature::MovementDisabled);
        bool success = helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->m_bMovementAllowed = false;
        });

        if (success) {
            Logger::Info("[PlayerFeatures] Movement: DISABLED");
        }
        return success;
    }

    // When enabling movement
    helper.DisableFeature(CrippleBoxFeature::MovementDisabled);

    if (helper.HasActiveFeatures()) {
        // Other features still active, just reset this property
        helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->m_bMovementAllowed = true;
        });
    } else {
        // No features active, destroy entity
        helper.TryDestroyEntity();
    }

    Logger::Info("[PlayerFeatures] Movement: ENABLED");
    return true;
}

bool PlayerFeatures::IsMovementDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::MovementDisabled);
}


// =============================================================================
// PLAYER RELATED VARIOUS
// =============================================================================

bool PlayerFeatures::SetFiberwireKillDisabled(bool disabled) {
    auto& helper = CrippleBoxHelper::Get();

    if (disabled) {
        helper.EnableFeature(CrippleBoxFeature::FiberwireKillDisabled);
        bool success = helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->m_bFiberWireKill = false;
        });

        if (success) {
            Logger::Info("[PlayerFeatures] Fiberwire Kill: DISABLED");
        }
        return success;
    }

    // When enabling fiberwire kill
    helper.DisableFeature(CrippleBoxFeature::FiberwireKillDisabled);

    if (helper.HasActiveFeatures()) {
        // Other features still active, just reset this property
        helper.ApplyProperty([](ZHM5CrippleBox* box) {
            box->m_bFiberWireKill = true;
        });
    } else {
        // No features active, destroy entity
        helper.TryDestroyEntity();
    }

    Logger::Info("[PlayerFeatures] Fiberwire Kill: ENABLED");
    return true;
}

bool PlayerFeatures::IsFiberwireKillDisabled() {
    return CrippleBoxHelper::Get().IsFeatureEnabled(CrippleBoxFeature::FiberwireKillDisabled);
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
