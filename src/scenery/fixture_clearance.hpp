#pragma once

#include "world_art.hpp"

#include <unordered_map>

namespace relay::scenery {

// A bridge post can be fixed to its own pavement. Only a highway
// support on the median or barrier can share a motorway mounting plane.
struct FixtureMount {
    float floor;
    bool highway;
    constexpr FixtureMount(float y=-1.e6f,bool motorway=false) : floor(y),highway(motorway) {}
    static constexpr FixtureMount barrier(float y) { return {y+.25f,true}; }
};

// Temporary world-space index. A candidate is a finite segment swept by a
// radius, or a vertical post with flat ends. Slabs retain all three slopes.
class FixtureClearance {
    struct Solid {
        V3 center,right,extent;
    };
    struct Deck {
        V3 a,b,c;
        float depth,clearance;
    };
    struct Probe {
        V3 from,to;
        float radius;
        bool vertical;
        FixtureMount mount;
    };
    struct Cell {
        std::vector<unsigned> solids,decks;
    };
    std::unordered_map<std::uint64_t,Cell> cells_;
    std::vector<Solid> solids_;
    std::vector<Deck> decks_;
    std::vector<Probe> reservations_;
    std::size_t nextObstacle_{},nextBuilding_{};
    unsigned sampled_{},avoided_{};

    void solid(V3 center,V3 right,V3 extent);
    void sync(const WorldArt& world);
    bool overlaps(const Probe& probe,bool decksOnly=false) const;

public:
    void prepare(const CityLayout& city);
    void slab(V3 a,V3 b,V3 c,V3 d,float depth,float clearance=0.f);
    bool fits(const WorldArt& world,V3 from,V3 to,float radius,FixtureMount mount,bool vertical);
    bool proxyFits(V3 from,V3 to,float radius) const {
        return !overlaps({from,to,radius,false,{}},true);
    }
    void reserve(V3 from,V3 to,float radius,bool vertical,FixtureMount mount={});
    void finish(WorldArt& world);
};

} // namespace relay::scenery
