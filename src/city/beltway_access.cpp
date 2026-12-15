#include "spatial_index.hpp"
#include "layout_math.hpp"

namespace relay {

void CityLayout::addBeltwayInterchanges() {
    const auto node=[&](V3 p,float radius) {
        p.y=city_detail::terrainProfile(p.x,p.z);
        const auto id=static_cast<unsigned>(junctions_.size());
        junctions_.push_back({p,radius,0.f,{}});
        return id;
    };

    // Mill Brook gets a two-way distributor set clear of the motorway deck.
    // The exit diverges north of the distributor and the entrance heads south.
    const auto brookBend=node({2390.f,0,-300.f},8.f);
    const auto brookJunction=node({2298.f,0,-568.f},9.f);
    for (const auto& [from,to]:{std::pair{344u,brookBend},std::pair{brookBend,brookJunction}}) {
        const auto road=addStreet(from,to,"Mill Brook Parkway",StreetKind::Local,7.15f,1.35f,0,true,true);
        indexStreet(road);
    }
    indexJunction(brookBend);
    indexJunction(brookJunction);

    struct Slip {
        std::string_view name;
        unsigned junction;
        V3 foot;
        float merge,side;
        bool entering;
        unsigned interchange;
    };
    const std::array slips{
        Slip{"Hillcrest Outer Entry",341u,{-309.63f,0,2254.71f},1384.73f,-1.f,true,18u},
        Slip{"Beacon Ridge Outer Exit",347u,{-2395.88f,0,459.53f},12877.17f,-1.f,false,20u},
        Slip{"Parkside Inner South Entry",769u,{-1802.33f,0,1220.33f},13702.18f,1.f,true,23u},
        Slip{"Mill Brook Outer Exit",brookJunction,{2248.f,0,-525.f},5525.f,-1.f,false,36u},
        Slip{"Mill Brook Outer Entry",brookJunction,{2240.f,0,-616.f},6030.f,-1.f,true,36u}
    };
    for (const auto& slip:slips) {
        auto foot=slip.foot;
        const auto delta=foot-junctions_[slip.junction].position;
        const auto heading=rf::normalized(V3{delta.x,0.f,delta.z});
        const auto across=rf::cross(V3{0,1,0},heading)*Highway::rampHalfWidth;
        foot.y=city_detail::terrainProfile(foot.x,foot.z);
        for (const float distance:{0.f,3.f,6.f,9.f}) for (const float side:{-1.f,1.f}) {
            const auto edge=foot+heading*distance+across*side;
            foot.y=std::max(foot.y,city_detail::terrainProfile(edge.x,edge.z)-distance*.024f);
        }
        const auto terminal=static_cast<unsigned>(junctions_.size());
        junctions_.push_back({foot,Highway::rampHalfWidth,0.f,{}});
        const auto street=addStreet(slip.junction,terminal,slip.name,StreetKind::Local,Highway::rampHalfWidth,.75f,
            slip.entering?1:-1,!insideBeltway(junctions_[slip.junction].position),true);
        junctions_[terminal].radius=Highway::rampHalfWidth;
        indexJunction(terminal);
        indexStreet(street);
        motorwayApproaches_.push_back({street,0u,slip.merge,slip.side,slip.entering,slip.interchange,true});
    }
}

} // namespace relay
