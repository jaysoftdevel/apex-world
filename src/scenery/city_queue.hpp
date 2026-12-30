#pragma once

#include "geometry.hpp"
#include "terrain.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <frontier/culling.hpp>
#include <functional>
#include <map>
#include <utility>

namespace relay::scenery {

struct CityVisuals {
    static constexpr float cellSize=106.f;
    static constexpr float startupRadius=CityBuild::entryRadius;
    struct Cell {
        std::deque<std::function<void()>> jobs;
        std::deque<std::function<TerrainTile()>> terrain;
        bool critical{};
    };
    using Grid=std::map<std::pair<int,int>,Cell>;
    Grid cells;

    template <class Build>
    void add(V3 position,Build&& build,bool critical=false) {
        auto& cell=cells[cellAt(position)];
        cell.critical|=critical;
        cell.jobs.emplace_back(std::forward<Build>(build));
    }

    template <class Build>
    void addTerrain(V3 position,Build&& build) {
        auto& cell=cells[cellAt(position)];
        cell.critical=true;
        cell.terrain.emplace_back(std::forward<Build>(build));
    }

    static std::pair<int,int> cellAt(V3 position) {
        return {int(std::floor(position.x/cellSize)),int(std::floor(position.z/cellSize))};
    }

    static float distanceSquared(std::pair<int,int> cell,V3 position) {
        const float x=float(cell.first)*cellSize,z=float(cell.second)*cellSize;
        const float dx=std::max({x-position.x,0.f,position.x-x-cellSize});
        const float dz=std::max({z-position.z,0.f,position.z-z-cellSize});
        return dx*dx+dz*dz;
    }

    static float distance(std::pair<int,int> cell,V3 position) {
        return std::sqrt(distanceSquared(cell,position));
    }

    static bool intersects(std::pair<int,int> cell,float height,const rf::CullingFrustum& guard) {
        constexpr float halfCell=.5f*cellSize;
        constexpr int horizontalPlanes=0b000011;
        const auto [x,z]=cell;
        // Look ahead at the tile footprint regardless of street level and bridge height.
        const rf::VisibilityBounds footprint{{(float(x)+.5f)*cellSize,height,(float(z)+.5f)*cellSize},
            {halfCell,0.f,halfCell}};
        return guard.clip(footprint,horizontalPlanes)!=rf::CullingFrustum::outside;
    }
};

} // namespace relay::scenery
