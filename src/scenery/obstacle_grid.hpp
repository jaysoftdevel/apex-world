#pragma once

#include "open_world.hpp"

#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace relay::scenery {

// A broad phase for the append-only obstacle list during a placement pass.
// Keep indices, not addresses: adding a tree or a billboard can reallocate
// the list. Recheck the original oriented shape for every candidate hit.
class ObstacleGrid {
    const std::vector<WorldObstacle>& obstacles_;
    std::unordered_map<std::uint64_t,std::vector<std::size_t>> cells_;
    std::size_t indexed_{};

    static int cell(float position) { return int(std::floor(position/32.f)); }
    static std::uint64_t key(int x,int z) {
        return (std::uint64_t(std::uint32_t(x))<<32) | std::uint32_t(z);
    }

    void sync() {
        for (;indexed_<obstacles_.size();++indexed_) {
            const auto& item=obstacles_[indexed_];
            // Conservative at any yaw, including a rounding guard at cell edges.
            const float reach=item.halfExtent.x+item.halfExtent.z+.01f;
            for (int x=cell(item.position.x-reach);x<=cell(item.position.x+reach);++x)
                for (int z=cell(item.position.z-reach);z<=cell(item.position.z+reach);++z)
                    cells_[key(x,z)].push_back(indexed_);
        }
    }

public:
    explicit ObstacleGrid(const std::vector<WorldObstacle>& obstacles) : obstacles_(obstacles) {}

    template<class Test>
    bool any(V3 center,float halfX,float halfZ,Test test) {
        sync();
        for (int x=cell(center.x-halfX);x<=cell(center.x+halfX);++x) {
            for (int z=cell(center.z-halfZ);z<=cell(center.z+halfZ);++z) {
                const auto found=cells_.find(key(x,z));
                if (found==cells_.end()) continue;
                for (const auto i:found->second)
                    if (test(obstacles_[i])) return true;
            }
        }
        return false;
    }
};

} // namespace relay::scenery
