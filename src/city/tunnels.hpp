#pragma once
#include "city_layout.hpp"
#include <algorithm>
#include <cmath>

namespace relay::tunnels {
// Endpoints refer to the published junction survey. Stationing in metres
// is shared by the road surface, the portals and the acoustic transition.
struct Plan {
    unsigned from,to;
    float portal,cut;
    std::string_view name;
};
inline constexpr Plan routes[]{
    {390,405,94.f,6.85f,"NORTH ORCHARD"},
    {343,313,96.f,6.85f,"MILL BROOK"},
    {1814,1517,104.f,6.65f,"BRACKEN"}
};
inline constexpr float slab=.55f;
inline unsigned survey(const CityStreet& s) {
    for (unsigned i=0;i<std::size(routes);++i)
        if (s.junctions[0]==routes[i].from && s.junctions[1]==routes[i].to) return i+1;
    return 0;
}
inline const Plan& plan(const CityStreet& s) { return routes[s.tunnel-1u]; }
inline float progress(const CityStreet& s,float station) {
    const float d=std::min(station,s.length-station);
    const float t=rf::clamp((d-17.f)/(plan(s).portal-17.f));
    // Parabolic vertical transitions and a constant grade in between.
    constexpr float e=.16f;
    const float v=std::min(t,1.f-t);
    const float a=(v<e?v*v/(2.f*e):v-.5f*e)/(1.f-e);
    return t<.5f?a:1.f-a;
}
inline float floor(const CityStreet& s,float station,float original) {
    return rf::mix(original,original-plan(s).cut,progress(s,station));
}
inline float enclosure(const CityLayout& city,V3 p) {
    if (p.z>490.f && p.z<3200.f && p.x<-1250.f && p.x>-3100.f) {
        const auto& network=city.highway();
        if (const auto deck=network.contact(p,1.f)) {
            const auto& section=network.sections()[deck->section];
            if (section.stadiumBranch() && p.y<deck->height+7.f) {
                const float depth=section.connector()?
                    std::min(deck->distance-section.portalStart,section.portalEnd-deck->distance):
                    deck->distance-section.portalStart;
                const float fade=rf::clamp((depth+3.f)/12.f);
                return fade*fade*(3.f-2.f*fade);
            }
        }
    }
    // Only inspect the local grid cell. Never fall back to a city-wide
    // nearest-road search when the listener is on a bridge or hillside.
    const auto* local=city.paving(p.x,p.z).street;
    if (!local || !local->tunnel) return 0.f;
    const auto& s=*local;
    const auto [along,offset]=s.project(p);
    const float level=city.streetElevation(s,along,0);
    if (std::abs(offset)>s.halfWidth+1.1f || p.y<level-1.f ||
        p.y>level+plan(s).cut-slab) return 0.f;
    const float a=rf::clamp((std::min(along,s.length-along)-plan(s).portal+3.f)/12.f);
    return a*a*(3.f-2.f*a);
}
}
