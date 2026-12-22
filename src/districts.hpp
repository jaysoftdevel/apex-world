#pragma once

#include "track.hpp"

#include <array>
#include <cstddef>
#include <string_view>
#include <span>

namespace relay {

struct MapDistrict {
    std::string_view name;
    V3 position;
    Color ink;

    constexpr Color tint(float opacity) const { return {ink.r,ink.g,ink.b,opacity}; }
};

// Survey positions in the driving coordinate system (+Z north, +X west).
// These anchors position map bookmarks. District membership follows the road network.
inline constexpr std::array mapDistricts{
    MapDistrict{"WESTBANK",        {-1280,0,132},    {.38f,.76f,1.f}},
    MapDistrict{"EXCHANGE",        {-775,0,180},     {1.f,.54f,.31f}},
    MapDistrict{"NORTH QUARTER",   {-530,0,1080},    {.86f,.52f,.96f}},
    MapDistrict{"CIVIC CENTER",    {219,0,468},      {.31f,.90f,.83f}},
    MapDistrict{"EASTBANK",        {900,0,102},      {.81f,.65f,1.f}},
    MapDistrict{"ORCHARDS",        {455,0,-1392},    {.67f,.90f,.40f}},
    MapDistrict{"EAST FIELDS",     {1126,0,547},     {1.f,.74f,.35f}},
    MapDistrict{"HIGHRIDGE",       {-200,0,2495},    {.33f,.82f,.68f}},
    MapDistrict{"GLASSHOUSE",      {2595,0,480},     {.42f,.66f,.98f}},
    MapDistrict{"GRANARY",         {225,0,-3350},    {1.f,.69f,.28f}},
    MapDistrict{"BEACON RIDGE",    {-2920,0,470},    {1.f,.66f,.47f}},
    MapDistrict{"THE GLASS",       {-242,0,936},     {.57f,.78f,1.f}},
    MapDistrict{"SOUTHHAVEN",      {3550,0,-3380},   {.26f,.84f,.94f}},
    MapDistrict{"GLASSPORT RIDGE", {-3310,0,-3480},  {.77f,.58f,1.f}},
    MapDistrict{"AIRPORT",         {3010,0,3210},    {.43f,.88f,.95f}},
    MapDistrict{"NORTHSTAR",       {-1770,0,3980},   {1.f,.58f,.39f}},
    MapDistrict{"CEDAR PASS",      {-2670,0,-1620},  {.34f,.85f,.63f}},
    MapDistrict{"EAST MILL",       {2410,0,-1870},   {.99f,.52f,.66f}},
    MapDistrict{"SLATE HILLS",     {-3500,0,3010},   {.48f,.65f,1.f}}
};

enum class DistrictSource { Motorway, Street, Verge };
struct DistrictBorder {
    V3 a,b;
    unsigned left,right;
    DistrictSource source;
    unsigned road;
    float xAt(float z) const;
};
struct DistrictStrip {
    std::array<V3,4> points;
    unsigned district;
    bool intersects(V3 center,float halfWidth,float halfHeight) const {
        return center.z+halfHeight>=points[0].z && center.z-halfHeight<=points[2].z &&
               center.x+halfWidth>=std::min(points[0].x,points[3].x) &&
               center.x-halfWidth<=std::max(points[1].x,points[2].x);
    }
};
std::span<const DistrictBorder> districtBorders();
std::span<const DistrictStrip> districtStrips();
unsigned districtAt(V3 position);
bool nearDistrict(V3 position,unsigned id,float margin);
} // namespace relay
