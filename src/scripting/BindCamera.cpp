#include "ScriptBridge.h" // Ensure the struct above is visible
#include <cmath>
#include <ZCameraEntity_Fixed.h>

void BindCameraModule(sol::table& root) {
    Logger::Info("Binding Camera Module (Fixed Layout)...");

    // We bind the FIXED struct, not the broken SDK class
    root.new_usertype<ZCameraEntity_Fixed>("ZCameraEntity",
        sol::no_constructor,

        // --- Direct Variable Access ---
        // Sol2 automatically handles the pointers. 
        // This is 10x faster and cleaner than manual casting.
        
        "NearZ", &ZCameraEntity_Fixed::m_fNearZ,
        "FarZ",  &ZCameraEntity_Fixed::m_fFarZ,
        "Fov",   &ZCameraEntity_Fixed::m_fFov,    // The Base FOV (0x160)

        // --- Matrix Helpers ---
        "GetMatrixY", &ZCameraEntity_Fixed::m_fMatrixY,
        
        // Custom Setter for Degrees
        "SetFovDegrees", [](ZCameraEntity_Fixed* self, float degrees) {
             float rad = degrees * (3.14159f / 180.0f);
             float scaleY = 1.0f / std::tan(rad / 2.0f);
             
             self->m_fMatrixY = scaleY;
             self->m_fMatrixX = scaleY / 1.7777f; // Maintain 16:9 Aspect
        },

        "__tostring", [](ZCameraEntity_Fixed* self) {
            return fmt::format("ZCameraEntity_Fixed (Ptr: {:p})", (void*)self);
        }
    );

    // --- The Cast ---
    auto camera_ns = root["Camera"].get_or_create<sol::table>();
    camera_ns.set_function("GetCurrent", []() -> ZCameraEntity_Fixed* {
        if (!Functions::GetCurrentCamera) return nullptr;
        
        // We get a 'void*' or 'ZCameraEntity*' from SDK.
        // We Force-Cast it to our Fixed Map.
        return reinterpret_cast<ZCameraEntity_Fixed*>(Functions::GetCurrentCamera->Call());
    });
}