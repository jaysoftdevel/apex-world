#pragma once

#include <array>
#include <span>

namespace relay {
enum class TowerMassing { Terrace, CutCorners, Oval, Blade, SplitCrown, Wedge, Lantern, RoundedShoulder, Prow, ChamferedSlab, Sail, Prism, Count };

struct TowerCorner { float x,z; };

// The points run clockwise around the usable footprint. The shell can be
// narrower than a parcel. None of these outlines extends beyond it.
namespace towerShapes {
inline constexpr std::array<TowerCorner,4> terrace{{{-.5f,.5f},{.5f,.5f},{.5f,-.5f},{-.5f,-.5f}}};
inline constexpr std::array<TowerCorner,8> chiseled{{{-.30f,.50f},{.32f,.50f},{.50f,.32f},{.50f,-.31f},
    {.31f,-.50f},{-.31f,-.50f},{-.50f,-.31f},{-.50f,.30f}}};
inline constexpr std::array<TowerCorner,12> oval{{{-.25f,.433f},{0.f,.50f},{.25f,.433f},{.433f,.25f},{.50f,0.f},
    {.433f,-.25f},{.25f,-.433f},{0.f,-.50f},{-.25f,-.433f},{-.433f,-.25f},{-.50f,0.f},{-.433f,.25f}}};
inline constexpr std::array<TowerCorner,4> blade{{{-.32f,.50f},{.50f,.50f},{.32f,-.50f},{-.50f,-.50f}}};
inline constexpr std::array<TowerCorner,8> split{{{-.42f,.50f},{.41f,.50f},{.50f,.36f},{.50f,-.36f},
    {.41f,-.50f},{-.42f,-.50f},{-.50f,-.36f},{-.50f,.36f}}};
inline constexpr std::array<TowerCorner,6> wedge{{{-.50f,.48f},{.16f,.50f},{.50f,.34f},{.50f,-.10f},
    {.06f,-.50f},{-.50f,-.47f}}};
inline constexpr std::array<TowerCorner,6> lantern{{{-.43f,.50f},{.31f,.50f},{.50f,.23f},
    {.37f,-.50f},{-.25f,-.50f},{-.50f,-.24f}}};
// Asymmetric waterfront towers. Outlines are shared with the resident
// skyline silhouettes, the full facade and the setback roof slabs.
inline constexpr std::array<TowerCorner,5> prow{{{-.50f,.20f},{-.08f,.50f},{.50f,.11f},
    {.41f,-.50f},{-.42f,-.47f}}};
inline constexpr std::array<TowerCorner,6> chamferedSlab{{{-.50f,.49f},{.20f,.50f},{.50f,.17f},
    {.49f,-.50f},{-.29f,-.47f},{-.50f,-.22f}}};
inline constexpr std::array<TowerCorner,12> sail{{{-.50f,.04f},{-.44f,.29f},{-.28f,.45f},
    {-.04f,.5f},{.21f,.45f},{.39f,.32f},{.50f,.09f},{.48f,-.22f},
    {.37f,-.43f},{.21f,-.50f},{-.32f,-.49f},{-.46f,-.36f}}};
inline constexpr std::array<TowerCorner,7> prism{{{-.49f,.43f},{.12f,.50f},{.50f,.29f},{.38f,-.23f},
    {.13f,-.50f},{-.24f,-.45f},{-.50f,-.18f}}};
inline constexpr std::array<TowerCorner,16> roundedShoulder{{{-.20f,.479f},{.05f,.50f},{.29f,.449f},
    {.43f,.337f},{.49f,.174f},{.50f,-.019f},{.46f,-.231f},{.33f,-.394f},
    {.129f,-.48f},{-.13f,-.496f},{-.331f,-.432f},{-.443f,-.302f},
    {-.495f,-.103f},{-.479f,.116f},{-.429f,.301f},{-.328f,.418f}}};
}

constexpr std::span<const TowerCorner> towerOutline(TowerMassing massing) {
    using namespace towerShapes;
    switch (massing) {
    case TowerMassing::Terrace: return terrace;
    case TowerMassing::CutCorners: return chiseled;
    case TowerMassing::Oval: return oval;
    case TowerMassing::Blade: return blade;
    case TowerMassing::SplitCrown: return split;
    case TowerMassing::Wedge: return wedge;
    case TowerMassing::Lantern: return lantern;
    case TowerMassing::RoundedShoulder: return roundedShoulder;
    case TowerMassing::Prow: return prow;
    case TowerMassing::ChamferedSlab: return chamferedSlab;
    case TowerMassing::Sail: return sail;
    case TowerMassing::Prism: return prism;
    case TowerMassing::Count: break;
    }
    return terrace;
}

constexpr TowerMassing towerMassing(unsigned seed) {
    if (seed/409u%9u==2u) return TowerMassing::Sail;
    if (seed/409u%9u==6u) return TowerMassing::Prism;
    if (seed/593u%8u==3u) return TowerMassing::RoundedShoulder;
    const auto original=TowerMassing((seed/311u)%unsigned(TowerMassing::RoundedShoulder));
    // Preserve towers with a bespoke crown and vary the simpler outlines.
    if (original==TowerMassing::Terrace && seed%3u!=0u) return TowerMassing::Prow;
    if (original==TowerMassing::CutCorners && seed%2u) return TowerMassing::ChamferedSlab;
    return original;
}

constexpr bool curvedTower(TowerMassing massing) {
    return massing==TowerMassing::Sail || massing==TowerMassing::Oval || massing==TowerMassing::RoundedShoulder;
}

// A common tilted roof plane keeps the luminous edge and skyline in register.
constexpr bool sweptRoof(TowerMassing massing) {
    return massing==TowerMassing::Sail || massing==TowerMassing::Prism;
}
constexpr float roofRise(TowerMassing massing,TowerCorner point) {
    return massing==TowerMassing::Sail?8.5f+10.f*point.x:7.8f-6.9f*point.z-2.f*point.x;
}
inline constexpr float roundedCrownWidth=.57f,roundedCrownDepth=.65f;
inline constexpr float roundedCrownBottom=2.40f,roundedCrownTop=6.35f;

constexpr TowerCorner towerCornerTangent(std::span<const TowerCorner> corners,std::size_t edge) {
    const auto previous=corners[(edge+corners.size()-1u)%corners.size()];
    const auto next=corners[(edge+1u)%corners.size()];
    return {next.x-previous.x,next.z-previous.z};
}

static_assert([] {
    for (unsigned i=0;i<unsigned(TowerMassing::Count);++i) {
        const auto points=towerOutline(TowerMassing(i));
        for (std::size_t edge=0;edge<points.size();++edge) {
            const auto a=points[edge],b=points[(edge+1)%points.size()],c=points[(edge+2)%points.size()];
            const float winding=(b.x-a.x)*(c.z-b.z)-(b.z-a.z)*(c.x-b.x);
            const float edgeSide=a.x*b.z-a.z*b.x;
            if (a.x<-.5f || a.x>.5f || a.z<-.5f || a.z>.5f || !(winding<0.f))
                return false;
            if (!(edgeSide<0.f)) return false;
        }
    }
    return true;
}());
}
