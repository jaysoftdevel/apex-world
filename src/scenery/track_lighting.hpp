#pragma once

#include <frontier/renderer.hpp>

namespace relay::scenery {

// Permanent circuit fixtures use the street visibility index but have
// their own photometry. Keep their IDs separate from junctions and cars.
inline constexpr std::uint64_t trackLampBase=1ull<<42;
inline bool trackLamp(const rf::gfx::Light& lamp) {
    return lamp.shadowId>=trackLampBase && lamp.shadowId<2u*trackLampBase;
}

struct Art;
void addTrackSpotlight(Art&,rf::gfx::Light);

} // namespace relay::scenery
