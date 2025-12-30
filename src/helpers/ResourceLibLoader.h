// filepath: c:\Users\Mert\source\repos\ScriptBridge\src\helpers\ResourceLibLoader.h
#pragma once

#include <Windows.h>
#include <cstdint>
#include <string>
#include <Logging.h>

/**
 * @brief Runtime loader for ResourceLib_HM3.dll
 * 
 * Provides property name lookup from CRC32 IDs without requiring
 * compile-time linking. Gracefully handles missing DLL.
 */
class ResourceLibLoader {
public:
    // StringView structure matching ResourceLib's definition
    struct StringView {
        const char* Data;
        size_t Size;
    };

    static ResourceLibLoader& Get() {
        static ResourceLibLoader instance;
        return instance;
    }

    /**
     * @brief Initialize the loader - attempts to load ResourceLib_HM3.dll
     * @return true if DLL loaded successfully
     */
    bool Initialize() {
        if (m_Initialized) return m_Available;

        m_Initialized = true;

        // Try to load from game's Retail folder first, then current directory
        m_hModule = LoadLibraryA("ResourceLib_HM3.dll");
        
        if (!m_hModule) {
            Logger::Warn("[ResourceLibLoader] ResourceLib_HM3.dll not found - property name lookup will use hex IDs");
            m_Available = false;
            return false;
        }

        // Get function pointers
        m_pfnGetPropertyName = reinterpret_cast<GetPropertyNameFn>(
            GetProcAddress(m_hModule, "HM3_GetPropertyName")
        );

        if (!m_pfnGetPropertyName) {
            Logger::Warn("[ResourceLibLoader] HM3_GetPropertyName not found in DLL");
            FreeLibrary(m_hModule);
            m_hModule = nullptr;
            m_Available = false;
            return false;
        }

        Logger::Info("[ResourceLibLoader] ResourceLib_HM3.dll loaded successfully");
        m_Available = true;
        return true;
    }

    /**
     * @brief Check if ResourceLib is available
     */
    bool IsAvailable() const { return m_Available; }

    /**
     * @brief Get property name from CRC32 ID
     * @param propertyId The CRC32 property ID
     * @return Property name, or empty string if not found
     */
    std::string GetPropertyName(uint32_t propertyId) {
        if (!m_Available || !m_pfnGetPropertyName) {
            return "";
        }

        StringView result = m_pfnGetPropertyName(propertyId);
        if (result.Data && result.Size > 0) {
            return std::string(result.Data, result.Size);
        }
        return "";
    }

    /**
     * @brief Shutdown and unload the DLL
     */
    void Shutdown() {
        if (m_hModule) {
            FreeLibrary(m_hModule);
            m_hModule = nullptr;
        }
        m_pfnGetPropertyName = nullptr;
        m_Available = false;
        m_Initialized = false;
    }

private:
    ResourceLibLoader() = default;
    ~ResourceLibLoader() { Shutdown(); }

    ResourceLibLoader(const ResourceLibLoader&) = delete;
    ResourceLibLoader& operator=(const ResourceLibLoader&) = delete;

    // Function pointer type matching ResourceLib's C interface
    using GetPropertyNameFn = StringView(*)(uint32_t);

    HMODULE m_hModule = nullptr;
    GetPropertyNameFn m_pfnGetPropertyName = nullptr;
    bool m_Initialized = false;
    bool m_Available = false;
};
