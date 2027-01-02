#pragma once
#include "geometry.hpp"
#include <cstdint>
#include <span>
#include <string_view>

namespace relay::scenery::salvage {
// Packed once by tools/bake_salvage_fleet.py. No materials or objects from
// driveable vehicles are mutated, and no GLBs need to load at world startup.
struct PackedPoint {
    std::int16_t x,y,z;
    V3 unpack() const { return {.001f*x,.001f*y,.001f*z}; }
};
struct PackedFace {
    std::uint16_t i,j,k;
    std::uint8_t kind,r,g,b;
};
struct ModelMesh {
    std::span<const PackedPoint> points;
    std::span<const PackedFace> faces;
};
struct Axle { float side,height,z,radius; };
struct NpcModel {
    std::string_view stem;
    V3 size;
    Axle front,rear;
    ModelMesh nearMesh,farMesh;
};
#ifdef APEX_SALVAGE_FLEET
std::span<const NpcModel> npcFleet();
#else
// The standalone world component is also used without car-assets.
inline std::span<const NpcModel> npcFleet() { return {}; }
#endif

inline const NpcModel* npcFor(unsigned seed) {
    const auto fleet=npcFleet();
    if (fleet.empty()) return nullptr;
    return &fleet[std::size_t(random01(seed^0xb42359du)*float(fleet.size()))%fleet.size()];
}
} // namespace relay::scenery::salvage
