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
    return Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;
}

// =============================================================================
// ENTITY SPAWNING
// =============================================================================

ZEntityRef EntitySpawner::SpawnFromResourceId(
    const ZRuntimeResourceID& resourceId,
    ZEntityRef& outEntity,
    const std::string& logPrefix
) {
    // Check scene
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;
    if (!s_Scene) {
        Logger::Debug("{} Scene not loaded.", logPrefix);
        return ZEntityRef{};
    }

    TResourcePtr<ZTemplateEntityFactory> factory;
    Globals::ResourceManager->GetResourcePtr(factory, resourceId, 0);

    if (!factory) {
        Logger::Debug("{} Resource is not loaded.", logPrefix);
        return ZEntityRef{};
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
        return ZEntityRef{};
    }

    Logger::Debug("{} Entity created successfully.", logPrefix);
    return outEntity;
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
