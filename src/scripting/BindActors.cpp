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

struct LuaActorWrapper {
    ZEntityRef m_EntityRef;
    std::string m_Name;

    LuaActorWrapper() = default;
    LuaActorWrapper(ZEntityRef ref, const std::string& name) 
        : m_EntityRef(ref), m_Name(name) {}

    bool IsValid() const {
        return m_EntityRef.m_pEntity != nullptr;
    }

    std::string GetName() const {
        return m_Name;
    }

    SVector3 GetPosition() const {
        if (!IsValid()) return SVector3{0, 0, 0};
        ZSpatialEntity* spatial = m_EntityRef.QueryInterface<ZSpatialEntity>();
        if (!spatial) return SVector3{0, 0, 0};
        SMatrix worldMatrix = spatial->GetWorldMatrix();
        return SVector3{worldMatrix.Trans.x, worldMatrix.Trans.y, worldMatrix.Trans.z};
    }

    bool SetPosition(const SVector3& pos) const {
        if (!IsValid()) return false;
        ZSpatialEntity* spatial = m_EntityRef.QueryInterface<ZSpatialEntity>();
        if (!spatial) return false;
        SMatrix worldMatrix = spatial->GetWorldMatrix();
        worldMatrix.Trans.x = pos.x;
        worldMatrix.Trans.y = pos.y;
        worldMatrix.Trans.z = pos.z;
        spatial->SetWorldMatrix(worldMatrix);
        return true;
    }

    void Kill() {
        if (IsValid()) {
            ActorFeatures::Get().KillActor(m_EntityRef);
            m_EntityRef = {};
        }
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

    // Spawn functions
    actors_ns.set_function("Spawn", [](
        const std::string& name,
        const std::string& outfitName
    ) -> std::optional<LuaActorWrapper> {
        ZRepositoryID repoId("");
        TEntityRef<ZGlobalOutfitKit> outfitKit;

        if (!OutfitHelper::FindByName(outfitName, repoId, outfitKit)) {
            Logger::Error("[BindActors] Spawn failed: outfit '{}' not found", outfitName);
            return std::nullopt;
        }

        ZEntityRef entity = ActorFeatures::Get().SpawnActor(name, repoId, outfitKit, 0, "Actor", 0);
        if (!entity.m_pEntity) {
            Logger::Error("[BindActors] Spawn failed: entity creation failed");
            return std::nullopt;
        }

        Logger::Info("[BindActors] Spawned actor '{}' with outfit '{}'", name, outfitName);
        return LuaActorWrapper(entity, name);
    });

    actors_ns.set_function("SpawnAt", [](
        const std::string& name,
        const std::string& outfitName,
        const SVector3& position
    ) -> std::optional<LuaActorWrapper> {
        ZRepositoryID repoId("");
        TEntityRef<ZGlobalOutfitKit> outfitKit;

        if (!OutfitHelper::FindByName(outfitName, repoId, outfitKit)) {
            Logger::Error("[BindActors] SpawnAt failed: outfit '{}' not found", outfitName);
            return std::nullopt;
        }

        SMatrix worldMatrix;
        worldMatrix.Trans.x = position.x;
        worldMatrix.Trans.y = position.y;
        worldMatrix.Trans.z = position.z;
        worldMatrix.XAxis = {1, 0, 0, 0};
        worldMatrix.YAxis = {0, 1, 0, 0};
        worldMatrix.ZAxis = {0, 0, 1, 0};

        ZEntityRef entity = ActorFeatures::Get().SpawnActorAt(name, repoId, outfitKit, 0, "Actor", 0, worldMatrix);
        if (!entity.m_pEntity) {
            Logger::Error("[BindActors] SpawnAt failed: entity creation failed");
            return std::nullopt;
        }

        Logger::Info("[BindActors] Spawned actor '{}' at ({}, {}, {})", name, position.x, position.y, position.z);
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

    // Kill actors in radius with optional damage event and death behavior
    actors_ns.set_function("KillInRadius", [](const SVector3& center, float radius,
        sol::optional<EDamageEvent> damageEvent,
        sol::optional<EDeathBehavior> deathBehavior) -> int {
        
        EDamageEvent dmgEvent = damageEvent.value_or(EDamageEvent::eDE_UNDEFINED);
        EDeathBehavior deathBhv = deathBehavior.value_or(EDeathBehavior::eDB_IMPACT_ANIM);
        
        int count = ActorFeatures::Get().KillActorsInRadius(center, radius, dmgEvent, deathBhv);
        Logger::Info("[BindActors] Killed {} actors in radius {} of ({}, {}, {})",
            count, radius, center.x, center.y, center.z);
        return count;
    });

    // Kill closest actor with optional parameters
    actors_ns.set_function("KillClosest", [](const SVector3& position,
        sol::optional<float> maxDistance,
        sol::optional<EDamageEvent> damageEvent,
        sol::optional<EDeathBehavior> deathBehavior) -> bool {
        
        float distance = maxDistance.value_or(10.0f);
        EDamageEvent dmgEvent = damageEvent.value_or(EDamageEvent::eDE_UNDEFINED);
        EDeathBehavior deathBhv = deathBehavior.value_or(EDeathBehavior::eDB_IMPACT_ANIM);
        
        bool killed = ActorFeatures::Get().KillClosestActor(position, distance, dmgEvent, deathBhv);
        if (killed) {
            Logger::Info("[BindActors] Killed closest actor to ({}, {}, {})",
                position.x, position.y, position.z);
        }
        return killed;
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