#pragma once
#include "track.hpp"
#include <algorithm>
#include <cmath>

namespace relay::stadium {
inline constexpr V3 origin{-2012.f,38.2f,1900.f};
inline constexpr unsigned interchange=68;
inline constexpr V3 mainGate{-1986.f,37.f,1641.f};

struct Pad {
    float x0,x1,z0,z1;
    float edge(V3 p) const { return std::max({x0-p.x,p.x-x1,z0-p.z,p.z-z1}); }
};
// Dimensions are shared by terrain tessellation, drive surfaces and the
// parcel reservation. The narrow throats end inside the public road edge.
inline constexpr std::array lots{
    Pad{-2137,-1896,1781,2018}, Pad{-2071,-1919,1685,1793},
    Pad{-2123,-1946,2009,2054}, Pad{-2164,-2111,1843,1960},
    Pad{-1911,-1874,1837,1910}, Pad{-2101,-2060,1744,1806},
    Pad{-1925,-1901,1745,1801}
};
inline constexpr std::array drives{
    Pad{-1994,-1978,1639,1691}, Pad{-1927,-1872,1748,1764},
    Pad{-2034,-2018,2046,2105}, Pad{-2214,-2158,1887,1902}
};
inline bool nearby(V3 p,float pad=0.f) {
    return std::abs(p.x-origin.x)<205.f+pad && std::abs(p.z-origin.z)<265.f+pad;
}
inline float edge(V3 p) {
    float d=1000.f;
    for (auto lot:lots) d=std::min(d,lot.edge(p));
    return d;
}
inline float access(V3 p) {
    float d=1000.f;
    for (auto drive:drives) d=std::min(d,drive.edge(p));
    return d;
}
inline bool reserved(V3 p,float pad=0.f) {
    return nearby(p,pad) && std::min(edge(p),access(p))<pad;
}
} // namespace relay::stadium
