#pragma once

#include "art.hpp"

namespace relay::scenery {

struct TerrainSurface {
    Finish finish;
    Mesh vertices,fineVertices;
    gfx::IndexedTriangles indexed,fineIndexed;
    V3 low,high;
    std::vector<V3> manholeVents;
};

struct TerrainTile {
    unsigned tile{};
    std::vector<TerrainSurface> surfaces;
};

void terrain(Art& art,const CityLayout& city);
void uploadTerrainSurface(Art& art,TerrainSurface& surface);

} // namespace relay::scenery
