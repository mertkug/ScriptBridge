// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\helpers\EntityResolver.h
#pragma once

#include <cstdint>
#include <Glacier/ZEntity.h>
#include <Glacier/ZString.h>
#include <Glacier/SExternalReferences.h>

// Forward declarations
class ZTemplateEntityFactory;

// =============================================================================
// MEMORY LAYOUT STRUCTURES (Confirmed via Reverse Engineering)
// =============================================================================

/**
 * @brief Entity slot in the global entity table.
 *        Each slot is exactly 0x40 (64) bytes.
 *
 * Layout:
 *   +0x00: void* unk0          - Unknown (possibly type info or flags)
 *   +0x08: void* pEntity       - Pointer to the actual entity object
 *   +0x10: uint8_t[0x14]       - Padding
 *   +0x24: int32_t refCount    - Reference count
 *   +0x28: uint8_t[0x18]       - Padding to 0x40
 */
struct EntitySlot {
    void* unk0;                 // +0x00
    void* pEntity;              // +0x08 - The actual entity pointer we care about
    uint8_t pad10[0x14];        // +0x10 to +0x24
    int32_t refCount;           // +0x24
    uint8_t pad28[0x18];        // +0x28 to +0x40
};
static_assert(sizeof(EntitySlot) == 0x40, "EntitySlot must be exactly 0x40 bytes");

/**
 * @brief The global entity table structure.
 *
 * Layout:
 *   +0x00: void* vtbl          - Virtual table pointer
 *   +0x08: EntitySlot* slots   - Pointer to the slots array
 */
struct EntityTable {
    void* vtbl;                 // +0x00
    EntitySlot* slots;          // +0x08
};
static_assert(sizeof(EntityTable) == 0x10, "EntityTable must be exactly 0x10 bytes");

// =============================================================================
// ZENTITYREF DECODING
// =============================================================================

/**
 * @brief Decoded ZEntityRef information.
 *
 * ZEntityRef is a 64-bit handle where:
 *   - Bit 62: Valid flag (must be 1 for valid ref)
 *   - Bits 0-7: Entity index in the table (low 8 bits)
 */
struct ZEntityRefDecoded {
    bool isValid;               // True if bit 62 is set
    uint8_t index;              // Low 8 bits = entity index
    uint64_t rawValue;          // Original ZEntityRef value for debugging
};

/**
 * @brief Decode a ZEntityRef handle into its components.
 *
 * @param ref The raw ZEntityRef value (64-bit)
 * @return ZEntityRefDecoded struct with validity and index
 *
 * Example:
 *   bool IsValid = ((ref >> 62) & 1) == 1;
 *   uint8_t index = ref & 0xFF;
 */
ZEntityRefDecoded DecodeEntityRef(uint64_t ref);

// =============================================================================
// ENTITY RESOLUTION
// =============================================================================

/**
 * @brief Resolve a ZEntityRef to its entity pointer.
 *
 * Reads from the global entity table at:
 *   [slots + index * 0x40 + 0x08]
 *
 * @param ref The raw ZEntityRef value
 * @return Pointer to the entity object, or nullptr if:
 *         - The ref is invalid (bit 62 not set)
 *         - The entity table is not accessible
 *         - The slot's pEntity is null
 */
void* ResolveEntityFromRef(uint64_t ref);

/**
 * @brief Overload that accepts a ZEntityRef directly.
 *
 * @param entityRef The SDK's ZEntityRef
 * @return Pointer to the entity object, or nullptr if invalid
 */
void* ResolveEntityFromRef(const ZEntityRef& entityRef);

// =============================================================================
// GET-OR-CREATE ENTITY
// =============================================================================

/**
 * @brief Function pointer type for ZEntityManager_NewEntity.
 *
 * Signature (fastcall):
 *   ZEntityRef* __fastcall ZEntityManager_NewEntity(
 *       void* pManager,
 *       ZEntityRef* outRef,
 *       const ZString& debugName,
 *       void* pFactory,
 *       const ZEntityRef& parent,
 *       const SExternalReferences& extRefs,
 *       uint64_t entityId
 *   );
 */
using ZEntityManager_NewEntity_t = ZEntityRef* (__fastcall*)(
    void* pManager,
    ZEntityRef* outRef,
    const ZString& debugName,
    void* pFactory,
    const ZEntityRef& parent,
    const SExternalReferences& extRefs,
    uint64_t entityId
);

/**
 * @brief Get an existing entity or create a new one.
 *
 * This function first checks if the given ZEntityRef already resolves
 * to a live entity pointer. If so, it returns the existing reference.
 * Otherwise, it calls ZEntityManager_NewEntity to create a new entity.
 *
 * @param pManager      Entity manager pointer (usually Globals::EntityManager)
 * @param outRef        Output reference to store the entity
 * @param debugName     Debug name for the entity
 * @param pFactory      Entity factory pointer (IEntityFactory*)
 * @param parent        Parent entity reference
 * @param extRefs       External references
 * @param entityId      Entity ID (-1 for auto)
 * @return Pointer to the output ZEntityRef, or nullptr on failure
 *
 * @note Uses the SDK's pattern-scanned Functions::ZEntityManager_NewEntity.
 */
ZEntityRef* MyGetOrCreateEntity(
    void* pManager,
    ZEntityRef* outRef,
    const ZString& debugName,
    void* pFactory,
    const ZEntityRef& parent,
    const SExternalReferences& extRefs,
    uint64_t entityId
);

// =============================================================================
// PATTERN SCANNING
// =============================================================================

/**
 * @brief Scan for the entity table pointer address.
 *
 * Searches for a byte pattern that references the global entity table.
 *
 * @return Address of the entity table pointer, or 0 on failure
 */
uintptr_t ScanForEntityTableAddress();

// NOTE: ScanForNewEntityAddress is not needed - the SDK's Functions::ZEntityManager_NewEntity
// already handles pattern scanning via PATTERN_FUNCTION macro in Functions.h

/**
 * @brief Initialize addresses using pattern scanning with hardcoded fallbacks.
 *
 * @param usePatternScan If true, attempt pattern scanning for entity table address
 * @return True if addresses were successfully resolved
 */
bool InitializeEntityResolver(bool usePatternScan = true);

// =============================================================================
// TEST HARNESS (Bonus)
// =============================================================================

/**
 * @brief Test function to verify entity resolution works.
 *
 * Logs diagnostic information about the entity table and resolution.
 * Call this from your mod's ImGui or Lua bindings for debugging.
 */
void TestEntityResolver();
