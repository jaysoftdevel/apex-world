#pragma once

#include "art.hpp"

namespace relay::scenery {

// Linear primary ratios. stripLight normalizes them to unit luminance,
// so the spectrum can change without altering a junction's lux budget.
struct StreetOptic {
    Finish glass;
    Color spectrum;

    gfx::Material diffuser(const Art& art) const {
        auto material=art.finish[glass];
        // A little neutral scatter in the cover, but keep the emitter and
        // its reflected image at the same end of the colour spectrum.
        material.emissive={.28f+1.81f*spectrum.r,.28f+1.81f*spectrum.g,.28f+1.81f*spectrum.b,1.f};
        return material;
    }
};

inline constexpr StreetOptic streetOptic(District district,bool crossing,bool airportRoad) {
    if (airportRoad) return {NeutralDiffuser,{1.f,.84f,.67f,1.f}};
    if (crossing) {
        // Broad white LED cross-lighting separates a crossing from the
        // warmer approach lamps. Avoid primary colours near signals.
        if (district==District::Orchard) return {NeutralDiffuser,{1.f,.81f,.56f,1.f}};
        if (district==District::Eastbank) return {CoolDiffuser,{.62f,.91f,1.f,1.f}};
        return {CoolDiffuser,{.67f,.83f,1.f,1.f}};
    }
    switch (district) {
    case District::Westbank: return {WarmDiffuser,{1.f,.52f,.22f,1.f}};
    case District::Foundry:  return {WarmDiffuser,{1.f,.41f,.13f,1.f}};
    case District::Civic:    return {NeutralDiffuser,{1.f,.78f,.51f,1.f}};
    case District::Eastbank: return {CoolDiffuser,{.56f,.76f,1.f,1.f}};
    case District::Orchard:  return {WarmDiffuser,{1.f,.47f,.17f,1.f}};
    }
    return {NeutralDiffuser,{1.f,.9f,.8f,1.f}};
}

} // namespace relay::scenery
