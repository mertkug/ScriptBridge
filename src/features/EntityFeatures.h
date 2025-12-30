#pragma once

#include <Glacier/ZMath.h>
#include <Glacier/ZEntity.h>
#include <Glacier/Reflection.h>

#include <vector>
#include <string>
#include <optional>
#include <unordered_map>
#include <shared_mutex>

#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>

class EntityFeatures {
public:
    static EntityFeatures& Get();

    struct PropertyInfo {
        std::string name;
        std::string typeName;
        uint32_t propertyId;
    };

    // Entity finding
    std::vector<ZEntityRef> FindEntitiesByType(const std::string& typeName);
    std::optional<ZEntityRef> FindEntityById(const std::string& entityId);
    std::optional<ZEntityRef> GetPlayer();

    // Cache management
    void InvalidateCache();
    bool IsCacheValid() const { return m_CacheValid; }
    size_t GetCachedEntityCount() const { return m_CachedEntities.size(); }

    // Property access
    std::vector<PropertyInfo> GetPropertyList(ZEntityRef entity);
    sol::object GetPropertyValue(sol::state_view lua, ZEntityRef entity, const std::string& propertyName);
    bool SetPropertyValue(ZEntityRef entity, const std::string& propertyName, sol::state_view lua, sol::object value);

private:
    EntityFeatures() = default;
    ~EntityFeatures() = default;
    EntityFeatures(const EntityFeatures&) = delete;
    EntityFeatures& operator=(const EntityFeatures&) = delete;

    ZEntityProperty* FindPropertyByName(ZEntityRef entity, const std::string& name);
    std::string GetPropertyName(ZEntityProperty* property);
    sol::object GameValueToLua(sol::state_view lua, const std::string& typeName, void* data);
    bool LuaValueToGame(sol::state_view lua, sol::object value, const std::string& typeName, void* data, size_t dataSize);
    void* ReadPropertyValue(ZEntityRef entity, ZEntityProperty* property);
    bool WritePropertyValue(ZEntityRef entity, ZEntityProperty* property, void* data);
    void RebuildCacheIfNeeded();

    mutable std::shared_mutex m_CacheMutex;
    bool m_CacheValid = false;
    std::unordered_map<ZEntityImpl*, ZEntityRef> m_CachedEntities;
    std::unordered_map<std::string, std::vector<ZEntityRef>> m_EntitiesByType;
    std::unordered_map<uint64_t, ZEntityRef> m_EntitiesById;
};
