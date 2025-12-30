#include "LuaBinder.h"

#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>
#include <Glacier/ZEntity.h>
#include <Glacier/ZActor.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZContentKitManager.h>
#include <Glacier/Hash.h>
#include <Globals.h>
#include <Logging.h>
#include <IModSDK.h>
#include <cmath>

#include "../features/ActorFeatures.h"
#include "../helpers/OutfitHelper.h"

static const char* GetActorLuaTypeName(const sol::object& obj) {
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

struct LuaActorWrapper {
    ZEntityRef m_EntityRef;
    std::string m_Name;

    LuaActorWrapper() = default;
    LuaActorWrapper(ZEntityRef ref, const std::string& name) : m_EntityRef(ref), m_Name(name) {}

    bool IsValid() const { return m_EntityRef.m_pEntity != nullptr; }
    std::string GetName() const { return m_Name; }

    SVector3 GetPosition(sol::this_state s) const {
        if (!IsValid()) {
            luaL_error(s.L, "Actor:GetPosition() - actor is invalid (destroyed or never spawned)");
        }
        ZSpatialEntity* spatial = m_EntityRef.QueryInterface<ZSpatialEntity>();
        if (!spatial) return SVector3{0, 0, 0};
        SMatrix m = spatial->GetWorldMatrix();
        return SVector3{m.Trans.x, m.Trans.y, m.Trans.z};
    }

    bool SetPosition(sol::this_state s, const SVector3& pos) {
        if (!IsValid()) {
            luaL_error(s.L, "Actor:SetPosition() - actor is invalid (destroyed or never spawned)");
        }
        ZSpatialEntity* spatial = m_EntityRef.QueryInterface<ZSpatialEntity>();
        if (!spatial) return false;
        SMatrix m = spatial->GetWorldMatrix();
        m.Trans.x = pos.x;
        m.Trans.y = pos.y;
        m.Trans.z = pos.z;
        spatial->SetWorldMatrix(m);
        return true;
    }

    void Kill(sol::this_state s) {
        if (!IsValid()) {
            luaL_error(s.L, "Actor:Kill() - actor is invalid (already dead or never spawned)");
        }
        ActorFeatures::Get().KillActor(m_EntityRef);
        m_EntityRef = {};
    }
};

void BindActorsModule(sol::table& game_ns) {
    sol::state_view lua = game_ns.lua_state();
    sol::table actors_ns = game_ns.create_named("Actors");

    // Vector3 usertype
    lua.new_usertype<SVector3>("Vector3",
        sol::constructors<SVector3(), SVector3(float, float, float)>(),
        "x", &SVector3::x,
        "y", &SVector3::y,
        "z", &SVector3::z,
        "ToString", [](const SVector3& v) {
            return std::format("Vector3({:.2f}, {:.2f}, {:.2f})", v.x, v.y, v.z);
        },
        sol::meta_function::addition, [](const SVector3& a, const SVector3& b) {
            return SVector3{a.x + b.x, a.y + b.y, a.z + b.z};
        },
        sol::meta_function::subtraction, [](const SVector3& a, const SVector3& b) {
            return SVector3{a.x - b.x, a.y - b.y, a.z - b.z};
        },
        sol::meta_function::multiplication, [](const SVector3& v, float s) {
            return SVector3{v.x * s, v.y * s, v.z * s};
        },
        "Length", [](const SVector3& v) {
            return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        },
        "Normalize", [](const SVector3& v) {
            float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            if (len > 0.0001f) return SVector3{v.x / len, v.y / len, v.z / len};
            return SVector3{0, 0, 0};
        },
        "Dot", [](const SVector3& a, const SVector3& b) {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        },
        "Cross", [](const SVector3& a, const SVector3& b) {
            return SVector3{
                a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x
            };
        },
        "Distance", [](const SVector3& a, const SVector3& b) {
            float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
            return std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    );

    // Actor usertype
    lua.new_usertype<LuaActorWrapper>("Actor",
        sol::constructors<>(),
        "IsValid", &LuaActorWrapper::IsValid,
        "GetName", &LuaActorWrapper::GetName,
        "GetPosition", &LuaActorWrapper::GetPosition,
        "SetPosition", &LuaActorWrapper::SetPosition,
        "Kill", &LuaActorWrapper::Kill
    );

    // Utility
    actors_ns.set_function("Hash", [](const std::string& str) -> int32_t {
        return static_cast<int32_t>(Hash::Crc32(str.c_str(), str.size()));
    });

    // Spawn with type validation
    actors_ns.set_function("Spawn", [](sol::this_state s, sol::object nameArg, sol::object outfitArg) -> std::optional<LuaActorWrapper> {
        if (!nameArg.is<std::string>()) {
            luaL_error(s.L, "Game.Actors.Spawn(name, outfitName): 'name' expected string, got %s", GetActorLuaTypeName(nameArg));
        }
        if (!outfitArg.is<std::string>()) {
            luaL_error(s.L, "Game.Actors.Spawn(name, outfitName): 'outfitName' expected string, got %s", GetActorLuaTypeName(outfitArg));
        }

        std::string name = nameArg.as<std::string>();
        std::string outfitName = outfitArg.as<std::string>();

        ZRepositoryID repoId("");
        TEntityRef<ZGlobalOutfitKit> outfitKit;
        if (!OutfitHelper::FindByName(outfitName, repoId, outfitKit)) {
            luaL_error(s.L, "Game.Actors.Spawn: outfit '%s' not found. Use Game.Actors.GetAvailableOutfits()", outfitName.c_str());
        }

        ZEntityRef entity = ActorFeatures::Get().SpawnActor(name, repoId, outfitKit, 0, "Actor", 0);
        if (!entity.m_pEntity) return std::nullopt;

        Logger::Info("[BindActors] Spawned '{}'", name);
        return LuaActorWrapper(entity, name);
    });

    actors_ns.set_function("SpawnAt", [](sol::this_state s, sol::object nameArg, sol::object outfitArg, sol::object posArg) -> std::optional<LuaActorWrapper> {
        if (!nameArg.is<std::string>()) {
            luaL_error(s.L, "Game.Actors.SpawnAt(name, outfit, pos): 'name' expected string, got %s", GetActorLuaTypeName(nameArg));
        }
        if (!outfitArg.is<std::string>()) {
            luaL_error(s.L, "Game.Actors.SpawnAt(name, outfit, pos): 'outfit' expected string, got %s", GetActorLuaTypeName(outfitArg));
        }
        if (!posArg.is<SVector3>()) {
            luaL_error(s.L, "Game.Actors.SpawnAt(name, outfit, pos): 'pos' expected Vector3, got %s", GetActorLuaTypeName(posArg));
        }

        std::string name = nameArg.as<std::string>();
        std::string outfitName = outfitArg.as<std::string>();
        SVector3 position = posArg.as<SVector3>();

        ZRepositoryID repoId("");
        TEntityRef<ZGlobalOutfitKit> outfitKit;
        if (!OutfitHelper::FindByName(outfitName, repoId, outfitKit)) {
            luaL_error(s.L, "Game.Actors.SpawnAt: outfit '%s' not found", outfitName.c_str());
        }

        SMatrix worldMatrix;
        worldMatrix.Trans = {position.x, position.y, position.z, 1.0f};
        worldMatrix.XAxis = {1, 0, 0, 0};
        worldMatrix.YAxis = {0, 1, 0, 0};
        worldMatrix.ZAxis = {0, 0, 1, 0};

        ZEntityRef entity = ActorFeatures::Get().SpawnActorAt(name, repoId, outfitKit, 0, "Actor", 0, worldMatrix);
        if (!entity.m_pEntity) return std::nullopt;

        Logger::Info("[BindActors] Spawned '{}' at ({:.1f}, {:.1f}, {:.1f})", name, position.x, position.y, position.z);
        return LuaActorWrapper(entity, name);
    });

    // Discovery & management
    actors_ns.set_function("GetAvailableOutfits", [](sol::this_state s) -> sol::table {
        sol::state_view lua2(s);
        sol::table result = lua2.create_table();

        auto outfits = OutfitHelper::GetAllOutfits();
        int index = 1;
        for (const auto& info : outfits) {
            sol::table outfit = lua2.create_table();
            outfit["name"] = info.name;
            outfit["id"] = info.id;
            result[index++] = outfit;
        }
        return result;
    });

    actors_ns.set_function("GetSpawnedActors", [](sol::this_state s) -> sol::table {
        sol::state_view lua2(s);
        sol::table result = lua2.create_table();

        const auto& spawned = ActorFeatures::Get().GetSpawnedActors();
        int index = 1;
        for (const auto& entityRef : spawned) {
            if (entityRef.m_pEntity) {
                ZActor* actor = entityRef.QueryInterface<ZActor>();
                std::string name = actor ? actor->m_sActorName.c_str() : "Unknown";
                ZEntityRef refCopy = entityRef;
                result[index++] = LuaActorWrapper(refCopy, name);
            }
        }
        return result;
    });

    actors_ns.set_function("KillAllSpawnedActors", []() {
        ActorFeatures::Get().KillAllSpawnedActors();
        Logger::Info("[BindActors] Deleted all spawned actors");
    });

    // Spatial actor management
    actors_ns.set_function("GetInRadius", [](const SVector3& center, float radius, sol::this_state s) -> sol::table {
        sol::state_view lua2(s);
        sol::table result = lua2.create_table();

        // Iterate ActorManager directly to get proper TEntityRef with m_ref
        if (!Globals::ActorManager || !Globals::NextActorId) {
            return result;
        }

        int index = 1;
        for (int i = 0; i < *Globals::NextActorId; ++i) {
            const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
            ZActor* actor = actorRef.m_pInterfaceRef;
            if (!actor) {
                continue;
            }

            // Calculate distance using QueryInterface on m_ref
            ZSpatialEntity* spatial = actorRef.m_ref.QueryInterface<ZSpatialEntity>();
            if (!spatial) {
                continue;
            }
            SMatrix worldMatrix = spatial->GetWorldMatrix();
            SVector3 actorPos{worldMatrix.Trans.x, worldMatrix.Trans.y, worldMatrix.Trans.z};
            
            float dx = actorPos.x - center.x;
            float dy = actorPos.y - center.y;
            float dz = actorPos.z - center.z;
            float distance = std::sqrt(dx * dx + dy * dy + dz * dz);

            if (distance <= radius) {
                std::string name = actor->m_sActorName.c_str();
                ZEntityRef entityRef = actorRef.m_ref;
                result[index++] = LuaActorWrapper(entityRef, name);
            }
        }
        return result;
    });

    // =========================================================================
    // Kill Functions (with damage event and death behavior options)
    // =========================================================================

    // Expose damage event enum
    lua.new_enum<EDamageEvent>("DamageEvent",
        {
            {"Undefined", EDamageEvent::eDE_UNDEFINED},
            {"InCloset", EDamageEvent::eDE_InCloset},
            {"Subdue", EDamageEvent::eDE_Subdue},
            {"CloseCombat", EDamageEvent::eDE_CloseCombat},
            {"PushOver", EDamageEvent::eDE_PushOver},
            {"KickDownStairs", EDamageEvent::eDE_KickDownStairs},
            {"DeadlyThrow", EDamageEvent::eDE_DeadlyThrow},
            {"Shoot", EDamageEvent::eDE_Shoot},
            {"Sedated", EDamageEvent::eDE_Sedated},
            {"InstantTakeDown", EDamageEvent::eDE_InstantTakeDown},
            {"CoupDeGrace", EDamageEvent::eDE_CoupDeGrace},
            {"ContextKill", EDamageEvent::eDE_ContextKill},
            {"Garotte", EDamageEvent::eDE_Garotte},
            {"Poison", EDamageEvent::eDE_Poison},
            {"Electric", EDamageEvent::eDE_Electric},
            {"SuspendedObject", EDamageEvent::eDE_SuspendedObject},
            {"Burn", EDamageEvent::eDE_Burn},
            {"Drop", EDamageEvent::eDE_Drop},
            {"Drown", EDamageEvent::eDE_Drown}
        }
    );

    // Expose death behavior enum
    lua.new_enum<EDeathBehavior>("DeathBehavior",
        {
            {"ImpactAnim", EDeathBehavior::eDB_IMPACT_ANIM},
            {"NoImpactAnim", EDeathBehavior::eDB_NO_IMPACT_ANIM},
            {"NoVelocity", EDeathBehavior::eDB_NO_VELOCITY},
            {"NoRagdoll", EDeathBehavior::eDB_NO_RAGDOLL}
        }
    );

    // KillInRadius with type validation
    actors_ns.set_function("KillInRadius", [](sol::this_state s, sol::object centerArg, sol::object radiusArg,
        sol::optional<EDamageEvent> damageEvent, sol::optional<EDeathBehavior> deathBehavior) -> int {

        if (!centerArg.is<SVector3>()) {
            luaL_error(s.L, "Game.Actors.KillInRadius(center, radius): 'center' expected Vector3, got %s", GetActorLuaTypeName(centerArg));
        }
        if (!radiusArg.is<float>() && !radiusArg.is<int>() && !radiusArg.is<double>()) {
            luaL_error(s.L, "Game.Actors.KillInRadius(center, radius): 'radius' expected number, got %s", GetActorLuaTypeName(radiusArg));
        }

        SVector3 center = centerArg.as<SVector3>();
        float radius = radiusArg.as<float>();
        if (radius <= 0) luaL_error(s.L, "Game.Actors.KillInRadius: radius must be positive");

        int count = ActorFeatures::Get().KillActorsInRadius(center, radius,
            damageEvent.value_or(EDamageEvent::eDE_UNDEFINED),
            deathBehavior.value_or(EDeathBehavior::eDB_IMPACT_ANIM));
        return count;
    });

    // KillClosest with type validation
    actors_ns.set_function("KillClosest", [](sol::this_state s, sol::object posArg,
        sol::optional<float> maxDistance, sol::optional<EDamageEvent> damageEvent,
        sol::optional<EDeathBehavior> deathBehavior) -> bool {

        if (!posArg.is<SVector3>()) {
            luaL_error(s.L, "Game.Actors.KillClosest(position): 'position' expected Vector3, got %s", GetActorLuaTypeName(posArg));
        }

        SVector3 position = posArg.as<SVector3>();
        return ActorFeatures::Get().KillClosestActor(position,
            maxDistance.value_or(10.0f),
            damageEvent.value_or(EDamageEvent::eDE_UNDEFINED),
            deathBehavior.value_or(EDeathBehavior::eDB_IMPACT_ANIM));
    });

    actors_ns.set_function("DisableClosest", [](const SVector3& position,
        sol::optional<float> maxDistance,
        sol::optional<EDamageEvent> damageEvent,
        sol::optional<EDeathBehavior> deathBehavior) -> bool {

        float distance = maxDistance.value_or(10.0f);

        const bool disabled = ActorFeatures::Get().DisableClosestActor(position, distance);
        if (disabled) {
            Logger::Info("[BindActors] Disabled closest actor to ({}, {}, {})",
                position.x, position.y, position.z);
        }
        return disabled;
    });

    // Teleport actor far underground as practical "disable"
    actors_ns.set_function("TeleportAway", [](const SVector3& position, sol::optional<float> maxDistance) -> bool {
        float distance = maxDistance.value_or(10.0f);
        bool result = ActorFeatures::Get().TeleportAwayClosestActor(position, distance);
        if (result) {
            Logger::Info("[BindActors] Teleported closest actor away");
        }
        return result;
    });


    // ==========================================================================
    // DEBUG: Experimental vtable testing for reverse engineering
    // ==========================================================================
    actors_ns.set_function("TestVTableCall", [](const SVector3& position, int vtableIndex) -> bool {
        if (vtableIndex < 0 || vtableIndex > 100) {
            Logger::Error("[BindActors] vtable index must be 0-100");
            return false;
        }

        if (!Globals::ActorManager || !Globals::NextActorId) {
            Logger::Warn("[BindActors] ActorManager not available");
            return false;
        }

        // Find closest actor
        float closestDistance = 10.0f;
        ZActor* closestActor = nullptr;

        for (int i = 0; i < *Globals::NextActorId; ++i) {
            const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
            if (!actorRef.m_pInterfaceRef) continue;

            ZSpatialEntity* spatial = actorRef.m_ref.QueryInterface<ZSpatialEntity>();
            if (!spatial) continue;

            SMatrix m = spatial->GetWorldMatrix();
            float dx = m.Trans.x - position.x;
            float dy = m.Trans.y - position.y;
            float dz = m.Trans.z - position.z;
            float dist = std::sqrt(dx*dx + dy*dy + dz*dz);

            if (dist < closestDistance) {
                closestDistance = dist;
                closestActor = actorRef.m_pInterfaceRef;
            }
        }

        if (!closestActor) {
            Logger::Warn("[BindActors] No actor found nearby");
            return false;
        }

        std::string actorName = closestActor->m_sActorName.c_str();
        Logger::Info("[BindActors] Testing vtable[{}] on actor '{}'", vtableIndex, actorName);

        // Get vtable
        void** vtable = *reinterpret_cast<void***>(closestActor);
        void* funcPtr = vtable[vtableIndex];

        HMODULE hModule = GetModuleHandle(nullptr);
        uintptr_t moduleBase = reinterpret_cast<uintptr_t>(hModule);
        uintptr_t funcOffset = reinterpret_cast<uintptr_t>(funcPtr) - moduleBase;

        Logger::Info("[BindActors] Calling function at offset 0x{:08X}", funcOffset);

        // Call as void(*)(ZActor* this) - simplest signature
        // WARNING: This may crash if the function expects different parameters!
        typedef void (*VoidFunc)(void*);
        VoidFunc func = reinterpret_cast<VoidFunc>(funcPtr);
        
        try {
            func(closestActor);
            Logger::Info("[BindActors] vtable[{}] call completed successfully!", vtableIndex);
            return true;
        } catch (...) {
            Logger::Error("[BindActors] vtable[{}] call threw exception!", vtableIndex);
            return false;
        }
    });

    // Version with boolean second parameter (for functions like vtable[33])
    actors_ns.set_function("TestVTableCallBool", [](const SVector3& position, int vtableIndex, bool boolArg) -> bool {
        if (vtableIndex < 0 || vtableIndex > 100) {
            Logger::Error("[BindActors] vtable index must be 0-100");
            return false;
        }

        if (!Globals::ActorManager || !Globals::NextActorId) {
            Logger::Warn("[BindActors] ActorManager not available");
            return false;
        }

        // Find closest actor
        float closestDistance = 10.0f;
        ZActor* closestActor = nullptr;

        for (int i = 0; i < *Globals::NextActorId; ++i) {
            const auto& actorRef = Globals::ActorManager->m_aActiveActors[i];
            if (!actorRef.m_pInterfaceRef) continue;

            ZSpatialEntity* spatial = actorRef.m_ref.QueryInterface<ZSpatialEntity>();
            if (!spatial) continue;

            SMatrix m = spatial->GetWorldMatrix();
            float dx = m.Trans.x - position.x;
            float dy = m.Trans.y - position.y;
            float dz = m.Trans.z - position.z;
            float dist = std::sqrt(dx*dx + dy*dy + dz*dz);

            if (dist < closestDistance) {
                closestDistance = dist;
                closestActor = actorRef.m_pInterfaceRef;
            }
        }

        if (!closestActor) {
            Logger::Warn("[BindActors] No actor found nearby");
            return false;
        }

        std::string actorName = closestActor->m_sActorName.c_str();
        Logger::Info("[BindActors] Testing vtable[{}]({}) on actor '{}'", vtableIndex, boolArg, actorName);

        // Get vtable
        void** vtable = *reinterpret_cast<void***>(closestActor);
        void* funcPtr = vtable[vtableIndex];

        // Call as void(*)(ZActor* this, bool arg) 
        typedef void (*BoolFunc)(void*, bool);
        BoolFunc func = reinterpret_cast<BoolFunc>(funcPtr);
        
        try {
            func(closestActor, boolArg);
            Logger::Info("[BindActors] vtable[{}]({}) call completed!", vtableIndex, boolArg);
            return true;
        } catch (...) {
            Logger::Error("[BindActors] vtable[{}] call threw exception!", vtableIndex);
            return false;
        }
    });
}