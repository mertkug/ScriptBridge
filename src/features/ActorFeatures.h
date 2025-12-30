#pragma once

#include <Glacier/ZMath.h>
#include <Glacier/ZEntity.h>
#include <Glacier/ZActor.h>
#include <Glacier/ZOutfit.h>
#include <Glacier/ZContentKitManager.h>
#include <string>
#include <vector>

/**
 * @brief High-level Actor Features API
 *
 * This class provides utilities for spawning and managing NPCs/Actors
 * in HITMAN 3. It handles actor creation, outfit assignment, and positioning.
 *
 * Usage from Lua:
 *   Game.Actor.SpawnActor("TestNPC", repositoryId, outfit, 0, "Actor", 0)
 */
class ActorFeatures {
public:
    // Singleton access
    static ActorFeatures& Get();

    // -------------------------------------------------------------------------
    // LIFECYCLE
    // -------------------------------------------------------------------------

    void Initialize();
    void Shutdown();

    // -------------------------------------------------------------------------
    // ACTOR SPAWNING
    // -------------------------------------------------------------------------

    /**
     * @brief Spawn a new NPC actor at the player's location
     *
     * @param p_ActorName Display name for the actor
     * @param p_RepositoryID Repository ID for the actor
     * @param p_GlobalOutfitKit The outfit kit to use
     * @param p_CharacterSetIndex Character set index within the outfit
     * @param p_CharSetCharacterType Type: "Actor", "Nude", or "HeroA"
     * @param p_OutfitVariationIndex Variation index within the character set
     * @return The spawned actor entity ref, or empty if failed
     */
    ZEntityRef SpawnActor(
        const std::string& p_ActorName,
        const ZRepositoryID& p_RepositoryID,
        const TEntityRef<ZGlobalOutfitKit>& p_GlobalOutfitKit,
        uint8_t p_CharacterSetIndex,
        const std::string& p_CharSetCharacterType,
        uint8_t p_OutfitVariationIndex
    );

    /**
     * @brief Spawn an actor at a specific position
     */
    ZEntityRef SpawnActorAt(
        const std::string& p_ActorName,
        const ZRepositoryID& p_RepositoryID,
        const TEntityRef<ZGlobalOutfitKit>& p_GlobalOutfitKit,
        uint8_t p_CharacterSetIndex,
        const std::string& p_CharSetCharacterType,
        uint8_t p_OutfitVariationIndex,
        const SMatrix& p_WorldMatrix
    );

    // -------------------------------------------------------------------------
    // OUTFIT MANAGEMENT
    // -------------------------------------------------------------------------

    /**
     * @brief Equip an outfit on an existing actor
     *
     * @param p_GlobalOutfitKit The outfit kit to use
     * @param p_CharSetIndex Character set index
     * @param p_CharSetCharacterType Type: "Actor", "Nude", or "HeroA"
     * @param p_OutfitVariationIndex Variation index
     * @param p_Actor The actor to equip
     */
    void EquipOutfit(
        const TEntityRef<ZGlobalOutfitKit>& p_GlobalOutfitKit,
        uint8_t p_CharSetIndex,
        const std::string& p_CharSetCharacterType,
        uint8_t p_OutfitVariationIndex,
        ZActor* p_Actor
    );

    // -------------------------------------------------------------------------
    // WORLD ACTOR TRACKING
    // -------------------------------------------------------------------------

    /**
     * @brief Called when any actor is created in the world
     * @param p_Actor The actor that was created
     */
    void OnActorCreated(ZActor* p_Actor);

    /// Get all known world actors (tracked via OnActorCreated hook)
    const std::vector<ZActor*>& GetAllWorldActors() const;

    /// Clear the world actor cache (call on scene change)
    void ClearWorldActorCache();

    // -------------------------------------------------------------------------
    // SPAWNED ACTOR TRACKING
    // -------------------------------------------------------------------------

    /// Get all actors spawned by this system
    const std::vector<ZEntityRef>& GetSpawnedActors() const;

    /// Delete a specific spawned actor
    void KillActor(ZEntityRef& actor);

    /// Delete all spawned actors
    void KillAllSpawnedActors();

    // -------------------------------------------------------------------------
    // SPATIAL QUERIES
    // -------------------------------------------------------------------------

    /**
     * @brief Get all world actors within a radius of a position
     * @note Searches ALL world actors, not just mod-spawned ones
     *
     * @param p_Center World position to search from
     * @param p_Radius Search radius in game units
     * @return Vector of actor pointers within the radius
     */
    std::vector<ZActor*> GetActorsInRadius(const SVector3& p_Center, float p_Radius);

    /**
     * @brief Kill all world actors within a radius of a position
     * @note Works on ANY world actor, not just mod-spawned ones
     *
     * @param p_Center World position to search from
     * @param p_Radius Search radius in game units
     * @param p_DamageEvent Type of damage that killed the actor
     * @param p_DeathBehavior How the actor should die (animation type)
     * @return Number of actors killed
     */
    int KillActorsInRadius(const SVector3& p_Center, float p_Radius,
        EDamageEvent p_DamageEvent = EDamageEvent::eDE_UNDEFINED,
        EDeathBehavior p_DeathBehavior = EDeathBehavior::eDB_IMPACT_ANIM);

    /**
     * @brief Kill the closest actor to a position
     *
     * @param p_Position World position to search from
     * @param p_MaxDistance Maximum distance to consider
     * @param p_DamageEvent Type of damage that killed the actor
     * @param p_DeathBehavior How the actor should die (animation type)
     * @return true if an actor was killed
     */
    bool KillClosestActor(const SVector3& p_Position, float p_MaxDistance = 10.0f,
        EDamageEvent p_DamageEvent = EDamageEvent::eDE_UNDEFINED,
        EDeathBehavior p_DeathBehavior = EDeathBehavior::eDB_IMPACT_ANIM);

    bool DisableClosestActor(const SVector3 &p_Position, float p_MaxDistance);

    /// Teleport closest actor far underground (practical disable)
    bool TeleportAwayClosestActor(const SVector3& p_Position, float p_MaxDistance = 10.0f);


private:
    ActorFeatures() = default;
    ~ActorFeatures() = default;

    ActorFeatures(const ActorFeatures&) = delete;
    ActorFeatures& operator=(const ActorFeatures&) = delete;

    // Track spawned actors for cleanup
    std::vector<ZEntityRef> m_SpawnedActors;

    // Track all world actors (populated via OnActorCreated hook)
    std::vector<ZActor*> m_WorldActors;
};
