#include <sol/sol.hpp>
#include <Functions.h>
#include <Logging.h>
#include <cmath>
#include <optional>

// -------------------------------------------------------------------------
// RULE 1 & 5: CONFIGURATION & DYNAMIC OFFSETS
// -------------------------------------------------------------------------
struct CameraConfig {
    bool IsInitialized = false;
    
    // Default to "Unknown" (-1)
    int OffsetNearZ = -1;
    int OffsetFarZ = -1;
    int OffsetFov = -1;
    int OffsetMatrixY = -1;

    // RULE 3: VALIDATION CONSTANTS
    const float MinFov = 0.1f;    // ~5 degrees
    const float MaxFov = 3.1f;    // ~177 degrees
    const float MinNearZ = 0.001f;
    const float MaxFarZ = 50000.0f;
};

// Global config instance
static CameraConfig g_Config;

// -------------------------------------------------------------------------
// RULE 2: DISCOVERY (Scanning at Runtime)
// -------------------------------------------------------------------------
// We try to find the offsets automatically so we don't need to recompile
// when the game updates.
void DiscoverOffsets(void* rawCameraPtr) {
    if (g_Config.IsInitialized) return;
    if (!rawCameraPtr) return;

    Logger::Info("[CameraSystem] Starting Heuristic Scan...");
    const auto base = static_cast<char*>(rawCameraPtr);

    // Scan the first 1024 bytes of the object
    for (int i = 0; i < 1024; i += 4) {
        float val = *reinterpret_cast<float*>(base + i);

        // HEURISTIC 1: Find NearZ (Usually 0.1 or 0.01)
        // We assume FarZ follows immediately after (val + 4 bytes)
        if (g_Config.OffsetNearZ == -1) {
            if (val >= 0.01f && val <= 0.5f) {
                float nextVal = *reinterpret_cast<float*>(base + i + 4);
                // Check if the next value looks like FarZ (Large number)
                if (nextVal > 1000.0f && nextVal < 100000.0f) {
                    g_Config.OffsetNearZ = i;
                    g_Config.OffsetFarZ = i + 4;
                    Logger::Info("[CameraSystem] Found Clip Planes at 0x{:X}", i);
                }
            }
        }

        // HEURISTIC 2: Find Base FOV (0.7854 / 45deg is standard default)
        // We look for the "Config" variable, which is usually stable
        if (g_Config.OffsetFov == -1) {
            // Tolerance check for PI/4 (45 degrees)
            if (std::abs(val - 0.785398f) < 0.001f) {
                g_Config.OffsetFov = i;
                Logger::Info("[CameraSystem] Found Base FOV at 0x{:X}", i);
            }
        }
    }

    // HEURISTIC 3: Find MatrixY (Projection Scale)
    // If we haven't found it, we can calculate it from the FOV we just found
    if (g_Config.OffsetFov != -1 && g_Config.OffsetMatrixY == -1) {
         // This is harder to heuristic scan because it changes.
         // For now, let's assume the relative distance we found earlier (FOV + 0x18)
         // OR we could scan for values near 1.0 / tan(fov/2)
         // Falling back to known relative offset if scan fails:
         g_Config.OffsetMatrixY = g_Config.OffsetFov + 0x18; 
    }

    // Mark as initialized only if we found the critical stuff
    if (g_Config.OffsetFov != -1) {
        g_Config.IsInitialized = true;
        Logger::Info("[CameraSystem] Discovery Complete. System Ready.");
    } else {
        Logger::Error("[CameraSystem] Discovery Failed! Could not identify camera structure.");
    }
}

// -------------------------------------------------------------------------
// RULE 4: THIN ACCESS WRAPPER (The Safe Interface)
// -------------------------------------------------------------------------
class CameraWrapper {
    void* m_Ptr;

public:
    explicit CameraWrapper(void* ptr) : m_Ptr(ptr) {
        // Run discovery on the first valid pointer we ever see
        if (!g_Config.IsInitialized && ptr) {
            DiscoverOffsets(ptr);
        }
    }

    // RULE 3: VALIDATE POINTER AND DATA
    [[nodiscard]] bool IsValid() const {
        if (!m_Ptr || !g_Config.IsInitialized) return false;

        // Extra Sanity Check: Read NearZ and ensure it's still sane
        // This protects us if the pointer points to freed memory
        float nz = GetNearZ();
        if (nz < g_Config.MinNearZ || nz > 10.0f) return false;

        return true;
    }

    [[nodiscard]] float GetNearZ() const {
        if (!m_Ptr || g_Config.OffsetNearZ == -1) return -1.0f;
        return *reinterpret_cast<float*>(static_cast<char *>(m_Ptr) + g_Config.OffsetNearZ);
    }

    [[nodiscard]] float GetFarZ() const {
         if (!m_Ptr || g_Config.OffsetFarZ == -1) return -1.0f;
         return *reinterpret_cast<float*>(static_cast<char *>(m_Ptr) + g_Config.OffsetFarZ);
    }

    [[nodiscard]] float GetFov() const {
        if (!IsValid()) return -1.0f;
        // Read from the dynamically discovered offset
        float val = *reinterpret_cast<float*>(static_cast<char *>(m_Ptr) + g_Config.OffsetFov);
        
        // Sanity Check the value
        if (val < g_Config.MinFov || val > g_Config.MaxFov) return -1.0f;
        return val;
    }

    void SetFov(float val) {
        // RULE 3: Validate Inputs
        if (!IsValid()) return;
        if (val < g_Config.MinFov) val = g_Config.MinFov;
        if (val > g_Config.MaxFov) val = g_Config.MaxFov;

        // Write to Base FOV
        *reinterpret_cast<float*>((char*)m_Ptr + g_Config.OffsetFov) = val;

        // Update Matrix (The "Hard" override) if we know where it is
        if (g_Config.OffsetMatrixY != -1) {
            float scaleY = 1.0f / std::tan(val / 2.0f);
            *reinterpret_cast<float*>((char*)m_Ptr + g_Config.OffsetMatrixY) = scaleY;
             // Assuming 16:9 for simplicity, or we could find AspectRatio offset too
            *reinterpret_cast<float*>((char*)m_Ptr + (g_Config.OffsetMatrixY - 0x14)) = scaleY / 1.7777f;
        }
    }
};

// -------------------------------------------------------------------------
// LUA BINDING
// -------------------------------------------------------------------------
void BindCameraModule(sol::table& root) {
    Logger::Info("Binding Camera Module...");

    // Bind the Wrapper Class
    root.new_usertype<CameraWrapper>("Camera",
        sol::no_constructor,
        "IsValid", &CameraWrapper::IsValid,
        "NearZ",   sol::property(&CameraWrapper::GetNearZ),
        "FarZ",    sol::property(&CameraWrapper::GetFarZ),
        "Fov",     sol::property(&CameraWrapper::GetFov, &CameraWrapper::SetFov)
    );

    auto camera_ns = root["Camera"].get_or_create<sol::table>();

    // RULE 6: GRACEFUL DEGRADATION
    // If the SDK returns null, or discovery fails, Lua just gets nil or an invalid object.
    // It won't crash the game.
    camera_ns.set_function("GetCurrent", []() -> std::optional<CameraWrapper> {
        if (!Functions::GetCurrentCamera) return std::nullopt;
        
        void* ptr = Functions::GetCurrentCamera->Call();
        if (!ptr) return std::nullopt;

        return CameraWrapper(ptr);
    });
}