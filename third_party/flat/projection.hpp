// MIT, see LICENSE. FlatWorld cfd4ae00b140b4892d5d4039313e441e24868509, overlay.h + overlay.cpp.
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
namespace flat {
#ifndef DQM4_HOST_TYPES
struct OverlayCamera {
    double x = 0.0, y = 0.0, z = 0.0;
    double pitch = 0.0, yaw = 0.0, roll = 0.0;
    float  fovDeg = 64.0f;
    bool   valid = false;
};

struct OverlayMonsterInfo {
    uint64_t actorKey = 0;  // Stable per-monster key for smooth screen-space tracking
    double  worldX = 0.0, worldY = 0.0, worldZ = 0.0;
    int32_t kindId = -1;
    int32_t level = 0;
    int32_t size = 0;       // 0 = S (Small), 1 = L (Large)
    int32_t lineage = 0;    // 0..7
    int32_t rank = 0;       // 0..8 (G, F, E, D, C, B, A, S, X)
    bool    seen = false;
    bool    recruited = false;
    int32_t ownedCount = 0; // Currently owned copies across Main Party + Reserve + Monster Paddock
    std::wstring name;
    std::wstring lineageName;
    std::wstring normalDrop;
    std::wstring rareDrop;
};


#else
using ::OverlayCamera;
using ::OverlayMonsterInfo;
#endif
inline bool ProjectWorldToScreen(
    const OverlayCamera& cam,
    double wx, double wy, double wz,
    float viewW, float viewH,
    float& outX, float& outY, float& outDistCm)
{
    if (!cam.valid || viewW < 100.0f || viewH < 100.0f) return false;

    const double dx = wx - cam.x;
    const double dy = wy - cam.y;
    const double dz = wz - cam.z;
    const double distSq = dx * dx + dy * dy + dz * dz;
    outDistCm = static_cast<float>(std::sqrt(distSq));

    constexpr double kDeg2Rad = 3.14159265358979323846 / 180.0;
    const double sp = std::sin(cam.pitch * kDeg2Rad);
    const double cp = std::cos(cam.pitch * kDeg2Rad);
    const double sy = std::sin(cam.yaw   * kDeg2Rad);
    const double cy = std::cos(cam.yaw   * kDeg2Rad);
    const double sr = std::sin(cam.roll  * kDeg2Rad);
    const double cr = std::cos(cam.roll  * kDeg2Rad);

    // UE5 FRotationMatrix axes (X=Forward, Y=Right, Z=Up)
    const double fwdX = cp * cy;
    const double fwdY = cp * sy;
    const double fwdZ = sp;

    const double rgtX = sr * sp * cy - cr * sy;
    const double rgtY = sr * sp * sy + cr * cy;
    const double rgtZ = -sr * cp;

    const double upX  = -(cr * sp * cy + sr * sy);
    const double upY  = cy * sr - cr * sp * sy;
    const double upZ  = cr * cp;

    const double xCam = dx * fwdX + dy * fwdY + dz * fwdZ;
    if (xCam <= 25.0) return false;

    const double yCam = dx * rgtX + dy * rgtY + dz * rgtZ;
    const double zCam = dx * upX  + dy * upY  + dz * upZ;

    double fovDeg = cam.fovDeg;
    if (fovDeg < 20.0 || fovDeg > 160.0) fovDeg = 64.0;
    const double tanHalfFov = std::tan(fovDeg * 0.5 * kDeg2Rad);
    if (tanHalfFov <= 0.001) return false;

    const double focal = (static_cast<double>(viewW) * 0.5) / tanHalfFov;
    outX = static_cast<float>(viewW * 0.5 + (yCam / xCam) * focal);
    outY = static_cast<float>(viewH * 0.5 - (zCam / xCam) * focal);

    return (outX > -180.0f && outX < viewW + 180.0f && outY > -280.0f && outY < viewH + 140.0f);
}

}
