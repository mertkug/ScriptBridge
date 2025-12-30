#include "LuaBinder.h"

#include <format>

#include <Glacier/ZMath.h>
#include <Glacier/ZEntity.h>
#include <Glacier/ZSpatialEntity.h>
#include <Logging.h>

#include "../features/EntityFeatures.h"

// Helper to get Lua type name
static const char* GetLuaTypeName(const sol::object& obj) {
    switch (obj.get_type()) {
        case sol::type::nil: return "nil";
        case sol::type::boolean: return "boolean";
        case sol::type::number: return "number";
        case sol::type::string: return "string";
        case sol::type::table: return "table";
        case sol::type::function: return "function";
        case sol::type::userdata: return "userdata";
        default: return "unknown";
    }
}

struct LuaEntityWrapper {
    ZEntityRef m_Ref;

    LuaEntityWrapper() = default;
    explicit LuaEntityWrapper(ZEntityRef ref) : m_Ref(ref) {}

    bool IsValid() const {
        return m_Ref.m_pEntity != nullptr && m_Ref.GetEntity() != nullptr;
    }

    std::string GetTypeName(sol::this_state s) const {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:GetTypeName() - entity is invalid (destroyed or never existed)");
        }

        const auto entity = m_Ref.GetEntity();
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

    std::string GetId(sol::this_state s) const {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:GetId() - entity is invalid (destroyed or never existed)");
        }

        const auto entity = m_Ref.GetEntity();
        const auto entityType = entity->GetType();
        if (!entityType) return "0";

        return std::format("{:016x}", entityType->m_nEntityId);
    }

    std::optional<SVector3> GetPosition(sol::this_state s) const {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:GetPosition() - entity is invalid (destroyed or never existed)");
        }

        ZSpatialEntity* spatial = m_Ref.QueryInterface<ZSpatialEntity>();
        if (!spatial) return std::nullopt;

        SMatrix worldMatrix = spatial->GetWorldMatrix();
        return SVector3{worldMatrix.Trans.x, worldMatrix.Trans.y, worldMatrix.Trans.z};
    }

    bool SetPosition(sol::this_state s, const SVector3& pos) {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:SetPosition() - entity is invalid (destroyed or never existed)");
        }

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
        if (!IsValid()) {
            luaL_error(s.L, "Entity:GetProperty() - entity is invalid (destroyed or never existed)");
        }
        sol::state_view lua(s);
        return EntityFeatures::Get().GetPropertyValue(lua, m_Ref, propertyName);
    }

    bool SetProperty(sol::this_state s, const std::string& propertyName, sol::object value) {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:SetProperty() - entity is invalid (destroyed or never existed)");
        }
        sol::state_view lua(s);
        return EntityFeatures::Get().SetPropertyValue(m_Ref, propertyName, lua, value);
    }

    sol::table GetProperties(sol::this_state s) {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:GetProperties() - entity is invalid (destroyed or never existed)");
        }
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

    sol::table GetInterfaces(sol::this_state s) {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:GetInterfaces() - entity is invalid (destroyed or never existed)");
        }
        sol::state_view lua(s);
        sol::table result = lua.create_table();

        const auto entity = m_Ref.GetEntity();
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

    bool HasInterface(sol::this_state s, const std::string& interfaceName) const {
        if (!IsValid()) {
            luaL_error(s.L, "Entity:HasInterface() - entity is invalid (destroyed or never existed)");
        }

        const auto entity = m_Ref.GetEntity();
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

void BindEntityModule(sol::table& game_ns) {
    sol::state_view lua = game_ns.lua_state();
    sol::table entity_ns = game_ns.create_named("Entity");

    lua.new_usertype<LuaEntityWrapper>("Entity",
        sol::constructors<>(),
        "IsValid", &LuaEntityWrapper::IsValid,
        "GetTypeName", &LuaEntityWrapper::GetTypeName,
        "GetId", &LuaEntityWrapper::GetId,
        "GetInterfaces", &LuaEntityWrapper::GetInterfaces,
        "HasInterface", &LuaEntityWrapper::HasInterface,
        "GetPosition", &LuaEntityWrapper::GetPosition,
        "SetPosition", &LuaEntityWrapper::SetPosition,
        "GetProperty", &LuaEntityWrapper::GetProperty,
        "SetProperty", &LuaEntityWrapper::SetProperty,
        "GetProperties", &LuaEntityWrapper::GetProperties
    );

    // FindByType with type validation
    entity_ns.set_function("FindByType", [](sol::this_state s, sol::object arg) -> sol::table {
        if (!arg.is<std::string>()) {
            luaL_error(s.L, "Game.Entity.FindByType(typeName): expected string, got %s", GetLuaTypeName(arg));
        }
        std::string typeName = arg.as<std::string>();
        if (typeName.empty()) {
            luaL_error(s.L, "Game.Entity.FindByType(typeName): typeName cannot be empty");
        }

        sol::state_view lua(s);
        sol::table result = lua.create_table();
        auto entities = EntityFeatures::Get().FindEntitiesByType(typeName);
        for (size_t i = 0; i < entities.size(); ++i) {
            result[i + 1] = LuaEntityWrapper(entities[i]);
        }
        return result;
    });

    // FindById with type validation
    entity_ns.set_function("FindById", [](sol::this_state s, sol::object arg) -> std::optional<LuaEntityWrapper> {
        if (!arg.is<std::string>()) {
            luaL_error(s.L, "Game.Entity.FindById(entityId): expected string, got %s", GetLuaTypeName(arg));
        }
        std::string entityId = arg.as<std::string>();

        auto entity = EntityFeatures::Get().FindEntityById(entityId);
        if (!entity.has_value()) return std::nullopt;
        return LuaEntityWrapper(entity.value());
    });

    entity_ns.set_function("GetPlayer", [](sol::this_state s) -> std::optional<LuaEntityWrapper> {
        auto player = EntityFeatures::Get().GetPlayer();
        if (!player.has_value()) return std::nullopt;
        return LuaEntityWrapper(player.value());
    });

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

    Logger::Info("[BindEntity] Entity module bound");
}
