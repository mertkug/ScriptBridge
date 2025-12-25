#include "EntityResolver.h"

#include <Logging.h>
#include <Globals.h>
#include <Functions.h>
#include <cstring>

// This class is written after some researches. It's not used yet anywhere
// =============================================================================
// PATTERN SCANNING ADDRESSES
// =============================================================================

namespace {
    // Cached address from pattern scanning
    uintptr_t g_EntityTablePtrAddr = 0;
    bool g_Initialized = false;
}

// =============================================================================
// ZENTITYREF DECODING
// =============================================================================

ZEntityRefDecoded DecodeEntityRef(uint64_t ref) {
    ZEntityRefDecoded decoded;
    decoded.rawValue = ref;

    // Bit 62 must be set for a valid reference
    decoded.isValid = ((ref >> 62) & 1) == 1;

    // Low 8 bits contain the entity index
    decoded.index = static_cast<uint8_t>(ref & 0xFF);

    return decoded;
}

// =============================================================================
// ENTITY RESOLUTION
// =============================================================================

void* ResolveEntityFromRef(uint64_t ref) {
    // Step 1: Decode the reference
    ZEntityRefDecoded decoded = DecodeEntityRef(ref);

    if (!decoded.isValid) {
        // Bit 62 not set - invalid reference
        return nullptr;
    }

    // Step 2: Read the global entity table pointer
    // [g_EntityTablePtrAddr] -> EntityTable*
    EntityTable** ppTable = reinterpret_cast<EntityTable**>(g_EntityTablePtrAddr);
    if (!ppTable) {
        return nullptr;
    }

    EntityTable* pTable = *ppTable;
    if (!pTable) {
        return nullptr;
    }

    // Step 3: Get the slots array
    EntitySlot* slots = pTable->slots;
    if (!slots) {
        return nullptr;
    }

    // Step 4: Calculate slot address and read entity pointer
    // Entity pointer is at: slots + index * 0x40 + 0x08
    // Since sizeof(EntitySlot) == 0x40, we can use array indexing
    EntitySlot* targetSlot = &slots[decoded.index];

    // Return the entity pointer from the slot
    return targetSlot->pEntity;
}

void* ResolveEntityFromRef(const ZEntityRef& entityRef) {
    // ZEntityRef internally stores the entity pointer directly in m_pEntity
    // But if we need to decode a raw handle, we need the raw value
    // 
    // For SDK ZEntityRef, we can check if it already has a valid entity
    if (entityRef.m_pEntity) {
        return entityRef.m_pEntity;
    }

    // If m_pEntity is null but we have other data, we'd need the raw value
    // The SDK's ZEntityRef doesn't expose the raw handle directly in all cases
    // Return nullptr if no entity is directly available
    return nullptr;
}

// =============================================================================
// GET-OR-CREATE ENTITY
// =============================================================================

ZEntityRef* MyGetOrCreateEntity(
    void* pManager,
    ZEntityRef* outRef,
    const ZString& debugName,
    void* pFactory,
    const ZEntityRef& parent,
    const SExternalReferences& extRefs,
    uint64_t entityId
) {
    if (!outRef) {
        Logger::Error("[EntityResolver] MyGetOrCreateEntity: outRef is null");
        return nullptr;
    }

    // First, check if the outRef already resolves to a live entity
    // This handles the "get" case - if entity already exists, return it
    void* existingEntity = nullptr;

    // Check if outRef has a direct entity pointer
    if (outRef->m_pEntity) {
        existingEntity = outRef->m_pEntity;
    }

    if (existingEntity) {
        Logger::Debug("[EntityResolver] Entity already exists at 0x{:016X}, returning existing",
            reinterpret_cast<uintptr_t>(existingEntity));
        return outRef;
    }

    // Entity doesn't exist - call ZEntityManager_NewEntity via SDK (pattern-scanned)
    if (!pManager) {
        Logger::Error("[EntityResolver] pManager is null");
        return nullptr;
    }

    Logger::Debug("[EntityResolver] Creating new entity with ID 0x{:016X}", entityId);

    // Use SDK's pattern-scanned function - cast pFactory to IEntityFactory*
    Functions::ZEntityManager_NewEntity->Call(
        static_cast<ZEntityManager*>(pManager),
        *outRef,
        debugName,
        static_cast<IEntityFactory*>(pFactory),
        parent,
        extRefs,
        entityId
    );

    if (outRef->m_pEntity) {
        Logger::Debug("[EntityResolver] Entity created successfully at 0x{:016X}",
            reinterpret_cast<uintptr_t>(outRef->m_pEntity));
    } else {
        Logger::Warn("[EntityResolver] Entity creation returned but entity pointer is null");
    }

    return outRef;
}

// =============================================================================
// PATTERN SCANNING (Bonus)
// =============================================================================

namespace {
    // Simple pattern scanning helper
    // Pattern format: bytes with ?? for wildcards, e.g., "48 8B 05 ?? ?? ?? ?? 48 85 C0"
    
    uintptr_t GetModuleBase() {
        // Get the base address of the main executable
        return reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    }

    uintptr_t GetModuleSize() {
        // Get the size of the main executable
        HMODULE hModule = GetModuleHandleA(nullptr);
        if (!hModule) return 0;

        PIMAGE_DOS_HEADER dosHeader = reinterpret_cast<PIMAGE_DOS_HEADER>(hModule);
        PIMAGE_NT_HEADERS ntHeaders = reinterpret_cast<PIMAGE_NT_HEADERS>(
            reinterpret_cast<uintptr_t>(hModule) + dosHeader->e_lfanew
        );

        return ntHeaders->OptionalHeader.SizeOfImage;
    }

    bool PatternMatch(const uint8_t* data, const uint8_t* pattern, const char* mask, size_t length) {
        for (size_t i = 0; i < length; ++i) {
            if (mask[i] == 'x' && data[i] != pattern[i]) {
                return false;
            }
        }
        return true;
    }

    uintptr_t FindPattern(const uint8_t* pattern, const char* mask, size_t length) {
        uintptr_t base = GetModuleBase();
        uintptr_t size = GetModuleSize();

        if (!base || !size) {
            return 0;
        }

        for (uintptr_t i = 0; i < size - length; ++i) {
            if (PatternMatch(reinterpret_cast<const uint8_t*>(base + i), pattern, mask, length)) {
                return base + i;
            }
        }

        return 0;
    }
}

uintptr_t ScanForEntityTableAddress() {
    // Pattern for accessing the entity table pointer
    // From IDA xref at 0x140039871:
    //   mov rax, cs:qword_143099998  -> 48 8B 05 ?? ?? ?? ??
    //   shl r8, 6                    -> 49 C1 E0 06
    //   mov rdx, [rax+8]             -> 48 8B 50 08
    //
    // This pattern is unique: it loads the entity table, then shifts by 6 (slot size 0x40),
    // then reads the slots array at offset +8.
    
    static const uint8_t pattern[] = {
        0x48, 0x8B, 0x05,                       // mov rax, qword ptr [rip+...]
        0x00, 0x00, 0x00, 0x00,                 // RIP-relative offset (wildcard)
        0x49, 0xC1, 0xE0, 0x06,                 // shl r8, 6
        0x48, 0x8B, 0x50, 0x08                  // mov rdx, [rax+8]
    };
    static const char mask[] = "xxx????xxxxxxxx";

    uintptr_t addr = FindPattern(pattern, mask, sizeof(pattern));
    if (addr) {
        // Calculate the actual address from RIP-relative addressing
        // The offset is at addr+3, instruction is 7 bytes long
        int32_t offset = *reinterpret_cast<int32_t*>(addr + 3);
        uintptr_t targetAddr = addr + 7 + offset;  // 7 = instruction length
        
        Logger::Info("[EntityResolver] Pattern scan found entity table at 0x{:016X}", targetAddr);
        return targetAddr;
    }

    Logger::Error("[EntityResolver] Pattern scan for entity table failed!");
    return 0;
}

// NOTE: ScanForNewEntityAddress is not needed - the SDK's Functions::ZEntityManager_NewEntity
// already handles pattern scanning via PATTERN_FUNCTION macro.

bool InitializeEntityResolver(bool /*usePatternScan*/) {
    if (g_Initialized) {
        return true;
    }

    // Always use pattern scanning
    g_EntityTablePtrAddr = ScanForEntityTableAddress();

    g_Initialized = true;

    Logger::Info("[EntityResolver] Initialized:");
    Logger::Info("  Entity Table Ptr: 0x{:016X} (pattern scanned)", g_EntityTablePtrAddr);
    Logger::Info("  NewEntity: Using SDK pattern-scanned function");

    return g_EntityTablePtrAddr != 0;
}

// =============================================================================
// TEST HARNESS (Bonus)
// =============================================================================

void TestEntityResolver() {
    Logger::Info("========================================");
    Logger::Info("[EntityResolver] TEST HARNESS");
    Logger::Info("========================================");

    // Initialize if not already done
    if (!g_Initialized) {
        InitializeEntityResolver(false);  // Use hardcoded addresses
    }

    Logger::Info("Step 1: Check entity table accessibility");
    Logger::Info("  Entity table ptr addr: 0x{:016X}", g_EntityTablePtrAddr);

    // Use SEH to safely probe memory
    __try {
        // First, check if we can read the pointer-to-pointer
        EntityTable** ppTable = reinterpret_cast<EntityTable**>(g_EntityTablePtrAddr);
        
        // Probe read - this may crash if address is wrong
        volatile uintptr_t probe = *reinterpret_cast<volatile uintptr_t*>(g_EntityTablePtrAddr);
        Logger::Info("  Successfully read value: 0x{:016X}", probe);

        EntityTable* pTable = *ppTable;
        if (!pTable) {
            Logger::Error("  FAIL: Entity table pointer is null (address might be wrong for this game version)");
            Logger::Error("  Try verifying the address 0x{:016X} in your debugger", g_EntityTablePtrAddr);
            return;
        }

        Logger::Info("  Entity table at: 0x{:016X}", reinterpret_cast<uintptr_t>(pTable));
        
        // Probe vtbl and slots
        volatile uintptr_t vtblProbe = reinterpret_cast<uintptr_t>(pTable->vtbl);
        volatile uintptr_t slotsProbe = reinterpret_cast<uintptr_t>(pTable->slots);
        
        Logger::Info("  vtbl:  0x{:016X}", vtblProbe);
        Logger::Info("  slots: 0x{:016X}", slotsProbe);

        if (!pTable->slots) {
            Logger::Error("  FAIL: Slots array is null");
            return;
        }

        Logger::Info("Step 2: Dump first few entity slots");
        for (int i = 0; i < 5; ++i) {
            EntitySlot* slot = &pTable->slots[i];
            
            // Probe each slot safely
            volatile uintptr_t unk0Probe = reinterpret_cast<uintptr_t>(slot->unk0);
            volatile uintptr_t entityProbe = reinterpret_cast<uintptr_t>(slot->pEntity);
            volatile int32_t refProbe = slot->refCount;
            
            Logger::Info("  Slot[{}]: unk0=0x{:016X}, pEntity=0x{:016X}, refCount={}",
                i, unk0Probe, entityProbe, refProbe);
        }

        Logger::Info("Step 3: Test ZEntityRef decoding");
        uint64_t testRef = (1ull << 62) | 5;
        ZEntityRefDecoded decoded = DecodeEntityRef(testRef);
        Logger::Info("  Test ref: 0x{:016X}", testRef);
        Logger::Info("  isValid: {}, index: {}", decoded.isValid, decoded.index);

        Logger::Info("Step 4: Test resolution of test ref");
        void* resolvedEntity = ResolveEntityFromRef(testRef);
        Logger::Info("  Resolved entity: 0x{:016X}",
            reinterpret_cast<uintptr_t>(resolvedEntity));

    } __except(EXCEPTION_EXECUTE_HANDLER) {
        DWORD exCode = GetExceptionCode();
        Logger::Error("========================================");
        Logger::Error("[EntityResolver] ACCESS VIOLATION!");
        Logger::Error("  Exception code: 0x{:08X}", exCode);
        Logger::Error("  The hardcoded address 0x{:016X} is likely WRONG", g_EntityTablePtrAddr);
        Logger::Error("  for your game version.");
        Logger::Error("");
        Logger::Error("  Please verify in IDA/debugger:");
        Logger::Error("  1. Open HITMAN3.exe in IDA");
        Logger::Error("  2. Find where the entity table pointer is stored");
        Logger::Error("  3. Update ENTITY_TABLE_PTR_ADDR in EntityResolver.cpp");
        Logger::Error("========================================");
        return;
    }

    Logger::Info("========================================");
    Logger::Info("[EntityResolver] TEST COMPLETE");
    Logger::Info("========================================");
}
