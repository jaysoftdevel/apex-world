#pragma once

#include "surface_maps.hpp"

namespace relay::scenery {
struct Art;
enum class PavingMix { Asphalt, Cast, Sidewalk, Kerb };

struct PavingMaps {
    jsd::Image color,normal,orm;
};

// The same casting profiles are used on both renderers. Only the microscopic
// aggregate is periodic. The shader supplies metre-scale variation in world space.
inline constexpr float aggregateMetres=3.84f;
PavingMaps makePavingMaps(PavingMix mix,int edge,const std::function<void()>& heartbeat={});
SurfaceMaps stagePaving(Art& art,PavingMix mix);
}
