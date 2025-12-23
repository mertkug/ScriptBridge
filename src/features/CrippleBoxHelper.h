// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\features\CrippleBoxHelper.h
#pragma once

// Math types must be included first as other headers depend on them
#include <Glacier/ZMath.h>

#include <Glacier/ZEntity.h>
#include <Glacier/ZHitman5.h>

class ZHM5CrippleBox;

/**
 * @brief Helper class for managing ZHM5CrippleBox entity
 *
 * This class handles creation, destruction and property application
 * for the CrippleBox entity used for various player cheats.
 */
class CrippleBoxHelper {
public:
    // Singleton access
    static CrippleBoxHelper& Get();

    /**
     * @brief Ensure the CrippleBox entity exists
     * @return true if entity is ready to use
     */
    bool EnsureEntity();

    /**
     * @brief Destroy the CrippleBox entity
     */
    void DestroyEntity();

    /**
     * @brief Check if entity exists
     */
    bool HasEntity() const;

    /**
     * @brief Apply a property to the CrippleBox
     * @param applyFn Function that sets properties on ZHM5CrippleBox
     * @return true if successful
     */
    template<typename Func>
    bool ApplyProperty(Func applyFn);

    /**
     * @brief Get the entity reference
     */
    ZEntityRef& GetEntityRef() { return m_Entity; }

private:
    CrippleBoxHelper() = default;
    ~CrippleBoxHelper() = default;

    CrippleBoxHelper(const CrippleBoxHelper&) = delete;
    CrippleBoxHelper& operator=(const CrippleBoxHelper&) = delete;

    bool CreateEntity();

    ZEntityRef m_Entity;
};

// Template implementation must be in header for lambda support
#include <Logging.h>
#include <IModSDK.h>
#include <Glacier/ZHM5CrippleBox.h>

template<typename Func>
bool CrippleBoxHelper::ApplyProperty(Func applyFn) {
    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman) {
        Logger::Debug("[CrippleBoxHelper] Local player is not alive.");
        return false;
    }

    if (!EnsureEntity()) {
        return false;
    }

    ZHM5CrippleBox* s_CrippleBox = m_Entity.QueryInterface<ZHM5CrippleBox>();

    s_CrippleBox->m_bActivateOnStart = true;
    s_CrippleBox->m_rHitmanCharacter = s_LocalHitman;

    // Apply the specific property
    applyFn(s_CrippleBox);

    s_CrippleBox->Activate(0);

    return true;
}

