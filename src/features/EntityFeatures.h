#pragma once

#include <Glacier/ZMath.h>
#include <Glacier/ZEntity.h>
#include <Glacier/Reflection.h>

#include <vector>
#include <string>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <shared_mutex>

#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>

/**
 * @brief High-level Entity Features API
 *
 * This class provides utilities for finding entities and reading/writing
 * their properties. Based on patterns from the Editor mod.
 *
 * Usage from Lua:
 *   local entities = Game.Entity.FindByType("ZActor")
 *   local health = entity:GetProperty("m_fHealth")
 *   entity:SetProperty("m_fHealth", 100.0)
 */
class EntityFeatures {
public:
    // Singleton access
    static EntityFeatures& Get();

    // -------------------------------------------------------------------------
    // PROPERTY INFO
    // -------------------------------------------------------------------------

    struct PropertyInfo {
        std::string name;
        std::string typeName;
        uint32_t propertyId;
    };

    // -------------------------------------------------------------------------
    // ENTITY FINDING
    // -------------------------------------------------------------------------

    /**
     * @brief Find all entities of a specific type
     * @param typeName The type name to search for (e.g., "ZActor", "ZHitman5")
     * @return Vector of matching entity references
     */
    std::vector<ZEntityRef> FindEntitiesByType(const std::string& typeName);

    /**
     * @brief Find an entity by its hex ID
     * @param entityId The entity ID as hex string (e.g., "00123456789abcdef")
     * @return Optional entity reference, empty if not found
     */
    std::optional<ZEntityRef> FindEntityById(const std::string& entityId);

    /**
     * @brief Get the player entity directly via SDK
     * @return Optional entity reference to the local player
     */
    std::optional<ZEntityRef> GetPlayer();

    // -------------------------------------------------------------------------
    // CACHE MANAGEMENT
    // -------------------------------------------------------------------------

    /**
     * @brief Invalidate the entity cache (call on scene change)
     */
    void InvalidateCache();

    /**
     * @brief Check if cache is valid
     */
    bool IsCacheValid() const { return m_CacheValid; }

    /**
     * @brief Get count of cached entities
     */
    size_t GetCachedEntityCount() const { return m_CachedEntities.size(); }

    // -------------------------------------------------------------------------
    // PROPERTY ACCESS
    // -------------------------------------------------------------------------

    /**
     * @brief Get list of all properties on an entity
     * @param entity The entity to inspect
     * @return Vector of property info structs
     */
    std::vector<PropertyInfo> GetPropertyList(ZEntityRef entity);

    /**
     * @brief Get a property value as a Lua-compatible object
     * @param lua The Lua state view
     * @param entity The entity to read from
     * @param propertyName The property name (e.g., "m_fHealth")
     * @return sol::object containing the value, or nil if not found
     */
    sol::object GetPropertyValue(sol::state_view lua, ZEntityRef entity, const std::string& propertyName);

    /**
     * @brief Set a property value from a Lua object
     * @param entity The entity to modify
     * @param propertyName The property name
     * @param lua The Lua state view
     * @param value The Lua value to set
     * @return true if successful
     */
    bool SetPropertyValue(ZEntityRef entity, const std::string& propertyName, sol::state_view lua, sol::object value);

private:
    EntityFeatures() = default;
    ~EntityFeatures() = default;

    EntityFeatures(const EntityFeatures&) = delete;
    EntityFeatures& operator=(const EntityFeatures&) = delete;

    // -------------------------------------------------------------------------
    // INTERNAL HELPERS
    // -------------------------------------------------------------------------

    /**
     * @brief Find a property by name on an entity
     * @param entity The entity to search
     * @param name The property name
     * @return Pointer to the property, or nullptr if not found
     */
    ZEntityProperty* FindPropertyByName(ZEntityRef entity, const std::string& name);

    /**
     * @brief Get the name of a property (handles both direct and lookup cases)
     * @param property The property to get the name of
     * @return The property name, or empty string if not found
     */
    std::string GetPropertyName(ZEntityProperty* property);

    /**
     * @brief Convert a game value to a Lua object
     * @param lua The Lua state view
     * @param typeName The game type name
     * @param data Pointer to the value data
     * @return sol::object containing the converted value
     */
    sol::object GameValueToLua(sol::state_view lua, const std::string& typeName, void* data);

    /**
     * @brief Convert a Lua value to game memory
     * @param lua The Lua state view
     * @param value The Lua value
     * @param typeName The target game type name
     * @param data Pointer to write the value to
     * @param dataSize Size of the data buffer
     * @return true if conversion succeeded
     */
    bool LuaValueToGame(sol::state_view lua, sol::object value, const std::string& typeName, void* data, size_t dataSize);

    /**
     * @brief Read a property value into allocated memory
     * @param entity The entity to read from
     * @param property The property to read
     * @return Pointer to allocated memory containing the value (caller must free)
     */
    void* ReadPropertyValue(ZEntityRef entity, ZEntityProperty* property);

    /**
     * @brief Write a property value from memory
     * @param entity The entity to write to
     * @param property The property to write
     * @param data Pointer to the value data
     * @return true if successful
     */
    bool WritePropertyValue(ZEntityRef entity, ZEntityProperty* property, void* data);

    /**
     * @brief Rebuild the entity cache if needed
     */
    void RebuildCacheIfNeeded();

    // -------------------------------------------------------------------------
    // CACHE DATA
    // -------------------------------------------------------------------------

    mutable std::shared_mutex m_CacheMutex;
    bool m_CacheValid = false;

    // All cached entities (EntityImpl* -> EntityRef for fast lookup)
    std::unordered_map<ZEntityImpl*, ZEntityRef> m_CachedEntities;

    // Entities indexed by type name for O(1) type queries
    std::unordered_map<std::string, std::vector<ZEntityRef>> m_EntitiesByType;

    // Entity ID to EntityRef for fast ID lookup
    std::unordered_map<uint64_t, ZEntityRef> m_EntitiesById;
};
