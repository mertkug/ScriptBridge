// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\helpers\CrippleBoxHelper.cpp
#include "CrippleBoxHelper.h"
#include "EntitySpawner.h"

// Math types must be included first
#include <Glacier/ZMath.h>

#include <Logging.h>
#include <Globals.h>
#include <Functions.h>
#include <IModSDK.h>

#include <Glacier/ZModule.h>
#include <Glacier/ZResource.h>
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
    constexpr auto s_CrippleBoxFactoryId = ResId<"[modules:/zhm5cripplebox.class].pc_entitytype">;
    
    return EntitySpawner::SpawnFromResourceId<s_CrippleBoxFactoryId>(
        m_Entity,
        "[CrippleBoxHelper]"
    );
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
