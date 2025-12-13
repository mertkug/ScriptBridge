#include "LuaBinder.h"

// -----------------------------------------------------------------------------
// CRITICAL: Include Math/Type definitions before specialized SDK headers
// to prevent "unknown override specifier" errors in ZPhysics.h and others.
// -----------------------------------------------------------------------------
#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>

// Now include the Actor headers
#include <Glacier/ZEntity.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZHM5BaseCharacter.h>
#include <Glacier/ZHitman5.h>
#include <Glacier/ZOutfit.h>
#include <Glacier/ZString.h>
#include <Glacier/Hash.h>
#include <IModSDK.h>
#include <windows.h>

template<typename T>
bool IsValidPtr(T* ptr) {
    return ptr != nullptr && !IsBadReadPtr(ptr, sizeof(void*));
}

void BindActorsModule(sol::table& game_ns) {
    sol::state_view lua = game_ns.lua_state();

    game_ns.set_function("Hash", [](const std::string& str) -> int32_t {
            return static_cast<int32_t>(Hash::Crc32(str.c_str(), str.size()));
        });

    // -------------------------------------------------------------------------
    // 0. Primitives
    // -------------------------------------------------------------------------
    lua.new_usertype<SVector3>("Vector3",
        sol::constructors<SVector3(), SVector3(float, float, float)>(),
        "x", &SVector3::x,
        "y", &SVector3::y,
        "z", &SVector3::z,
        "ToString", [](const SVector3& v) {
            return std::format("Vector3({:.2f}, {:.2f}, {:.2f})", v.x, v.y, v.z);
        }
    );

    // -------------------------------------------------------------------------
    // 1. Entity (ZEntityImpl) - For Blueprint Properties (runtime)
    // -------------------------------------------------------------------------
    lua.new_usertype<ZEntityImpl>("Entity",
        sol::no_constructor,
        "IsValid", [](ZEntityImpl* self) { return IsValidPtr(self); },

        // Generic Property Accessors - These work for BLUEPRINT properties only!
        // Not for C++ struct members like m_bIsInvincible
        "GetFloat", [](ZEntityImpl* self, const std::string& propName) -> float {
            if (!IsValidPtr(self)) return 0.0f;
            ZEntityRef ref;
            self->GetID(ref);
            auto prop = ref.GetProperty<float>(Hash::Crc32(propName.c_str(), propName.size()));
            return prop.IsEmpty() ? 0.0f : prop.Get();
        },
        "SetFloat", [](ZEntityImpl* self, const std::string& propName, float val) {
            if (!IsValidPtr(self)) return;
            ZEntityRef ref;
            self->GetID(ref);
            ref.SetProperty<float>(Hash::Crc32(propName.c_str(), propName.size()), val);
        },
        "GetBool", [](ZEntityImpl* self, const std::string& propName) -> bool {
             if (!IsValidPtr(self)) return false;
            ZEntityRef ref;
            self->GetID(ref);
             auto prop = ref.GetProperty<bool>(Hash::Crc32(propName.c_str(), propName.size()));
             return prop.IsEmpty() ? false : prop.Get();
        },
        "SetBool", [](ZEntityImpl* self, const std::string& propName, bool val) {
            if (!IsValidPtr(self)) return;
            ZEntityRef ref;
            self->GetID(ref);
            ref.SetProperty<bool>(Hash::Crc32(propName.c_str(), propName.size()), val);
        },
        "Signal", [](ZEntityImpl* self, const std::string& pinName) {
            if (!IsValidPtr(self)) return;
            ZEntityRef ref;
            self->GetID(ref);
            ref.SignalInputPin(ZString(pinName));
        }
    );

    // -------------------------------------------------------------------------
    // 2. Character (ZHM5BaseCharacter)
    // -------------------------------------------------------------------------
    lua.new_usertype<ZHM5BaseCharacter>("Character",
        sol::bases<ZEntityImpl>(),
        sol::no_constructor,
        "IsValid", [](ZHM5BaseCharacter* self) { return IsValidPtr(self); }
    );

    // -------------------------------------------------------------------------
    // 3. Hitman (ZHitman5) - Direct struct member access
    // -------------------------------------------------------------------------
    lua.new_usertype<ZHitman5>("ZHitman5",
        sol::bases<ZHM5BaseCharacter, ZEntityImpl>(),
        sol::no_constructor,

        "IsValid", [](ZHitman5* self) { return IsValidPtr(self); },

        // ===== DIRECT MEMBER ACCESS (from ZHitman5.h) =====
        // These work because they access actual C++ struct members

        // Invincibility (offset 0xE98)
        // NOTE: Setting m_bIsInvincible directly may not fully work!
        // The proper way is to signal ZAICrippleEntity with "SetHeroInvincible"/"SetHeroVulnerable"
        // But this requires entity spawning which is complex for Lua.
        "IsInvincible", [](ZHitman5* self) -> bool {
            if (!IsValidPtr(self)) return false;
            return self->m_bIsInvincible;
        },
        "SetInvincible", [](ZHitman5* self, bool value) {
            if (!IsValidPtr(self)) return;
            // Direct flag set (may not fully work for game logic)
            self->m_bIsInvincible = value;

            // Also try to trigger via entity system if possible
            // This is a simplified approach - the full method requires ZAICrippleEntity
        },

        // Outfit CharSet Index (offset 0xFC0)
        "GetOutfitCharset", [](ZHitman5* self) -> int {
            if (!IsValidPtr(self)) return 0;
            return self->m_nOutfitCharset;
        },

        // Outfit Variation (offset 0xFC4)
        "GetOutfitVariation", [](ZHitman5* self) -> int {
            if (!IsValidPtr(self)) return 0;
            return self->m_nOutfitVariation;
        },

        // Outfit Kit Name
        "GetOutfitName", [](ZHitman5* self) -> std::string {
            if (!IsValidPtr(self)) return "";
            if (!IsValidPtr(self->m_rOutfitKit.m_pInterfaceRef)) return "";
            return self->m_rOutfitKit.m_pInterfaceRef->m_sCommonName.c_str();
        },

        // Position - via ZSpatialEntity QueryInterface
        "GetPosition", [](ZHitman5* self) -> SVector3 {
            if (!IsValidPtr(self)) return SVector3{0, 0, 0};

            ZEntityRef ref;
            self->GetID(ref);

            auto* spatial = ref.QueryInterface<ZSpatialEntity>();
            if (!IsValidPtr(spatial)) return SVector3{0, 0, 0};

            SMatrix worldMatrix = spatial->GetWorldMatrix();
            return SVector3{worldMatrix.Trans.x, worldMatrix.Trans.y, worldMatrix.Trans.z};
        },

        // Set Position
        "SetPosition", [](ZHitman5* self, const SVector3& pos) {
            if (!IsValidPtr(self)) return;

            ZEntityRef ref;
            self->GetID(ref);

            auto* spatial = ref.QueryInterface<ZSpatialEntity>();
            if (!IsValidPtr(spatial)) return;

            SMatrix worldMatrix = spatial->GetWorldMatrix();
            worldMatrix.Trans.x = pos.x;
            worldMatrix.Trans.y = pos.y;
            worldMatrix.Trans.z = pos.z;
            spatial->SetWorldMatrix(worldMatrix);
        },

        // Get Forward Direction
        "GetForward", [](ZHitman5* self) -> SVector3 {
            if (!IsValidPtr(self)) return SVector3{0, 0, 1};

            ZEntityRef ref;
            self->GetID(ref);

            auto* spatial = ref.QueryInterface<ZSpatialEntity>();
            if (!IsValidPtr(spatial)) return SVector3{0, 0, 1};

            SMatrix worldMatrix = spatial->GetWorldMatrix();
            return SVector3{worldMatrix.ZAxis.x, worldMatrix.ZAxis.y, worldMatrix.ZAxis.z};
        },

        // Character Reference
        "GetCharacter", [](ZHitman5* self) -> ZEntityImpl* {
            if (!IsValidPtr(self)) return nullptr;
            if (!self->m_pCharacter.m_pInterfaceRef) return nullptr;

            // m_pCharacter is TEntityRef<ZCharacter>, need to get the entity
            ZEntityRef ref;
            if (self->m_pCharacter.m_pInterfaceRef) {
                // Cast to ZEntityImpl
                return reinterpret_cast<ZEntityImpl*>(self->m_pCharacter.m_pInterfaceRef);
            }
            return nullptr;
        }
    );

    // -------------------------------------------------------------------------
    // 4. Player Accessor
    // -------------------------------------------------------------------------
    game_ns.set_function("GetPlayer", []() -> ZHitman5* {
        if (!SDK()) return nullptr;

        TEntityRef<ZHitman5> playerRef = SDK()->GetLocalPlayer();

        // Validity check
        if (!playerRef) return nullptr;

        return playerRef.m_pInterfaceRef;
    });
}