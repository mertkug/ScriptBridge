// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\features\CrippleBoxHelper.h
#pragma once

// Math types must be included first as other headers depend on them
#include <Glacier/ZMath.h>

#include <Glacier/ZEntity.h>
#include <Glacier/ZHitman5.h>
#include <cstdint>

class ZHM5CrippleBox;

/**
 * @brief Enum for tracking which CrippleBox features are active
 */
enum class CrippleBoxFeature : uint32_t {
    None            = 0,
    InfiniteAmmo    = 1 << 0,
    MovementDisabled = 1 << 1,
    FiberwireKillDisabled = 1 << 2,
    LedgesDisabled = 1 << 3,
    // Add more features here as needed:
    // SomeFeature   = 1 << 3,
    // AnotherFeature = 1 << 4,
};

// Bitwise operators for CrippleBoxFeature
inline CrippleBoxFeature operator|(CrippleBoxFeature a, CrippleBoxFeature b) {
    return static_cast<CrippleBoxFeature>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

inline CrippleBoxFeature operator&(CrippleBoxFeature a, CrippleBoxFeature b) {
    return static_cast<CrippleBoxFeature>(static_cast<uint32_t>(a) & static_cast<uint32_t>(b));
}

inline CrippleBoxFeature operator~(CrippleBoxFeature a) {
    return static_cast<CrippleBoxFeature>(~static_cast<uint32_t>(a));
}

inline CrippleBoxFeature& operator|=(CrippleBoxFeature& a, CrippleBoxFeature b) {
    return a = a | b;
}

inline CrippleBoxFeature& operator&=(CrippleBoxFeature& a, CrippleBoxFeature b) {
    return a = a & b;
}

/**
 * @brief Helper class for managing ZHM5CrippleBox entity
 *
 * This class handles creation, destruction and property application
 * for the CrippleBox entity used for various player cheats.
 * It also tracks active features and only destroys the entity when
 * no features are active.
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
     * @brief Destroy the CrippleBox entity and reset all features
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

    // -------------------------------------------------------------------------
    // FEATURE TRACKING
    // -------------------------------------------------------------------------

    /**
     * @brief Enable a feature flag
     */
    void EnableFeature(CrippleBoxFeature feature);

    /**
     * @brief Disable a feature flag
     * If no features remain active, the entity is destroyed
     */
    void DisableFeature(CrippleBoxFeature feature);

    /**
     * @brief Check if a specific feature is enabled
     */
    bool IsFeatureEnabled(CrippleBoxFeature feature) const;

    /**
     * @brief Check if any features are active
     */
    bool HasActiveFeatures() const;

    /**
     * @brief Destroy entity only if no features are active
     * @return true if entity was destroyed, false if features still active
     */
    bool TryDestroyEntity();

private:
    CrippleBoxHelper() = default;
    ~CrippleBoxHelper() = default;

    CrippleBoxHelper(const CrippleBoxHelper&) = delete;
    CrippleBoxHelper& operator=(const CrippleBoxHelper&) = delete;

    bool CreateEntity();

    ZEntityRef m_Entity;
    CrippleBoxFeature m_ActiveFeatures = CrippleBoxFeature::None;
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
