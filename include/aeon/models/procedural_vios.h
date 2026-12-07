#pragma once
// ============================================================================
//  procedural_vios.h - Toyota Vios (XP90) procedural lofted car mesh builder.
// ============================================================================

#include <array>

#include "aeon/core/aeon_layout.h"
#include "aeon/core/mesh_data.h"

namespace car {

constexpr float X_REAR = -AeonLayout::CAR_LENGTH_M * AeonLayout::GEOMETRY_HALF_RATIO;
constexpr float X_FRONT = AeonLayout::CAR_LENGTH_M * AeonLayout::GEOMETRY_HALF_RATIO;
constexpr float AXLE_X = AeonLayout::CAR_WHEELBASE_M * AeonLayout::GEOMETRY_HALF_RATIO;
constexpr float TRACK_Z = AeonLayout::CAR_TRACK_WIDTH_M * AeonLayout::GEOMETRY_HALF_RATIO;
constexpr float WHEEL_R = AeonLayout::CAR_WHEEL_RADIUS_M;

struct WheelSite {
    vec3 center;
    bool front;
    bool mirror;
};

Mesh buildBody();
Mesh buildWheel();
Mesh buildLiner();
std::array<WheelSite, 4> wheelSites();
Mesh buildCarBody();
Mesh buildCar();

const char* matName(int m);
bool writeOBJ(const Mesh& m, const char* path);

} // namespace car
