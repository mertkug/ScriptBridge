// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\helpers\EntitySpawner.cpp
#include "EntitySpawner.h"

#include <Glacier/ZMath.h>

#include <Logging.h>
#include <Globals.h>
#include <Functions.h>

#include <Glacier/ZModule.h>
#include <Glacier/ZResource.h>
#include <Glacier/SExternalReferences.h>

// =============================================================================
// SCENE VALIDATION
// =============================================================================

bool EntitySpawner::IsSceneLoaded() {
    if (!Globals::Hitman5Module) {
        return false;
    }
    if (!Globals::Hitman5Module->m_pEntitySceneContext) {
        return false;
    }
    return Globals::Hitman5Module->m_pEntitySceneContext->m_pScene.m_pEntity != nullptr;
}

// =============================================================================
// ENTITY SPAWNING
// =============================================================================

EntitySpawnResult EntitySpawner::SpawnFromResource(
    const std::string& resourcePath,
    const std::string& logPrefix
) {
    EntitySpawnResult result;

    // Check scene
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;
    if (!s_Scene) {
        result.ErrorMessage = "Scene not loaded";
        Logger::Debug("{} {}", logPrefix, result.ErrorMessage);
        return result;
    }

    // Compute resource ID at runtime from string
    // Note: For compile-time IDs, use the template version
    ZRuntimeResourceID resourceId;
    ZRuntimeResourceID::Create(resourceId, resourcePath.c_str());

    TResourcePtr<ZTemplateEntityFactory> factory;
    Globals::ResourceManager->GetResourcePtr(factory, resourceId, 0);

    if (!factory) {
        result.ErrorMessage = "Resource is not loaded: " + resourcePath;
        Logger::Debug("{} {}", logPrefix, result.ErrorMessage);
        return result;
    }

    SExternalReferences externalRefs;

    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager,
        result.Entity,
        "",
        factory,
        s_Scene.m_ref,
        externalRefs,
        -1
    );

    if (!result.Entity) {
        result.ErrorMessage = "Failed to spawn entity";
        Logger::Debug("{} {}", logPrefix, result.ErrorMessage);
        return result;
    }

    result.Success = true;
    Logger::Debug("{} Entity created successfully.", logPrefix);
    return result;
}

bool EntitySpawner::SpawnFromResourceId(
    unsigned long long resourceId,
    ZEntityRef& outEntity,
    const std::string& logPrefix
) {
    // Check scene
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;
    if (!s_Scene) {
        Logger::Debug("{} Scene not loaded.", logPrefix);
        return false;
    }

    TResourcePtr<ZTemplateEntityFactory> factory;
    Globals::ResourceManager->GetResourcePtr(factory, ZRuntimeResourceID(resourceId), 0);

    if (!factory) {
        Logger::Debug("{} Resource is not loaded.", logPrefix);
        return false;
    }

    SExternalReferences externalRefs;

    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager,
        outEntity,
        "",
        factory,
        s_Scene.m_ref,
        externalRefs,
        -1
    );

    if (!outEntity) {
        Logger::Debug("{} Failed to spawn entity.", logPrefix);
        return false;
    }

    Logger::Debug("{} Entity created successfully.", logPrefix);
    return true;
}

// =============================================================================
// ENTITY DELETION
// =============================================================================

void EntitySpawner::DeleteEntity(ZEntityRef& entity) {
    if (entity.m_pEntity) {
        Functions::ZEntityManager_DeleteEntity->Call(
            Globals::EntityManager,
            entity,
            {}
        );
        entity = {};
    }
}
