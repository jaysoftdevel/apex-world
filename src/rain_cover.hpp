#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace relay {

// Static, world-space rain catchers. Build alongside structural geometry,
// independently of camera culling, streaming, LOD and sunlight direction.
// Each cell retains every deck, including ramps crossing above other roads.
class RainCover {
    static constexpr float cellSize=16.f;
    struct Triangle {
        V3 origin,edge1,edge2;
        float inverseArea;
        std::array<float,3> insetScale;
    };
    std::vector<Triangle> triangles_;
    std::unordered_map<std::uint64_t,std::vector<unsigned>> cells_;

    static int cell(float x) { return int(std::floor(x/cellSize)); }
    static std::uint64_t key(int x,int z) {
        return (std::uint64_t(std::uint32_t(x))<<32u)|std::uint32_t(z);
    }
    static float cross(V3 a,V3 b) { return a.x*b.z-a.z*b.x; }

    void add(V3 a,V3 b,V3 c) {
        const auto ab=b-a,ac=c-a;
        const float area=cross(ab,ac);
        if (std::abs(area)<1.e-6f) return;
        const auto scale=[&](V3 p,V3 q) { return rf::flatDistance(p,q)/std::abs(area); };
        const auto id=static_cast<unsigned>(triangles_.size());
        triangles_.push_back({a,ab,ac,1.f/area,{scale(a,c),scale(a,b),scale(b,c)}});
        const int west=cell(std::min({a.x,b.x,c.x})),east=cell(std::max({a.x,b.x,c.x}));
        const int south=cell(std::min({a.z,b.z,c.z})),north=cell(std::max({a.z,b.z,c.z}));
        for (int z=south;z<=north;++z) for (int x=west;x<=east;++x)
            cells_[key(x,z)].push_back(id);
    }

public:
    void addQuad(V3 a,V3 b,V3 c,V3 d) {
        add(a,b,c);
        add(a,c,d);
    }
    void addRoof(V3 center,V3 halfAxis,V3 halfAcross) {
        addQuad(center-halfAxis-halfAcross,center+halfAxis-halfAcross,
                center+halfAxis+halfAcross,center-halfAxis+halfAcross);
    }

    // Test the footprint and local slope. Margin expands edges for a
    // stretched billboard or glass panel which overlaps more than one cell.
    bool blocks(V3 point,float margin=0.f) const {
        // A two-millimetre guard absorbs seam roundoff at kilometre-scale coordinates.
        margin+=.002f;
        const int west=cell(point.x-margin),east=cell(point.x+margin);
        const int south=cell(point.z-margin),north=cell(point.z+margin);
        for (int z=south;z<=north;++z) for (int x=west;x<=east;++x) {
            const auto group=cells_.find(key(x,z));
            if (group==cells_.end()) continue;
            for (const auto id:group->second) {
                const auto& t=triangles_[id];
                const auto d=point-t.origin;
                const float u=cross(d,t.edge2)*t.inverseArea;
                const float v=cross(t.edge1,d)*t.inverseArea;
                if (u < -margin*t.insetScale[0]-1.e-5f || v < -margin*t.insetScale[1]-1.e-5f ||
                    u+v > 1.00001f+margin*t.insetScale[2]) continue;
                if (d.y<=u*t.edge1.y+v*t.edge2.y+.002f) return true;
            }
        }
        return false;
    }
};

} // namespace relay
