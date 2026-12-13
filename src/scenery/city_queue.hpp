#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <deque>
#include <frontier/culling.hpp>
#include <functional>
#include <map>
#include <utility>

namespace relay::scenery {

struct CityVisuals {
    static constexpr float cellSize=106.f;
    static constexpr float startupRadius=173.f;
    struct Cell {
        // A step returns true once its geometry has been published. Loading can
        // finish a whole tile at once; driving uses the normal incremental slices.
        std::deque<std::function<bool(bool loading)>> jobs;
        bool critical{};
    };
    using Grid=std::map<std::pair<int,int>,Cell>;
    Grid cells;

    template <class Build>
    void add(V3 position,Build&& build,bool critical=false) {
        addSteps(position,[build=std::forward<Build>(build)](bool) mutable {
            build();
            return true;
        },critical);
    }

    template <class Build>
    void addSteps(V3 position,Build&& build,bool critical=false) {
        auto& cell=cells[cellAt(position)];
        cell.critical|=critical;
        cell.jobs.emplace_back(std::forward<Build>(build));
    }

    static std::pair<int,int> cellAt(V3 position) {
        return {int(std::floor(position.x/cellSize)),int(std::floor(position.z/cellSize))};
    }

    static float distance(std::pair<int,int> cell,V3 position) {
        const float x=float(cell.first)*cellSize,z=float(cell.second)*cellSize;
        const float dx=std::max({x-position.x,0.f,position.x-x-cellSize});
        const float dz=std::max({z-position.z,0.f,position.z-z-cellSize});
        return std::hypot(dx,dz);
    }

    Grid::iterator nextReadAheadCell(V3 eye,const rf::CullingFrustum& guard) {
        constexpr float reach=1500.f,halfCell=.5f*cellSize;
        constexpr int horizontalPlanes=0b000011;
        const auto [lowX,lowZ]=cellAt(eye-V3{reach,0.f,reach});
        const auto [highX,highZ]=cellAt(eye+V3{reach,0.f,reach});
        float nearest=reach*reach;
        auto best=cells.end();
        for (auto it=cells.lower_bound({lowX-1,lowZ-1});it!=cells.end() && it->first.first<=highX;++it) {
            const auto [x,z]=it->first;
            if (z<lowZ-1 || z>highZ) continue;
            // Foresee the horizontal coverage of a tile. The renderer still
            // uses the full volume and occlusion tests on its individual draws.
            const rf::VisibilityBounds footprint{{(float(x)+.5f)*cellSize,eye.y,(float(z)+.5f)*cellSize},
                {halfCell,0.f,halfCell}};
            const float distanceSquared=footprint.distanceSquared(eye);
            if (distanceSquared>nearest || guard.clip(footprint,horizontalPlanes)==rf::CullingFrustum::outside)
                continue;
            nearest=distanceSquared;
            best=it;
        }
        return best;
    }
};

} // namespace relay::scenery
