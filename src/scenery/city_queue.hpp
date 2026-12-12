#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <deque>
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
};

} // namespace relay::scenery
