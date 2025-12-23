#pragma once

// Math types must be included first as other headers depend on them
#include <Glacier/ZMath.h>

#include <Glacier/ZEntity.h>
#include <Glacier/ZHitman5.h>
#include <vector>
#include <string>

#include "CrippleBoxHelper.h"

/**
 * @brief High-level Player Features API
 *
 * This class provides a clean, safe interface for manipulating the player
 * character in HITMAN 3. It abstracts away the low-level SDK details and
 * provides reliable methods that handle all the edge cases.
 *
 * Usage from Lua:
 *   Game.Player.SetInvincible(true)
 *   Game.Player.Teleport(100, 200, 50)
 *   local pos = Game.Player.GetPosition()
 */
class PlayerFeatures {
public:
    // Singleton access
    static PlayerFeatures& Get();

    // -------------------------------------------------------------------------
    // LIFECYCLE
    // -------------------------------------------------------------------------

    /**
     * @brief Initialize the player features system
     * Called when the scene is loaded
     */
    void Initialize();

    /**
     * @brief Cleanup resources when scene is cleared
     */
    void Shutdown();

    // -------------------------------------------------------------------------
    // PLAYER STATE
    // -------------------------------------------------------------------------

    /**
     * @brief Check if player exists and is valid
     * @return true if player can be manipulated
     */
    bool IsValid() const;

    /**
     * @brief Get the raw player pointer (for advanced usage)
     * @return ZHitman5* or nullptr
     */
    ZHitman5* GetRawPlayer() const;

    // -------------------------------------------------------------------------
    // INVINCIBILITY & INVISIBILITY
    // -------------------------------------------------------------------------

    /**
     * @brief Set player invincibility (no damage)
     * Uses ZAICrippleEntity for invincibility
     * @param enabled true to enable, false to disable
     * @return true if successful
     */
    bool SetInvincible(bool enabled);

    /**
     * @brief Check if player is currently invincible
     */
    bool IsInvincible() const;

    /**
     * @brief Set player invisibility (NPCs can't see)
     * Uses ZAICrippleEntity for invisibility
     * @param enabled true to enable, false to disable
     * @return true if successful
     */
    bool SetInvisible(bool enabled);

    /**
     * @brief Check if player is currently invisible
     */
    bool IsInvisible() const;

    // -------------------------------------------------------------------------
    // INFINITE AMMO
    // -------------------------------------------------------------------------

    /**
     * @brief Set infinite ammo mode
     * Uses ZHM5CrippleBox for infinite ammo
     * @param enabled true to enable, false to disable
     * @return true if successful
     */
    static bool SetInfiniteAmmo(bool enabled);

    /**
     * @brief Check if infinite ammo is currently enabled
     */
    static bool IsInfiniteAmmoEnabled() ;

    /**
     * @brief Disable or enable player movement
     * Uses ZHM5CrippleBox for movement control
     * @param disabled true to disable movement, false to enable
     * @return true if successful
     */
    static bool SetMovementDisabled(bool disabled);

    /**
     * @brief Check if player movement is currently disabled
     */
    static bool IsMovementDisabled() ;

    static bool SetFiberwireKillDisabled(bool disabled);

    /**
     * @brief Check if fiberwire kill is currently disabled
     */
    static bool IsFiberwireKillDisabled() ;

    /**
     * @brief Disable or enable ledge grabs
     * Uses ZHM5CrippleBox for ledge control
     * @param disabled true to disable ledges, false to enable
     * @return true if successful
	 */
    static bool SetLedgesDisabled(bool disabled);

    static bool IsLedgesDisabled();

    // -------------------------------------------------------------------------
    // POSITION & MOVEMENT
    // -------------------------------------------------------------------------

    /**
     * @brief Get player world position
     * @return SVector3 with x, y, z coordinates
     */
    SVector3 GetPosition() const;

    /**
     * @brief Teleport player to a position
     * @param x, y, z World coordinates
     * @return true if successful
     */
    bool SetPosition(float x, float y, float z);
    bool SetPosition(const SVector3& pos);

    /**
     * @brief Get player forward direction vector
     */
    SVector3 GetForward() const;

    /**
     * @brief Get player rotation (euler angles in degrees)
     */
    SVector3 GetRotation() const;

    /**
     * @brief Set player rotation
     * @param yaw Rotation around Z axis (degrees)
     */
    bool SetRotation(float yaw);


    // -------------------------------------------------------------------------
    // OUTFIT
    // -------------------------------------------------------------------------

    /**
     * @brief Get current outfit name
     */
    std::string GetOutfitName() const;

    /**
     * @brief Get outfit character set index
     */
    int GetOutfitCharset() const;

    /**
     * @brief Get outfit variation index
     */
    int GetOutfitVariation() const;

    /**
     * @brief Struct to hold outfit information
     */
    struct OutfitInfo {
        std::string name;
        std::string id; // Resource ID as string
    };

    /**
     * @brief Get a list of all available outfits
     */
    std::vector<OutfitInfo> GetAvailableOutfits() const;

    /**
     * @brief Set the player's outfit by ID
     * @param outfitId The resource ID string of the outfit
     * @return true if successful
     */
    bool SetOutfit(const std::string& outfitId);

private:
    PlayerFeatures() = default;
    ~PlayerFeatures() = default;

    // Delete copy/move
    PlayerFeatures(const PlayerFeatures&) = delete;
    PlayerFeatures& operator=(const PlayerFeatures&) = delete;

    // -------------------------------------------------------------------------
    // INTERNAL HELPERS
    // -------------------------------------------------------------------------

    bool EnsureAICrippleEntity();
    ZSpatialEntity* GetSpatialEntity() const;

    // -------------------------------------------------------------------------
    // STATE
    // -------------------------------------------------------------------------

    ZEntityRef m_AICrippleEntity;
    bool m_IsInvincible = false;
    bool m_IsInvisible = false;


    template <bool ZHM5CrippleBox::*Member>
    static bool ToggleCrippleBoxFeature(
        CrippleBoxFeature feature,
        bool disabled,
        const char* logName
    );
};

#include "PlayerFeatures.inl"