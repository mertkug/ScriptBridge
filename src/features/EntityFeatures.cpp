#include "EntityFeatures.h"

#ifdef _WIN32
#include <Windows.h>
#endif

#include <Logging.h>
#include <Globals.h>
#include <IModSDK.h>

#include <Glacier/ZModule.h>
#include <Glacier/ZScene.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZString.h>
#include <Glacier/ZHitman5.h>
#include <Glacier/EntityFactory.h>

// ResourceLib_HM3 is optional - provides property name lookup for properties
// without direct names. Uncomment when available.
// #include <ResourceLib_HM3.h>

#include <queue>
#include <unordered_set>
#include <chrono>

// =============================================================================
// SINGLETON
// =============================================================================

EntityFeatures& EntityFeatures::Get() {
    static EntityFeatures instance;
    return instance;
}

// =============================================================================
// CACHE MANAGEMENT
// =============================================================================

void EntityFeatures::InvalidateCache() {
    std::unique_lock lock(m_CacheMutex);
    m_CacheValid = false;
    m_CachedEntities.clear();
    m_EntitiesByType.clear();
    m_EntitiesById.clear();
    Logger::Info("[EntityFeatures] Cache invalidated");
}

void EntityFeatures::RebuildCacheIfNeeded() {
    // Quick check without lock
    if (m_CacheValid) return;

    std::unique_lock lock(m_CacheMutex);

    // Double-check after acquiring lock
    if (m_CacheValid) return;

    // Clear existing cache
    m_CachedEntities.clear();
    m_EntitiesByType.clear();
    m_EntitiesById.clear();

    const auto s_SceneCtx = Globals::Hitman5Module->m_pEntitySceneContext;

    if (!s_SceneCtx || !s_SceneCtx->m_pScene || !s_SceneCtx->m_pScene.m_ref) {
        Logger::Warn("[EntityFeatures] Scene not loaded, cannot build cache");
        return;
    }

    if (s_SceneCtx->m_aLoadedBricks.size() == 0) {
        Logger::Warn("[EntityFeatures] No bricks loaded");
        return;
    }

    auto startTime = std::chrono::high_resolution_clock::now();

    // Helper lambda to add entity to cache
    auto addEntityToCache = [this](ZEntityRef entity) {
        if (!entity.GetEntity()) return;

        const auto entityImpl = entity.GetEntity();

        // Skip if already cached
        if (m_CachedEntities.contains(entityImpl)) return;

        m_CachedEntities[entityImpl] = entity;

        const auto entityType = entityImpl->GetType();
        if (!entityType) return;

        // Index by ID
        m_EntitiesById[entityType->m_nEntityId] = entity;

        // Index by all interface types
        if (entityType->m_pInterfaces) {
            for (size_t j = 0; j < entityType->m_pInterfaces->size(); ++j) {
                const auto& iface = (*entityType->m_pInterfaces)[j];
                if (iface.m_pTypeId && iface.m_pTypeId->typeInfo()) {
                    const char* typeName = iface.m_pTypeId->typeInfo()->m_pTypeName;
                    if (typeName) {
                        m_EntitiesByType[typeName].push_back(entity);
                    }
                }
            }
        }
    };

    // BFS queue
    std::queue<std::pair<ZEntityBlueprintFactoryBase*, ZEntityRef>> entityQueue;
    std::unordered_set<ZEntityImpl*> visited;

    // Start with all loaded bricks
    for (const auto& brick : s_SceneCtx->m_aLoadedBricks) {
        ZEntityRef brickEntity = brick.m_EntityRef;
        if (!brickEntity || !brickEntity.GetEntity()) continue;

        addEntityToCache(brickEntity);
        visited.insert(brickEntity.GetEntity());

        auto bpFactory = brickEntity.GetBlueprintFactory();
        if (bpFactory) {
            entityQueue.emplace(bpFactory, brickEntity);
        }
    }

    // BFS through entity tree
    while (!entityQueue.empty()) {
        auto [factory, rootEntity] = entityQueue.front();
        entityQueue.pop();

        if (!factory || !rootEntity.m_pEntity) continue;

        const auto subEntityCount = factory->GetSubEntitiesCount();

        for (int i = 0; i < subEntityCount; ++i) {
            ZEntityRef subEntity(factory->GetSubEntity(rootEntity.m_pEntity, i));

            if (!subEntity.GetEntity() || !subEntity->GetType()) continue;

            // Skip if already visited
            if (!visited.insert(subEntity.GetEntity()).second) {
                auto subFactory = factory->GetSubEntityBlueprint(i);
                if (subFactory && subFactory->GetSubEntitiesCount() > 0) {
                    entityQueue.emplace(subFactory, subEntity);
                }
                continue;
            }

            addEntityToCache(subEntity);

            auto subFactory = factory->GetSubEntityBlueprint(i);
            if (subFactory && subFactory->GetSubEntitiesCount() > 0) {
                entityQueue.emplace(subFactory, subEntity);
            }
        }
    }

    m_CacheValid = true;

    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

    Logger::Info("[EntityFeatures] Cache built: {} entities, {} types indexed in {}ms",
        m_CachedEntities.size(), m_EntitiesByType.size(), duration.count());
}

// =============================================================================
// ENTITY FINDING
// =============================================================================

std::vector<ZEntityRef> EntityFeatures::FindEntitiesByType(const std::string& typeName) {
    RebuildCacheIfNeeded();

    std::shared_lock lock(m_CacheMutex);

    auto it = m_EntitiesByType.find(typeName);
    if (it != m_EntitiesByType.end()) {
        return it->second;  // O(1) lookup!
    }

    return {};  // Type not found
}

std::optional<ZEntityRef> EntityFeatures::FindEntityById(const std::string& entityId) {
    // Parse hex string to uint64
    uint64_t targetId = 0;
    try {
        targetId = std::stoull(entityId, nullptr, 16);
    } catch (...) {
        Logger::Warn("[EntityFeatures] Invalid entity ID format: {}", entityId);
        return std::nullopt;
    }

    RebuildCacheIfNeeded();

    std::shared_lock lock(m_CacheMutex);

    auto it = m_EntitiesById.find(targetId);
    if (it != m_EntitiesById.end()) {
        return it->second;  // O(1) lookup!
    }

    return std::nullopt;
}

std::optional<ZEntityRef> EntityFeatures::GetPlayer() {
    auto player = SDK()->GetLocalPlayer();
    if (player.m_ref && player.m_pInterfaceRef) {
        return player.m_ref;
    }
    return std::nullopt;
}

// =============================================================================
// PROPERTY ACCESS
// =============================================================================

#ifdef _WIN32
// SEH-protected pointer validation (no C++ objects with destructors allowed in SEH block)
static bool IsPtrReadable(const char* ptr) {
    __try {
        volatile char test = *ptr;
        (void)test;
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
#endif

// Helper to safely read a C-string with SEH protection
static std::string SafeReadCString(const char* ptr, const std::string& fallback) {
    // Basic sanity check - pointer should be in reasonable range
    if (!ptr || reinterpret_cast<uintptr_t>(ptr) < 0x10000) {
        return fallback;
    }

#ifdef _WIN32
    // Use SEH to validate pointer is readable before creating string
    if (!IsPtrReadable(ptr)) {
        return fallback;
    }
    return std::string(ptr);
#else
    // Non-Windows: just try normally
    try {
        return std::string(ptr);
    } catch (...) {
        return fallback;
    }
#endif
}

std::string EntityFeatures::GetPropertyName(ZEntityProperty* property) {
    if (!property) {
        return "";
    }

    // Always have a fallback using the property ID
    std::string fallbackName = std::format("~{:08x}", property->m_nPropertyId);

    if (!property->m_pType) {
        return fallbackName;
    }

    const auto* propertyInfo = property->m_pType->getPropertyInfo();
    if (!propertyInfo) {
        return fallbackName;
    }

    // Try to get the direct name - use SEH-protected string read
    if (propertyInfo->m_pName) {
        return SafeReadCString(propertyInfo->m_pName, fallbackName);
    }

    // TODO: When ResourceLib_HM3 is available, fall back to:
    // const auto nameData = HM3_GetPropertyName(property->m_nPropertyId);
    // if (nameData.Size > 0) {
    //     return std::string(nameData.Data, nameData.Size);
    // }

    return fallbackName;
}

ZEntityProperty* EntityFeatures::FindPropertyByName(ZEntityRef entity, const std::string& name) {
    if (!entity || !entity.GetEntity()) {
        return nullptr;
    }

    const auto entityType = entity->GetType();
    if (!entityType || !entityType->m_pProperties01) {
        return nullptr;
    }

    for (uint32_t i = 0; i < entityType->m_pProperties01->size(); ++i) {
        ZEntityProperty* property = &entityType->m_pProperties01->operator[](i);
        std::string propName = GetPropertyName(property);
        if (propName == name) {
            return property;
        }
    }

    return nullptr;
}

std::vector<EntityFeatures::PropertyInfo> EntityFeatures::GetPropertyList(ZEntityRef entity) {
    std::vector<PropertyInfo> result;

    if (!entity || !entity.GetEntity()) {
        return result;
    }

    const auto entityType = entity->GetType();
    if (!entityType || !entityType->m_pProperties01) {
        return result;
    }

    for (uint32_t i = 0; i < entityType->m_pProperties01->size(); ++i) {
        ZEntityProperty* property = &entityType->m_pProperties01->operator[](i);
        const auto* propertyInfo = property->m_pType->getPropertyInfo();

        if (!propertyInfo || !propertyInfo->m_pType || !propertyInfo->m_pType->typeInfo()) {
            continue;
        }

        PropertyInfo info;
        info.name = GetPropertyName(property);
        info.typeName = propertyInfo->m_pType->typeInfo()->m_pTypeName;
        info.propertyId = property->m_nPropertyId;

        result.push_back(info);
    }

    return result;
}

void* EntityFeatures::ReadPropertyValue(ZEntityRef entity, ZEntityProperty* property) {
    if (!entity || !entity.GetEntity() || !property || !property->m_pType) {
        return nullptr;
    }

    const auto* propertyInfo = property->m_pType->getPropertyInfo();
    if (!propertyInfo || !propertyInfo->m_pType || !propertyInfo->m_pType->typeInfo()) {
        return nullptr;
    }

    const auto propertyAddress = reinterpret_cast<uintptr_t>(entity.m_pEntity) + property->m_nOffset;
    const uint16_t typeSize = propertyInfo->m_pType->typeInfo()->m_nTypeSize;
    const uint16_t typeAlignment = propertyInfo->m_pType->typeInfo()->m_nTypeAlignment;

    // Allocate memory for the value
    void* data = (*Globals::MemoryManager)->m_pNormalAllocator->AllocateAligned(typeSize, typeAlignment);
    if (!data) {
        return nullptr;
    }

    // Copy the value using getter/setter or direct copy
    if (propertyInfo->m_nFlags & EPropertyInfoFlags::E_HAS_GETTER_SETTER) {
        propertyInfo->get(reinterpret_cast<void*>(propertyAddress), data, propertyInfo->m_nOffset);
    } else {
        propertyInfo->m_pType->typeInfo()->m_pTypeFunctions->copyConstruct(
            data, reinterpret_cast<void*>(propertyAddress)
        );
    }

    return data;
}

bool EntityFeatures::WritePropertyValue(ZEntityRef entity, ZEntityProperty* property, void* data) {
    if (!entity || !entity.GetEntity() || !property || !property->m_pType || !data) {
        return false;
    }

    const auto* propertyInfo = property->m_pType->getPropertyInfo();
    if (!propertyInfo || !propertyInfo->m_pType || !propertyInfo->m_pType->typeInfo()) {
        return false;
    }

    const auto propertyAddress = reinterpret_cast<uintptr_t>(entity.m_pEntity) + property->m_nOffset;

    // Write using setter or direct assignment
    if (propertyInfo->m_nFlags & EPropertyInfoFlags::E_HAS_GETTER_SETTER) {
        propertyInfo->set(reinterpret_cast<void*>(propertyAddress), data, propertyInfo->m_nOffset, false);
    } else {
        propertyInfo->m_pType->typeInfo()->m_pTypeFunctions->assign(
            reinterpret_cast<void*>(propertyAddress), data
        );
    }

    return true;
}

// =============================================================================
// TYPE CONVERSION: Game -> Lua
// =============================================================================

sol::object EntityFeatures::GameValueToLua(sol::state_view lua, const std::string& typeName, void* data) {
    if (!data) {
        return sol::nil;
    }

    // Boolean
    if (typeName == "bool") {
        return sol::make_object(lua, *static_cast<bool*>(data));
    }

    // Integer types
    if (typeName == "int8") {
        return sol::make_object(lua, static_cast<int64_t>(*static_cast<int8_t*>(data)));
    }
    if (typeName == "int16") {
        return sol::make_object(lua, static_cast<int64_t>(*static_cast<int16_t*>(data)));
    }
    if (typeName == "int32") {
        return sol::make_object(lua, static_cast<int64_t>(*static_cast<int32_t*>(data)));
    }
    if (typeName == "int64") {
        return sol::make_object(lua, *static_cast<int64_t*>(data));
    }

    // Unsigned integer types
    if (typeName == "uint8") {
        return sol::make_object(lua, static_cast<int64_t>(*static_cast<uint8_t*>(data)));
    }
    if (typeName == "uint16") {
        return sol::make_object(lua, static_cast<int64_t>(*static_cast<uint16_t*>(data)));
    }
    if (typeName == "uint32") {
        return sol::make_object(lua, static_cast<int64_t>(*static_cast<uint32_t*>(data)));
    }
    if (typeName == "uint64") {
        return sol::make_object(lua, static_cast<double>(*static_cast<uint64_t*>(data)));
    }

    // Float types
    if (typeName == "float32") {
        return sol::make_object(lua, static_cast<double>(*static_cast<float*>(data)));
    }
    if (typeName == "float64") {
        return sol::make_object(lua, *static_cast<double*>(data));
    }

    // String
    if (typeName == "ZString") {
        const auto* str = static_cast<ZString*>(data);
        return sol::make_object(lua, std::string(str->c_str(), str->size()));
    }

    // Vector types
    if (typeName == "SVector2") {
        const auto* vec = static_cast<SVector2*>(data);
        sol::table t = lua.create_table();
        t["x"] = vec->x;
        t["y"] = vec->y;
        return t;
    }

    if (typeName == "SVector3") {
        const auto* vec = static_cast<SVector3*>(data);
        // Return as Vector3 usertype if available, otherwise as table
        sol::table t = lua.create_table();
        t["x"] = vec->x;
        t["y"] = vec->y;
        t["z"] = vec->z;
        return t;
    }

    if (typeName == "SVector4") {
        const auto* vec = static_cast<SVector4*>(data);
        sol::table t = lua.create_table();
        t["x"] = vec->x;
        t["y"] = vec->y;
        t["z"] = vec->z;
        t["w"] = vec->w;
        return t;
    }

    // Unsupported type
    Logger::Warn("[EntityFeatures] Unsupported property type for Lua conversion: {}", typeName);
    return sol::nil;
}

// =============================================================================
// TYPE CONVERSION: Lua -> Game
// =============================================================================

bool EntityFeatures::LuaValueToGame(sol::state_view lua, sol::object value, const std::string& typeName, void* data, size_t dataSize) {
    if (!data) {
        return false;
    }

    // Boolean
    if (typeName == "bool") {
        if (value.is<bool>()) {
            *static_cast<bool*>(data) = value.as<bool>();
            return true;
        }
        return false;
    }

    // Integer types
    if (typeName == "int8") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<int8_t*>(data) = static_cast<int8_t>(value.as<int64_t>());
            return true;
        }
        return false;
    }
    if (typeName == "int16") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<int16_t*>(data) = static_cast<int16_t>(value.as<int64_t>());
            return true;
        }
        return false;
    }
    if (typeName == "int32") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<int32_t*>(data) = static_cast<int32_t>(value.as<int64_t>());
            return true;
        }
        return false;
    }
    if (typeName == "int64") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<int64_t*>(data) = value.as<int64_t>();
            return true;
        }
        return false;
    }

    // Unsigned integer types
    if (typeName == "uint8") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<uint8_t*>(data) = static_cast<uint8_t>(value.as<int64_t>());
            return true;
        }
        return false;
    }
    if (typeName == "uint16") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<uint16_t*>(data) = static_cast<uint16_t>(value.as<int64_t>());
            return true;
        }
        return false;
    }
    if (typeName == "uint32") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<uint32_t*>(data) = static_cast<uint32_t>(value.as<int64_t>());
            return true;
        }
        return false;
    }
    if (typeName == "uint64") {
        if (value.is<int64_t>() || value.is<double>()) {
            *static_cast<uint64_t*>(data) = static_cast<uint64_t>(value.as<double>());
            return true;
        }
        return false;
    }

    // Float types
    if (typeName == "float32") {
        if (value.is<double>() || value.is<int64_t>()) {
            *static_cast<float*>(data) = static_cast<float>(value.as<double>());
            return true;
        }
        return false;
    }
    if (typeName == "float64") {
        if (value.is<double>() || value.is<int64_t>()) {
            *static_cast<double*>(data) = value.as<double>();
            return true;
        }
        return false;
    }

    // String
    if (typeName == "ZString") {
        if (value.is<std::string>()) {
            auto* str = static_cast<ZString*>(data);
            *str = ZString::AllocateFromCStr(value.as<std::string>().c_str());
            return true;
        }
        return false;
    }

    // Vector types
    if (typeName == "SVector2") {
        if (value.is<sol::table>()) {
            sol::table t = value.as<sol::table>();
            auto* vec = static_cast<SVector2*>(data);
            vec->x = t.get_or("x", 0.0f);
            vec->y = t.get_or("y", 0.0f);
            return true;
        }
        return false;
    }

    if (typeName == "SVector3") {
        if (value.is<sol::table>()) {
            sol::table t = value.as<sol::table>();
            auto* vec = static_cast<SVector3*>(data);
            vec->x = t.get_or("x", 0.0f);
            vec->y = t.get_or("y", 0.0f);
            vec->z = t.get_or("z", 0.0f);
            return true;
        }
        // Also accept SVector3 usertype
        if (value.is<SVector3>()) {
            *static_cast<SVector3*>(data) = value.as<SVector3>();
            return true;
        }
        return false;
    }

    if (typeName == "SVector4") {
        if (value.is<sol::table>()) {
            sol::table t = value.as<sol::table>();
            auto* vec = static_cast<SVector4*>(data);
            vec->x = t.get_or("x", 0.0f);
            vec->y = t.get_or("y", 0.0f);
            vec->z = t.get_or("z", 0.0f);
            vec->w = t.get_or("w", 0.0f);
            return true;
        }
        return false;
    }

    Logger::Warn("[EntityFeatures] Unsupported property type for Lua conversion: {}", typeName);
    return false;
}

// =============================================================================
// PUBLIC API: GetPropertyValue
// =============================================================================

sol::object EntityFeatures::GetPropertyValue(sol::state_view lua, ZEntityRef entity, const std::string& propertyName) {
    ZEntityProperty* property = FindPropertyByName(entity, propertyName);
    if (!property) {
        Logger::Warn("[EntityFeatures] Property '{}' not found", propertyName);
        return sol::nil;
    }

    const auto* propertyInfo = property->m_pType->getPropertyInfo();
    if (!propertyInfo || !propertyInfo->m_pType || !propertyInfo->m_pType->typeInfo()) {
        return sol::nil;
    }

    const std::string typeName = propertyInfo->m_pType->typeInfo()->m_pTypeName;

    // Read the property value
    void* data = ReadPropertyValue(entity, property);
    if (!data) {
        return sol::nil;
    }

    // Convert to Lua object
    sol::object result = GameValueToLua(lua, typeName, data);

    // Free the allocated memory
    (*Globals::MemoryManager)->m_pNormalAllocator->Free(data);

    return result;
}

// =============================================================================
// PUBLIC API: SetPropertyValue
// =============================================================================

bool EntityFeatures::SetPropertyValue(ZEntityRef entity, const std::string& propertyName, sol::state_view lua, sol::object value) {
    ZEntityProperty* property = FindPropertyByName(entity, propertyName);
    if (!property) {
        Logger::Warn("[EntityFeatures] Property '{}' not found", propertyName);
        return false;
    }

    const auto* propertyInfo = property->m_pType->getPropertyInfo();
    if (!propertyInfo || !propertyInfo->m_pType || !propertyInfo->m_pType->typeInfo()) {
        return false;
    }

    const std::string typeName = propertyInfo->m_pType->typeInfo()->m_pTypeName;
    const uint16_t typeSize = propertyInfo->m_pType->typeInfo()->m_nTypeSize;
    const uint16_t typeAlignment = propertyInfo->m_pType->typeInfo()->m_nTypeAlignment;

    // Allocate memory for the new value
    void* data = (*Globals::MemoryManager)->m_pNormalAllocator->AllocateAligned(typeSize, typeAlignment);
    if (!data) {
        return false;
    }

    // Initialize the memory (construct default)
    propertyInfo->m_pType->typeInfo()->m_pTypeFunctions->construct(data);

    // Convert Lua value to game value
    if (!LuaValueToGame(lua, value, typeName, data, typeSize)) {
        (*Globals::MemoryManager)->m_pNormalAllocator->Free(data);
        return false;
    }

    // Write the value to the entity
    bool success = WritePropertyValue(entity, property, data);

    // Clean up
    propertyInfo->m_pType->typeInfo()->m_pTypeFunctions->destruct(data);
    (*Globals::MemoryManager)->m_pNormalAllocator->Free(data);

    if (success) {
        Logger::Info("[EntityFeatures] Set property '{}' successfully", propertyName);
    }

    return success;
}
