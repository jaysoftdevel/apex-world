#pragma once

#include <frontier/renderer.hpp>

namespace relay::scenery {

// Keep the stable light IDs distinct from the motorway carriageway heads.
inline constexpr std::uint64_t junctionLampBase=1ull<<36;
inline constexpr std::uint64_t junctionFillBase=1ull<<37;
inline bool junctionLamp(const rf::gfx::Light& lamp) {
    return lamp.shadowId>=junctionLampBase && lamp.shadowId<2u*junctionFillBase;
}
inline bool junctionFill(const rf::gfx::Light& lamp) {
    return lamp.shadowId>=junctionFillBase && lamp.shadowId<2u*junctionFillBase;
}

} // namespace relay::scenery
