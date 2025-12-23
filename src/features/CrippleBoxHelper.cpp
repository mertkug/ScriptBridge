// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\features\CrippleBoxHelper.cpp
#include "CrippleBoxHelper.h"

// Math types must be included first
#include <Glacier/ZMath.h>

#include <Logging.h>
#include <Globals.h>
#include <Functions.h>
#include <IModSDK.h>

#include <Glacier/ZModule.h>
#include <Glacier/ZResource.h>
#include <Glacier/SExternalReferences.h>
#include <Glacier/ZHM5CrippleBox.h>

// =============================================================================
// SINGLETON
// =============================================================================

CrippleBoxHelper& CrippleBoxHelper::Get() {
    static CrippleBoxHelper instance;
    return instance;
}

// =============================================================================
// ENTITY MANAGEMENT
// =============================================================================

bool CrippleBoxHelper::HasEntity() const {
    return m_Entity.m_pEntity != nullptr;
}

bool CrippleBoxHelper::EnsureEntity() {
    if (HasEntity()) {
        return true;
    }
    return CreateEntity();
}

void CrippleBoxHelper::DestroyEntity() {
    if (m_Entity.m_pEntity) {
        Functions::ZEntityManager_DeleteEntity->Call(
            Globals::EntityManager,
            m_Entity,
            {}
        );
        m_Entity = {};
    }
    m_ActiveFeatures = CrippleBoxFeature::None;
}

bool CrippleBoxHelper::TryDestroyEntity() {
    if (!HasActiveFeatures()) {
        DestroyEntity();
        return true;
    }
    return false;
}

bool CrippleBoxHelper::CreateEntity() {
    const auto s_Scene = Globals::Hitman5Module->m_pEntitySceneContext->m_pScene;

    if (!s_Scene) {
        Logger::Debug("[CrippleBoxHelper] Scene not loaded.");
        return false;
    }

    constexpr auto s_CrippleBoxFactoryId = ResId<"[modules:/zhm5cripplebox.class].pc_entitytype">;

    TResourcePtr<ZTemplateEntityFactory> s_CrippleBoxFactory;
    Globals::ResourceManager->GetResourcePtr(s_CrippleBoxFactory, s_CrippleBoxFactoryId, 0);

    if (!s_CrippleBoxFactory) {
        Logger::Debug("[CrippleBoxHelper] Resource is not loaded.");
        return false;
    }

    SExternalReferences s_ExternalRefs;

    Functions::ZEntityManager_NewEntity->Call(
        Globals::EntityManager,
        m_Entity,
        "",
        s_CrippleBoxFactory,
        s_Scene.m_ref,
        s_ExternalRefs,
        -1
    );

    if (!m_Entity) {
        Logger::Debug("[CrippleBoxHelper] Failed to spawn entity.");
        return false;
    }

    Logger::Debug("[CrippleBoxHelper] CrippleBox entity created successfully.");
    return true;
}

// =============================================================================
// FEATURE TRACKING
// =============================================================================

void CrippleBoxHelper::EnableFeature(CrippleBoxFeature feature) {
    m_ActiveFeatures |= feature;
}

void CrippleBoxHelper::DisableFeature(CrippleBoxFeature feature) {
    m_ActiveFeatures &= ~feature;
}

bool CrippleBoxHelper::IsFeatureEnabled(CrippleBoxFeature feature) const {
    return (m_ActiveFeatures & feature) != CrippleBoxFeature::None;
}

bool CrippleBoxHelper::HasActiveFeatures() const {
    return m_ActiveFeatures != CrippleBoxFeature::None;
}
