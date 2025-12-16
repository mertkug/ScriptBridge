#include "LuaBinder.h"

// -----------------------------------------------------------------------------
// CRITICAL: Include Math/Type definitions before specialized SDK headers
// to prevent "unknown override specifier" errors in ZPhysics.h and others.
// -----------------------------------------------------------------------------
#include <Glacier/ZMath.h>
#include <Glacier/ZPrimitives.h>

// Glacier Headers
#include <Glacier/ZEntity.h>
#include <Glacier/Hash.h>
#include <windows.h>
#include <cmath>

/**
 * @brief Bind Actors module to Lua
 *
 * Creates Game.Actors namespace with utilities for working with game entities.
 *
 * This module provides:
 * - Vector3 type for positions and directions
 * - Hash utility for property names
 *
 * Lua Usage:
 *   -- Hash a string (useful for property access)
 *   local hash = Game.Actors.Hash("PropertyName")
 *
 *   -- Vector3 type is globally available
 *   local pos = Vector3(100, 200, 50)
 *   print(pos:ToString())
 *
 *   -- Vector math
 *   local a = Vector3(1, 0, 0)
 *   local b = Vector3(0, 1, 0)
 *   local c = a + b
 *   local dist = a:Distance(b)
 */
void BindActorsModule(sol::table& game_ns) {
    sol::state_view lua = game_ns.lua_state();

    // Create Game.Actors namespace
    sol::table actors_ns = game_ns.create_named("Actors");

    // =========================================================================
    // GLOBAL TYPES
    // =========================================================================

    // Vector3 - Global type for positions, directions, etc.
    lua.new_usertype<SVector3>("Vector3",
        sol::constructors<SVector3(), SVector3(float, float, float)>(),
        "x", &SVector3::x,
        "y", &SVector3::y,
        "z", &SVector3::z,
        "ToString", [](const SVector3& v) {
            return std::format("Vector3({:.2f}, {:.2f}, {:.2f})", v.x, v.y, v.z);
        },
        // Arithmetic operations
        sol::meta_function::addition, [](const SVector3& a, const SVector3& b) {
            return SVector3{a.x + b.x, a.y + b.y, a.z + b.z};
        },
        sol::meta_function::subtraction, [](const SVector3& a, const SVector3& b) {
            return SVector3{a.x - b.x, a.y - b.y, a.z - b.z};
        },
        sol::meta_function::multiplication, [](const SVector3& v, float s) {
            return SVector3{v.x * s, v.y * s, v.z * s};
        },
        // Utility functions
        "Length", [](const SVector3& v) {
            return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        },
        "Normalize", [](const SVector3& v) {
            float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
            if (len > 0.0001f) {
                return SVector3{v.x / len, v.y / len, v.z / len};
            }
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
            float dx = b.x - a.x;
            float dy = b.y - a.y;
            float dz = b.z - a.z;
            return std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    );

    // =========================================================================
    // UTILITY FUNCTIONS
    // =========================================================================

    // Hash function for property names
    actors_ns.set_function("Hash", [](const std::string& str) -> int32_t {
        return static_cast<int32_t>(Hash::Crc32(str.c_str(), str.size()));
    });
}