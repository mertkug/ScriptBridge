// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\helpers\EntitySpawner.h
#pragma once

#include <Glacier/ZMath.h>
#include <Glacier/ZEntity.h>
#include <Glacier/ZResource.h>
#include <string>

class ZTemplateEntityFactory;

/**
 * @brief Result structure for entity spawning operations
 */
struct EntitySpawnResult {
    bool Success = false;
    ZEntityRef Entity;
    std::string ErrorMessage;

    operator bool() const { return Success; }
};

/**
 * @brief Utility class for spawning entities from resource paths
 * 
 * This helper encapsulates the common pattern of:
 * 1. Checking if scene is loaded
 * 2. Loading the entity factory resource
 * 3. Calling ZEntityManager_NewEntity
 * 4. Validating the spawned entity
 */
class EntitySpawner {
public:
    /**
     * @brief Spawn an entity from a resource path
     * @param resourcePath The resource path (e.g., "[modules:/zhm5cripplebox.class].pc_entitytype")
     * @param logPrefix Optional prefix for log messages (e.g., "[CrippleBoxHelper]")
     * @return EntitySpawnResult containing the spawned entity or error info
     */
    static EntitySpawnResult SpawnFromResource(
        const std::string& resourcePath,
        const std::string& logPrefix = "[EntitySpawner]"
    );

    /**
     * @brief Spawn an entity from a pre-computed resource ID
     * @tparam ResourceId The compile-time resource ID
     * @param outEntity Reference to store the spawned entity
     * @param logPrefix Optional prefix for log messages
     * @return true if entity was spawned successfully
     */
    template<unsigned long long ResourceId>
    static bool SpawnFromResourceId(
        ZEntityRef& outEntity,
        const std::string& logPrefix = "[EntitySpawner]"
    );

    /**
     * @brief Spawn an entity from a runtime resource ID hash
     * @param resourceId The resource ID hash
     * @param outEntity Reference to store the spawned entity
     * @param logPrefix Optional prefix for log messages
     * @return true if entity was spawned successfully
     */
    static bool SpawnFromResourceId(
        unsigned long long resourceId,
        ZEntityRef& outEntity,
        const std::string& logPrefix = "[EntitySpawner]"
    );

    /**
     * @brief Delete an entity using ZEntityManager
     * @param entity The entity to delete
     */
    static void DeleteEntity(ZEntityRef& entity);

    /**
     * @brief Check if the game scene is currently loaded
     * @return true if scene is available for spawning
     */
    static bool IsSceneLoaded();

private:
    EntitySpawner() = delete;  // Static-only class
};

// Template implementation
#include <Logging.h>
#include <Globals.h>
#include <Functions.h>
#include <Glacier/ZModule.h>
#include <Glacier/SExternalReferences.h>

template<unsigned long long ResourceId>
bool EntitySpawner::SpawnFromResourceId(
    ZEntityRef& outEntity,
    const std::string& logPrefix
) {
    return SpawnFromResourceId(ResourceId, outEntity, logPrefix);
}
