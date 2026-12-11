#pragma once

#include <array>
#include <span>

namespace relay {
enum class TowerMassing { Terrace, CutCorners, Oval, Blade, SplitCrown, Wedge, Lantern, Count };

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
    case TowerMassing::Lantern:
    case TowerMassing::Count: return lantern;
    }
    return terrace;
}

constexpr TowerMassing towerMassing(unsigned seed) {
    return TowerMassing((seed/311u)%unsigned(TowerMassing::Count));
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
