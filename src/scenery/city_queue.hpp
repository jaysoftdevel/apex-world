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
    struct Cell {
        // A step returns true once its geometry has been published.
        std::deque<std::function<bool()>> jobs;
        bool critical{};
    };
    using Grid=std::map<std::pair<int,int>,Cell>;
    Grid cells;

    template <class Build>
    void add(V3 position,Build&& build,bool critical=false) {
        addSteps(position,[build=std::forward<Build>(build)]() mutable {
            build();
            return true;
        },critical);
    }

    template <class Build>
    void addSteps(V3 position,Build&& build,bool critical=false) {
        const auto key=std::pair{int(std::floor(position.x/cellSize)),int(std::floor(position.z/cellSize))};
        auto& cell=cells[key];
        cell.critical|=critical;
        cell.jobs.emplace_back(std::forward<Build>(build));
    }

    static float distance(std::pair<int,int> cell,V3 position) {
        const float x=float(cell.first)*cellSize,z=float(cell.second)*cellSize;
        const float dx=std::max({x-position.x,0.f,position.x-x-cellSize});
        const float dz=std::max({z-position.z,0.f,position.z-z-cellSize});
        return std::hypot(dx,dz);
    }
};

} // namespace relay::scenery
