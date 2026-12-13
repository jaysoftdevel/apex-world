#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace relay {
// Coordinates run from the left jamb or bottom sill at zero to the opposite edge at one.
struct WindowDivider {
    bool vertical;
    float position, begin, end;

    constexpr bool operator==(const WindowDivider&) const = default;
};

struct WindowLayout {
    std::array<WindowDivider,4> dividers{};
    std::size_t count{};
    float gauge;

    constexpr std::span<const WindowDivider> lines() const {
        return std::span(dividers).first(count);
    }
};

constexpr WindowDivider mullion(float x,float low=0.f,float high=1.f) { return {true,x,low,high}; }
constexpr WindowDivider transom(float y,float left=0.f,float right=1.f) { return {false,y,left,right}; }

template<class... Dividers>
constexpr WindowLayout windowLayout(float gauge,Dividers... dividers) {
    return {{dividers...},sizeof...(dividers),gauge};
}

inline constexpr unsigned originalWindowLayoutCount=20;
inline constexpr unsigned residentialWindowLayoutCount=15;
inline constexpr std::array streetWindowLayouts{
    windowLayout(.021f,transom(.65f)),                                       // hung sash
    windowLayout(.019f,mullion(.28f)),                                        // offset casement
    windowLayout(.016f,mullion(.30f),mullion(.69f)),                           // picture triptych
    windowLayout(.017f,transom(.77f),mullion(.5f,.77f)),                       // split fanlight
    windowLayout(.018f,transom(.24f),mullion(.33f,.24f),mullion(.67f,.24f)),    // fixed sill, three tall lights
    windowLayout(.019f,mullion(.50f),transom(.31f,0.f,.50f)),                  // unequal casements
    windowLayout(.017f,transom(.32f),transom(.68f),mullion(.5f,.32f,.68f)),    // three-band cottage sash
    windowLayout(.016f,mullion(.33f),mullion(.67f),transom(.33f),transom(.67f)), // divided Georgian sash
    windowLayout(.020f,transom(.81f),mullion(.36f,0.f,.81f),mullion(.73f,0.f,.81f)), // shopfront fanlight
    windowLayout(.017f,mullion(.18f),mullion(.82f),transom(.71f,.18f,.82f)),    // display bay with sidelights
    windowLayout(.024f,transom(.37f),transom(.73f)),                          // wide industrial hopper
    windowLayout(.022f,mullion(.25f),mullion(.5f),mullion(.75f),transom(.56f)), // factory grid
    windowLayout(.023f,transom(.22f),transom(.87f)),                          // curtain-wall vision band
    windowLayout(.021f,mullion(.21f),mullion(.79f),transom(.63f,.21f,.79f)),   // Chicago window
    windowLayout(.018f,transom(.34f),mullion(.26f,0.f,.34f),mullion(.65f,.34f)), // staggered office modules
    windowLayout(.021f,mullion(.15f),mullion(.55f),mullion(.85f)),              // asymmetric slab fins
    windowLayout(.020f,mullion(.38f),transom(.14f),transom(.73f,.38f)),        // operable clerestory
    windowLayout(.016f,transom(.26f),transom(.52f),transom(.79f),mullion(.68f,.26f,.79f)), // stair tower glazing
    windowLayout(.020f,mullion(.24f),transom(.20f,.24f),transom(.76f,0.f,.24f)), // screened side bay
    windowLayout(.019f,mullion(.27f,.67f),mullion(.73f,.67f),transom(.67f),transom(.22f)), // clear center with triple crown
#include "residential_window_layouts.inc"
};

static_assert([] {
    if (streetWindowLayouts.size()!=originalWindowLayoutCount+residentialWindowLayoutCount) return false;
    std::array<std::uint64_t,streetWindowLayouts.size()> topology{};
    const auto coordinate=[](float value) { return std::uint32_t(value*1000.f+.5f); };
    for (std::size_t i=0;i<streetWindowLayouts.size();++i) {
        const auto& layout=streetWindowLayouts[i];
        std::uint64_t fingerprint=0;
        for (const auto& line:layout.lines()) {
            if (!(line.position>0.f && line.position<1.f && line.begin>=0.f &&
                line.end<=1.f && line.begin<line.end)) return false;
            const auto code=(std::uint32_t(line.vertical)<<30u)|(coordinate(line.position)<<20u)|
                (coordinate(line.begin)<<10u)|coordinate(line.end);
            // Mix each divider before summing so declaration order has no effect.
            const auto mixed=std::uint64_t(code)*0x9e3779b97f4a7c15ull;
            fingerprint+=(mixed^(mixed>>31u))*0xbf58476d1ce4e5b9ull;
        }
        topology[i]=fingerprint;
    }
    std::sort(topology.begin(),topology.end());
    return std::adjacent_find(topology.begin(),topology.end())==topology.end();
}());
}
