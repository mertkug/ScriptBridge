#include "LuaBinder.h"

#include <format>

#include <Glacier/ZMath.h>
#include <Glacier/ZEntity.h>
#include <Glacier/ZSpatialEntity.h>
#include <Logging.h>

#include "../features/EntityFeatures.h"

// =============================================================================
// LUA ENTITY WRAPPER
// =============================================================================

struct LuaEntityWrapper {
    ZEntityRef m_Ref;

    LuaEntityWrapper() = default;
    explicit LuaEntityWrapper(ZEntityRef ref) : m_Ref(ref) {}

    bool IsValid() const {
        return m_Ref.m_pEntity != nullptr && m_Ref.GetEntity() != nullptr;
    }

    std::string GetTypeName() const {
        if (!IsValid()) return "";

        const auto entity = m_Ref.GetEntity();
        if (!entity) return "";

        const auto entityType = entity->GetType();
        if (!entityType || !entityType->m_pInterfaces || entityType->m_pInterfaces->size() == 0) {
            return "";
        }

        const auto& iface = (*entityType->m_pInterfaces)[0];
        if (iface.m_pTypeId && iface.m_pTypeId->typeInfo() && iface.m_pTypeId->typeInfo()->m_pTypeName) {
            return iface.m_pTypeId->typeInfo()->m_pTypeName;
        }

        return "";
    }

    std::string GetId() const {
        if (!IsValid()) return "0";

        const auto entity = m_Ref.GetEntity();
        if (!entity) return "0";

        const auto entityType = entity->GetType();
        if (!entityType) return "0";

        // Return as hex string like Editor mod does
        return std::format("{:016x}", entityType->m_nEntityId);
    }

    std::optional<SVector3> GetPosition() const {
        if (!IsValid()) return std::nullopt;

        ZSpatialEntity* spatial = m_Ref.QueryInterface<ZSpatialEntity>();
        if (!spatial) return std::nullopt;

        SMatrix worldMatrix = spatial->GetWorldMatrix();
        return SVector3{worldMatrix.Trans.x, worldMatrix.Trans.y, worldMatrix.Trans.z};
    }

    bool SetPosition(const SVector3& pos) {
        if (!IsValid()) return false;

        ZSpatialEntity* spatial = m_Ref.QueryInterface<ZSpatialEntity>();
        if (!spatial) return false;

        SMatrix worldMatrix = spatial->GetWorldMatrix();
        worldMatrix.Trans.x = pos.x;
        worldMatrix.Trans.y = pos.y;
        worldMatrix.Trans.z = pos.z;
        spatial->SetWorldMatrix(worldMatrix);
        return true;
    }

    sol::object GetProperty(sol::this_state s, const std::string& propertyName) {
        sol::state_view lua(s);
        return EntityFeatures::Get().GetPropertyValue(lua, m_Ref, propertyName);
    }

    bool SetProperty(sol::this_state s, const std::string& propertyName, sol::object value) {
        sol::state_view lua(s);
        return EntityFeatures::Get().SetPropertyValue(m_Ref, propertyName, lua, value);
    }

    sol::table GetProperties(sol::this_state s) {
        sol::state_view lua(s);
        sol::table result = lua.create_table();

        auto properties = EntityFeatures::Get().GetPropertyList(m_Ref);
        for (size_t i = 0; i < properties.size(); ++i) {
            sol::table propInfo = lua.create_table();
            propInfo["name"] = properties[i].name;
            propInfo["type"] = properties[i].typeName;
            propInfo["id"] = properties[i].propertyId;
            result[i + 1] = propInfo;
        }

        return result;
    }

    // Get all interfaces this entity implements
    sol::table GetInterfaces(sol::this_state s) {
        sol::state_view lua(s);
        sol::table result = lua.create_table();

        if (!IsValid()) return result;

        const auto entity = m_Ref.GetEntity();
        if (!entity) return result;

        const auto entityType = entity->GetType();
        if (!entityType || !entityType->m_pInterfaces) return result;

        for (size_t i = 0; i < entityType->m_pInterfaces->size(); ++i) {
            const auto& iface = (*entityType->m_pInterfaces)[i];
            if (iface.m_pTypeId && iface.m_pTypeId->typeInfo() && iface.m_pTypeId->typeInfo()->m_pTypeName) {
                result[i + 1] = std::string(iface.m_pTypeId->typeInfo()->m_pTypeName);
            }
        }

        return result;
    }

    // Check if entity has a specific interface
    bool HasInterface(const std::string& interfaceName) const {
        if (!IsValid()) return false;

        const auto entity = m_Ref.GetEntity();
        if (!entity) return false;

        const auto entityType = entity->GetType();
        if (!entityType || !entityType->m_pInterfaces) return false;

        for (size_t i = 0; i < entityType->m_pInterfaces->size(); ++i) {
            const auto& iface = (*entityType->m_pInterfaces)[i];
            if (iface.m_pTypeId && iface.m_pTypeId->typeInfo()) {
                const char* typeName = iface.m_pTypeId->typeInfo()->m_pTypeName;
                if (typeName && interfaceName == typeName) {
                    return true;
                }
            }
        }
        return false;
    }
};

// =============================================================================
// BIND ENTITY MODULE
// =============================================================================

void BindEntityModule(sol::table& game_ns) {
    sol::state_view lua = game_ns.lua_state();
    sol::table entity_ns = game_ns.create_named("Entity");

    // Register the Entity usertype
    lua.new_usertype<LuaEntityWrapper>("Entity",
        sol::constructors<>(),

        // Validity check
        "IsValid", &LuaEntityWrapper::IsValid,

        // Entity info
        "GetTypeName", &LuaEntityWrapper::GetTypeName,
        "GetId", &LuaEntityWrapper::GetId,
        "GetInterfaces", &LuaEntityWrapper::GetInterfaces,
        "HasInterface", &LuaEntityWrapper::HasInterface,

        // Spatial (position)
        "GetPosition", &LuaEntityWrapper::GetPosition,
        "SetPosition", &LuaEntityWrapper::SetPosition,

        // Property access
        "GetProperty", &LuaEntityWrapper::GetProperty,
        "SetProperty", &LuaEntityWrapper::SetProperty,
        "GetProperties", &LuaEntityWrapper::GetProperties
    );

    // FindByType - Find all entities of a specific type
    entity_ns.set_function("FindByType", [](sol::this_state s, const std::string& typeName) -> sol::table {
        sol::state_view lua(s);
        sol::table result = lua.create_table();

        auto entities = EntityFeatures::Get().FindEntitiesByType(typeName);
        for (size_t i = 0; i < entities.size(); ++i) {
            result[i + 1] = LuaEntityWrapper(entities[i]);
        }

        return result;
    });

    // FindById - Find entity by hex ID
    entity_ns.set_function("FindById", [](sol::this_state s, const std::string& entityId) -> std::optional<LuaEntityWrapper> {
        auto entity = EntityFeatures::Get().FindEntityById(entityId);
        if (!entity.has_value()) {
            return std::nullopt;
        }
        return LuaEntityWrapper(entity.value());
    });

    // GetPlayer - Get the local player entity (fast, uses SDK directly)
    entity_ns.set_function("GetPlayer", [](sol::this_state s) -> std::optional<LuaEntityWrapper> {
        auto player = EntityFeatures::Get().GetPlayer();
        if (!player.has_value()) {
            return std::nullopt;
        }
        return LuaEntityWrapper(player.value());
    });

    // Cache management functions
    entity_ns.set_function("InvalidateCache", []() {
        EntityFeatures::Get().InvalidateCache();
    });

    entity_ns.set_function("GetCacheInfo", [](sol::this_state s) -> sol::table {
        sol::state_view lua(s);
        sol::table info = lua.create_table();
        info["valid"] = EntityFeatures::Get().IsCacheValid();
        info["entityCount"] = EntityFeatures::Get().GetCachedEntityCount();
        return info;
    });

    Logger::Info("[BindEntity] Entity module bound successfully");
}
