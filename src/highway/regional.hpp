#pragma once

#include "highway.hpp"

namespace relay::regional {
// Survey coordinates in metres. +Z points north and -X east on the full map.
struct Route {
    unsigned number,junction;
    std::string_view name;
    float from,to,firstRun,lastRun;
    std::span<const V3> bends;
};
inline constexpr V3 highland[]{{-410,0,-4130},{-1930,0,-4260},{-2800,0,-4040},
    {-3380,0,-3440},{-3930,0,-2450},{-4100,0,-1530}};
inline constexpr V3 northstar[]{{-1550,0,3160},{-2510,0,3100},{-2930,0,2550}};
inline constexpr V3 airport[]{{2140,0,2200},{2700,0,2070},{2870,0,1430}};
inline constexpr V3 docks[]{{3330,0,-1690},{3400,0,-2240},{3200,0,-3070},
    {2710,0,-3530},{1970,0,-3580}};
inline constexpr Route routes[]{
    {4,40,"M4 Highland Pass",8452.92f,11570,1460,1190,highland},
    {5,42,"M5 Northstar",940,13270,960,900,northstar},
    {3,44,"M3 Airport Express",2890,4240,620,720,airport},
    {6,52,"M6 Portway",6300,7580,910,1210,docks}
};
}
