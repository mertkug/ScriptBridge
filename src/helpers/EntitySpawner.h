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
     * @brief Spawn an entity from a ZRuntimeResourceID
     * @param resourceId The resource ID (from ResId<> or similar)
     * @param outEntity Reference to store the spawned entity
     * @param logPrefix Optional prefix for log messages
     * @return true if entity was spawned successfully
     */
    static ZEntityRef SpawnFromResourceId(
        const ZRuntimeResourceID& resourceId,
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
