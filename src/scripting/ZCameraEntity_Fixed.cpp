#pragma once

// A direct map of the camera memory for Hitman 3 (Current Version)
// Based on manual scan results: NearZ=0x30, FarZ=0x34, BaseFOV=0x160, MatrixY=0x178
struct ZCameraEntity_Fixed {
    // ---------------------------------------------------------
    // 0x00 - 0x30: Skip unknown header data
    // ---------------------------------------------------------
    unsigned char _pad0[0x30]; 

    // ---------------------------------------------------------
    // 0x30: Clipping Planes
    // ---------------------------------------------------------
    float m_fNearZ;  // 0x30
    float m_fFarZ;   // 0x34

    // ---------------------------------------------------------
    // 0x38 - 0x160: Skip middle section
    // Calculation: 0x160 - 0x38 = 0x128 bytes
    // ---------------------------------------------------------
    unsigned char _pad1[0x128];

    // ---------------------------------------------------------
    // 0x160: Base FOV (Settings)
    // ---------------------------------------------------------
    float m_fFov;       // 0x160
    float m_fMatrixX;   // 0x164 (Horizontal Scale)

    // ---------------------------------------------------------
    // 0x168 - 0x178: Skip to Matrix Y
    // Calculation: 0x178 - 0x168 = 0x10 bytes
    // ---------------------------------------------------------
    unsigned char _pad2[0x10];

    // ---------------------------------------------------------
    // 0x178: Vertical Projection Scale (Active FOV)
    // ---------------------------------------------------------
    float m_fMatrixY;   // 0x178
};

// Safety Check: Ensure our math is perfect. 
// If this triggers, the padding sizes above are wrong.
static_assert(offsetof(ZCameraEntity_Fixed, m_fNearZ) == 0x30, "NearZ Offset Wrong");
static_assert(offsetof(ZCameraEntity_Fixed, m_fFov)   == 0x160, "FOV Offset Wrong");
static_assert(offsetof(ZCameraEntity_Fixed, m_fMatrixY) == 0x178, "MatrixY Offset Wrong");