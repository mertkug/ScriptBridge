#include "ActorFeatures.h"

#include <Logging.h>
#include <Functions.h>
#include <IModSDK.h>
#include "../helpers/EntitySpawner.h"

#include <Glacier/ZModule.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZSetpieceEntity.h>
#include <Globals.h>

// =============================================================================
// SINGLETON
// =============================================================================

ActorFeatures& ActorFeatures::Get() {
    static ActorFeatures instance;
    return instance;
}

// =============================================================================
// LIFECYCLE
// =============================================================================

void ActorFeatures::Initialize() {
    Logger::Info("[ActorFeatures] Initializing...");
    m_SpawnedActors.clear();
}

void ActorFeatures::Shutdown() {
    Logger::Info("[ActorFeatures] Shutting down...");
    KillAllSpawnedActors();
}

// =============================================================================
// ACTOR SPAWNING
// =============================================================================

ZEntityRef ActorFeatures::SpawnActor(
    const std::string& p_ActorName,
    const ZRepositoryID& p_RepositoryID,
    const TEntityRef<ZGlobalOutfitKit>& p_GlobalOutfitKit,
    uint8_t p_CharacterSetIndex,
    const std::string& p_CharSetCharacterType,
    uint8_t p_OutfitVariationIndex
) {
    // Get player position for spawn location
    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        Logger::Error("[ActorFeatures] No local hitman - cannot determine spawn position.");
        return {};
    }

    ZSpatialEntity* s_HitmanSpatialEntity = s_LocalHitman.m_ref.QueryInterface<ZSpatialEntity>();
    if (!s_HitmanSpatialEntity) {
        Logger::Error("[ActorFeatures] Could not get hitman spatial entity.");
        return {};
    }

    return SpawnActorAt(
        p_ActorName,
        p_RepositoryID,
        p_GlobalOutfitKit,
        p_CharacterSetIndex,
        p_CharSetCharacterType,
        p_OutfitVariationIndex,
        s_HitmanSpatialEntity->GetWorldMatrix()
    );
}

ZEntityRef ActorFeatures::SpawnActorAt(
    const std::string& p_ActorName,
    const ZRepositoryID& p_RepositoryID,
    const TEntityRef<ZGlobalOutfitKit>& p_GlobalOutfitKit,
    uint8_t p_CharacterSetIndex,
    const std::string& p_CharSetCharacterType,
    uint8_t p_OutfitVariationIndex,
    const SMatrix& p_WorldMatrix
) {
    ZEntityRef s_NewEntity;

    const auto s_RuntimeResourceId = ResId<
        "[assembly:/templates/gameplay/ai2/actors.template?/npcactor.entitytemplate].pc_entitytype">;

    EntitySpawner::SpawnFromResourceId(
        s_RuntimeResourceId,
        s_NewEntity,
        "[ActorFeatures]"
    );

    // Validate the spawned entity - check for dummy/invalid entity
    if (!s_NewEntity.m_pEntity) {
        Logger::Error("[ActorFeatures] Could not spawn actor entity (received dummy entity).");
        return ZEntityRef{};
    }

    ZActor* s_Actor = s_NewEntity.QueryInterface<ZActor>();

    if (!s_Actor) {
        Logger::Error("[ActorFeatures] Spawned entity is not a ZActor.");
        return {};
    }

    // Configure actor properties
    s_Actor->m_sActorName = p_ActorName;
    s_Actor->m_bStartEnabled = true;
    s_Actor->m_nOutfitCharset = p_CharacterSetIndex;
    s_Actor->m_nOutfitVariation = p_OutfitVariationIndex;
    s_Actor->m_OutfitRepositoryID = p_RepositoryID;
    s_Actor->m_eRequiredVoiceVariation = EActorVoiceVariation::eAVV_Undefined;

    // Activate the actor
    s_Actor->Activate(0);

    // Set position
    if (ZSpatialEntity* s_ActorSpatialEntity = s_NewEntity.QueryInterface<ZSpatialEntity>()) {
        s_ActorSpatialEntity->SetWorldMatrix(p_WorldMatrix);
    }

    // Apply outfit if provided
    if (p_GlobalOutfitKit) {
        EquipOutfit(
            p_GlobalOutfitKit,
            p_CharacterSetIndex,
            p_CharSetCharacterType,
            p_OutfitVariationIndex,
            s_Actor
        );
    }

    // Track the spawned actor
    m_SpawnedActors.push_back(s_NewEntity);

    Logger::Info("[ActorFeatures] Spawned actor '{}' successfully.", p_ActorName);
    return s_NewEntity;
}

// =============================================================================
// OUTFIT MANAGEMENT
// =============================================================================

void ActorFeatures::EquipOutfit(
    const TEntityRef<ZGlobalOutfitKit>& p_GlobalOutfitKit,
    uint8_t p_CharSetIndex,
    const std::string& p_CharSetCharacterType,
    uint8_t p_OutfitVariationIndex,
    ZActor* p_Actor
) {
    if (!p_Actor) {
        Logger::Error("[ActorFeatures] Could not equip outfit - no actor provided.");
        return;
    }

    if (!p_GlobalOutfitKit.m_pInterfaceRef) {
        Logger::Error("[ActorFeatures] Could not equip outfit - invalid outfit kit.");
        return;
    }

    std::vector<ZRuntimeResourceID> s_ActorOutfitVariations;

    if (p_CharSetCharacterType != "HeroA") {
        const ZOutfitVariationCollection* s_OutfitVariationCollection = 
            p_GlobalOutfitKit.m_pInterfaceRef->m_aCharSets[p_CharSetIndex].m_pInterfaceRef;

        if (!s_OutfitVariationCollection) {
            Logger::Error("[ActorFeatures] Invalid outfit variation collection.");
            return;
        }

        const TEntityRef<ZCharsetCharacterType>* s_CharsetCharacterType2 = 
            &s_OutfitVariationCollection->m_aCharacters[0];
        const TEntityRef<ZCharsetCharacterType>* s_CharsetCharacterType = nullptr;

        if (p_CharSetCharacterType == "Nude") {
            s_CharsetCharacterType = &s_OutfitVariationCollection->m_aCharacters[1];
        } else if (p_CharSetCharacterType == "HeroA") {
            s_CharsetCharacterType = &s_OutfitVariationCollection->m_aCharacters[2];
        }

        // Store original outfit variations
        for (size_t i = 0; i < s_CharsetCharacterType2->m_pInterfaceRef->m_aVariations.size(); ++i) {
            s_ActorOutfitVariations.push_back(
                s_CharsetCharacterType2->m_pInterfaceRef->m_aVariations[i].m_pInterfaceRef->m_Outfit
            );
        }

        // Swap outfit variations if using non-Actor character type
        if (s_CharsetCharacterType) {
            for (size_t i = 0; i < s_CharsetCharacterType2->m_pInterfaceRef->m_aVariations.size(); ++i) {
                s_CharsetCharacterType2->m_pInterfaceRef->m_aVariations[i].m_pInterfaceRef->m_Outfit =
                    s_CharsetCharacterType->m_pInterfaceRef->m_aVariations[i].m_pInterfaceRef->m_Outfit;
            }
        }
    }

    // Apply the outfit
    Functions::ZActor_SetOutfit->Call(
        p_Actor,
        p_GlobalOutfitKit,
        p_CharSetIndex,
        p_OutfitVariationIndex,
        false
    );

    // Restore original outfit variations
    if (p_CharSetCharacterType != "Actor") {
        const ZOutfitVariationCollection* s_OutfitVariationCollection = 
            p_GlobalOutfitKit.m_pInterfaceRef->m_aCharSets[p_CharSetIndex].m_pInterfaceRef;
        const TEntityRef<ZCharsetCharacterType>* s_CharsetCharacterType = 
            &s_OutfitVariationCollection->m_aCharacters[0];

        for (size_t i = 0; i < s_ActorOutfitVariations.size(); ++i) {
            s_CharsetCharacterType->m_pInterfaceRef->m_aVariations[i].m_pInterfaceRef->m_Outfit =
                s_ActorOutfitVariations[i];
        }
    }

    Logger::Debug("[ActorFeatures] Equipped outfit on actor.");
}

// =============================================================================
// SPAWNED ACTOR TRACKING
// =============================================================================

const std::vector<ZEntityRef>& ActorFeatures::GetSpawnedActors() const {
    return m_SpawnedActors;
}

void ActorFeatures::KillActor(ZEntityRef& actorRef) {
    if (!actorRef.m_pEntity) {
        return;
    }

    // Remove from tracking
    const auto it = std::ranges::find_if(m_SpawnedActors,
                                   [&actorRef](const ZEntityRef& ref) { return ref.m_pEntity == actorRef.m_pEntity; });
    
    if (it != m_SpawnedActors.end()) {
        m_SpawnedActors.erase(it);
    }

    // Kill the actor
    ZActor* actor = actorRef.QueryInterface<ZActor>();
    if (actor) {
        TEntityRef<IItem> s_Item;
        TEntityRef<ZSetpieceEntity> s_SetPieceEntity;
        Functions::ZActor_KillActor->Call(
            actor, s_Item, s_SetPieceEntity, 
            EDamageEvent::eDE_UNDEFINED, EDeathBehavior::eDB_IMPACT_ANIM
        );
    }
    actorRef = {};

    Logger::Debug("[ActorFeatures] Killed actor.");
}

void ActorFeatures::KillAllSpawnedActors() {
    Logger::Info("[ActorFeatures] Killing {} spawned actors...", m_SpawnedActors.size());
    
    for (auto& actorRef : m_SpawnedActors) {
        if (actorRef.m_pEntity) {
            ZActor* actor = actorRef.QueryInterface<ZActor>();
            if (actor) {
                TEntityRef<IItem> s_Item;
                TEntityRef<ZSetpieceEntity> s_SetPieceEntity;
                Functions::ZActor_KillActor->Call(
                    actor, s_Item, s_SetPieceEntity, 
                    EDamageEvent::eDE_UNDEFINED, EDeathBehavior::eDB_IMPACT_ANIM
                );
            }
        }
    }
    m_SpawnedActors.clear();
}

// =============================================================================
// WORLD ACTOR ACCESS
// =============================================================================

void ActorFeatures::OnActorCreated(ZActor* p_Actor) {
    // No longer needed - we use Globals::ActorManager->m_aActiveActors directly
    // Keeping for backward compatibility with existing hook
}

const std::vector<ZActor*>& ActorFeatures::GetAllWorldActors() const {
    // Note: This returns our cached list. Use GetActorsInRadius for real-time enumeration.
    return m_WorldActors;
}

void ActorFeatures::ClearWorldActorCache() {
    m_WorldActors.clear();
}

// =============================================================================
// SPATIAL QUERIES
// =============================================================================

namespace {
    float CalculateDistance(const SVector3& a, const SVector3& b) {
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        float dz = b.z - a.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    SVector3 GetActorPosition(const TEntityRef<ZActor>& actorRef) {
        if (!actorRef.m_pInterfaceRef) {
            return SVector3{0, 0, 0};
        }
        // Use QueryInterface on the ZEntityRef (m_ref) to get ZSpatialEntity
        ZSpatialEntity* spatial = actorRef.m_ref.QueryInterface<ZSpatialEntity>();
        if (!spatial) {
            return SVector3{0, 0, 0};
        }
        SMatrix worldMatrix = spatial->GetWorldMatrix();
        return SVector3{worldMatrix.Trans.x, worldMatrix.Trans.y, worldMatrix.Trans.z};
    }
}

std::vector<ZActor*> ActorFeatures::GetActorsInRadius(const SVector3& p_Center, float p_Radius) {
    std::vector<ZActor*> result;

    // Use the game's ActorManager to enumerate all active actors
    if (!Globals::ActorManager || !Globals::NextActorId) {
        Logger::Warn("[ActorFeatures] ActorManager not available");
        return result;
    }

    for (int i = 0; i < *Globals::NextActorId; ++i) {
        const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
        if (!actorRef.m_pInterfaceRef) {
            continue;
        }

        SVector3 actorPos = GetActorPosition(actorRef);
        float distance = CalculateDistance(p_Center, actorPos);

        if (distance <= p_Radius) {
            result.push_back(actorRef.m_pInterfaceRef);
        }
    }

    Logger::Debug("[ActorFeatures] Found {} actors within radius {} of ({}, {}, {})",
        result.size(), p_Radius, p_Center.x, p_Center.y, p_Center.z);

    return result;
}

int ActorFeatures::KillActorsInRadius(const SVector3& p_Center, float p_Radius,
    EDamageEvent p_DamageEvent, EDeathBehavior p_DeathBehavior) {
    // Use the game's ActorManager to enumerate all active actors
    if (!Globals::ActorManager || !Globals::NextActorId) {
        Logger::Warn("[ActorFeatures] ActorManager not available");
        return 0;
    }

    // First collect actors to kill (don't modify while iterating)
    std::vector<ZActor*> actorsToKill;
    
    for (int i = 0; i < *Globals::NextActorId; ++i) {
        const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
        ZActor* actor = actorRef.m_pInterfaceRef;
        if (!actor) {
            continue;
        }

        SVector3 actorPos = GetActorPosition(actorRef);
        float distance = CalculateDistance(p_Center, actorPos);

        if (distance <= p_Radius) {
            actorsToKill.push_back(actor);
        }
    }

    int killedCount = 0;
    for (ZActor* actor : actorsToKill) {
        if (!actor) {
            continue;
        }

        // Kill the actor with proper SDK call
        TEntityRef<IItem> s_Item;
        TEntityRef<ZSetpieceEntity> s_SetPieceEntity;
        Functions::ZActor_KillActor->Call(
            actor, s_Item, s_SetPieceEntity, p_DamageEvent, p_DeathBehavior
        );
        killedCount++;
    }

    Logger::Info("[ActorFeatures] Killed {} actors within radius {} of ({}, {}, {})",
        killedCount, p_Radius, p_Center.x, p_Center.y, p_Center.z);

    return killedCount;
}

bool ActorFeatures::KillClosestActor(const SVector3& p_Position, float p_MaxDistance,
    EDamageEvent p_DamageEvent, EDeathBehavior p_DeathBehavior) {
    // Use the game's ActorManager to enumerate all active actors
    if (!Globals::ActorManager || !Globals::NextActorId) {
        Logger::Warn("[ActorFeatures] ActorManager not available");
        return false;
    }

    float closestDistance = p_MaxDistance;
    ZActor* closestActor = nullptr;

    for (int i = 0; i < *Globals::NextActorId; ++i) {
        const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
        if (!actorRef.m_pInterfaceRef) {
            continue;
        }

        SVector3 actorPos = GetActorPosition(actorRef);
        float distance = CalculateDistance(p_Position, actorPos);

        if (distance < closestDistance) {
            closestDistance = distance;
            closestActor = actorRef.m_pInterfaceRef;
        }
    }

    if (!closestActor) {
        Logger::Debug("[ActorFeatures] No actors found within {} of ({}, {}, {})",
            p_MaxDistance, p_Position.x, p_Position.y, p_Position.z);
        return false;
    }

    // Store name before killing
    std::string actorName = closestActor->m_sActorName.c_str();

    // Kill the actor with proper SDK call
    TEntityRef<IItem> s_Item;
    TEntityRef<ZSetpieceEntity> s_SetPieceEntity;
    Functions::ZActor_KillActor->Call(
        closestActor, s_Item, s_SetPieceEntity, p_DamageEvent, p_DeathBehavior
    );

    Logger::Info("[ActorFeatures] Killed closest actor '{}' at distance {}", 
        actorName, closestDistance);
    return true;
}

bool ActorFeatures::DisableClosestActor(const SVector3& p_Position, float p_MaxDistance) {
    // Use the game's ActorManager to enumerate all active actors
    if (!Globals::ActorManager || !Globals::NextActorId) {
        Logger::Warn("[ActorFeatures] ActorManager not available");
        return false;
    }

    float closestDistance = p_MaxDistance;
    ZActor* closestActor = nullptr;
    TEntityRef<ZActor> closestActorRef;

    for (int i = 0; i < *Globals::NextActorId; ++i) {
        const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
        if (!actorRef.m_pInterfaceRef) {
            continue;
        }

        SVector3 actorPos = GetActorPosition(actorRef);
        float distance = CalculateDistance(p_Position, actorPos);

        if (distance < closestDistance) {
            closestDistance = distance;
            closestActor = actorRef.m_pInterfaceRef;
            closestActorRef = actorRef;
        }
    }

    if (!closestActor) {
        Logger::Debug("[ActorFeatures] No actors found within {} of ({}, {}, {})",
            p_MaxDistance, p_Position.x, p_Position.y, p_Position.z);
        return false;
    }

    // Read alive state
    uint8_t state = *reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(closestActor) + 0xEA0);
    bool isAlive = (state == 1 || state == 2);
    // Force kill (set to dead state)
    *reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(closestActor) + 0xEA0) = 3;

    // Signal the actor - SignalInputPin is on ZEntityRef
    // ZActorInventoryHandler inventoryHandler;
    // Functions::ZActorInventoryHandler_ItemPickup->Call(inventoryHandler);
    // return true;
}

bool ActorFeatures::TeleportAwayClosestActor(const SVector3& p_Position, float p_MaxDistance) {
    if (!Globals::ActorManager || !Globals::NextActorId) {
        Logger::Warn("[ActorFeatures] ActorManager not available");
        return false;
    }

    float closestDistance = p_MaxDistance;
    int closestIndex = -1;

    for (int i = 0; i < *Globals::NextActorId; ++i) {
        const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
        if (!actorRef.m_pInterfaceRef) {
            continue;
        }

        SVector3 actorPos = GetActorPosition(actorRef);
        float distance = CalculateDistance(p_Position, actorPos);

        if (distance < closestDistance) {
            closestDistance = distance;
            closestIndex = i;
        }
    }

    if (closestIndex < 0) {
        Logger::Debug("[ActorFeatures] No actors found within {} of ({}, {}, {})",
            p_MaxDistance, p_Position.x, p_Position.y, p_Position.z);
        return false;
    }

    const auto& actorRef = Globals::ActorManager->m_aActiveActors[closestIndex];
    ZActor* actor = actorRef.m_pInterfaceRef;
    std::string actorName = actor->m_sActorName.c_str();

    // Get spatial entity and teleport far underground
    ZSpatialEntity* spatial = actorRef.m_ref.QueryInterface<ZSpatialEntity>();
    if (!spatial) {
        Logger::Warn("[ActorFeatures] Actor has no spatial entity");
        return false;
    }

    // Teleport to far underground (effectively "disabling" them)
    SMatrix m = spatial->GetWorldMatrix();
    m.Trans.x = 0;
    m.Trans.y = -10000;  // Far underground
    m.Trans.z = 0;
    spatial->SetWorldMatrix(m);

    Logger::Info("[ActorFeatures] Teleported actor '{}' away (underground)", actorName);
    return true;
}
