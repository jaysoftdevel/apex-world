#include "city/stadium.hpp"
#include <stdexcept>
#include "spatial_index.hpp"
#include "layout_math.hpp"
#include "port.hpp"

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

    const std::array slips{
        Slip{"Hillcrest Outer Entry",341u,{-309.63f,0,2254.71f},1384.73f,-1.f,true,18u},
        Slip{"Beacon Ridge Outer Exit",347u,{-2395.88f,0,459.53f},12877.17f,-1.f,false,20u},
        Slip{"Parkside Inner South Entry",769u,{-1802.33f,0,1220.33f},13702.18f,1.f,true,23u},
        Slip{"Mill Brook Outer Exit",brookJunction,{2248.f,0,-525.f},5525.f,-1.f,false,36u},
        Slip{"Mill Brook Outer Entry",brookJunction,{2240.f,0,-616.f},6030.f,-1.f,true,36u}
    };
    for (const auto& slip:slips) addBeltwaySlip(slip);
}

// Replat the westernmost blocks against the new shoreline after the
// residential survey. IDs and connectivity survive the change of grade.
void CityLayout::formPortDistrict() {
    portGraded_=true;
    std::vector<bool> changed(junctions_.size());
    for (unsigned i=0;i<junctions_.size();++i) {
        auto& p=junctions_[i].position;
        if (p.x<=2730.f || p.z>=-2250.f) continue;
        const float dx=std::max(0.f,p.x-2850.f)*port::smooth((-p.z-2250.f)/780.f);
        const float dz=std::max(0.f,-p.z-2730.f)*port::smooth((p.x-2730.f)/650.f);
        p.x-=dx*.46f;
        p.z+=dz*.36f;
        p.y=port::grade(p.x,p.z,city_detail::terrainProfile(p.x,p.z));
        changed[i]=true;
    }
    for (auto& s:streets_) {
        if (!changed[s.junctions[0]] && !changed[s.junctions[1]]) continue;
        const auto start=junctions_[s.junctions[0]].position,end=junctions_[s.junctions[1]].position;
        s.start=start;
        s.length=s.chord=rf::flatDistance(start,end);
        s.direction=(end-start)/s.length;
        s.side={-s.direction.z,0,s.direction.x};
        s.bend(0.f,0.f,0.f,0.f);
    }
    // Widen the existing sections in place before rebuilding the spatial
    // index. Keep their published IDs, including the East Boundary crossing.
    constexpr auto& freightNodes=port::freightRoute;
    for (unsigned i=1;i<freightNodes.size();++i) {
        const auto a=freightNodes[i-1],b=freightNodes[i];
        for (auto id:junctions_[a].streets) {
            auto& s=streets_[id];
            if (s.junctions[0]!=b && s.junctions[1]!=b) continue;
            s.kind=StreetKind::Avenue;
            s.halfWidth=11.f;
            s.sidewalk=2.4f;
            s.plannedNeighborhood=true;
            for (auto node:s.junctions) {
                auto& junction=junctions_[node];
                junction.radius=std::max(junction.radius,s.halfWidth+1.65f);
                junction.sidewalk=std::max(junction.sidewalk,s.sidewalk);
            }
        }
    }
    for (auto& cell:cells_) {
        cell.roads.clear();
        cell.junctions.clear();
    }
    streetBounds_.lo=streetBounds_.hi=junctions_.front().position;
    for (unsigned id=0;id<junctions_.size();++id) indexJunction(id);
    for (unsigned id=0;id<streets_.size();++id) indexStreet(id);
}

void CityLayout::addHighlandRoads() {
    // Both pairs face the outer carriageway. Each exit precedes its
    // matching entry, leaving an uninterrupted acceleration lane.
    const std::array slips{
        Slip{"Highland Village Exit",1798u,{-1640.f,0,-2181.f},9980.f,-1.f,false,37u},
        Slip{"Highland Village Entry",1798u,{-1718.f,0,-2136.f},10610.f,-1.f,true,37u},
        Slip{"Fallow Crescent Exit",1873u,{1554.f,0,-1760.f},6710.f,-1.f,false,38u},
        Slip{"Fallow Crescent Entry",1873u,{1470.f,0,-1848.f},7340.f,-1.f,true,38u},
    };
    for (const auto& slip:slips) addBeltwaySlip(slip);
    // The local distributor crosses below the M3 to the airport parkway.
    const auto airportLink=addStreet(1917u,979u,"Terminal Link",StreetKind::Avenue,11.f,3.2f,0,true,true);
    indexStreet(airportLink);
    const std::array approaches{
        Slip{"Clover Valley Exit",1787u,{-410,0,-4200},1820.f,-1.f,false,46u,4u},
        Slip{"M4 East - Clover Valley",1787u,{-502,0,-4200},2480.f,-1.f,true,46u,4u},
        Slip{"Clover Valley Exit",1782u,{-486,0,-3988},2380.f,1.f,false,46u,4u},
        Slip{"M4 City - Clover Valley",1782u,{-433,0,-3983},1710.f,1.f,true,46u,4u},
        Slip{"Glassport Ridge Exit",1897u,{-3607,0,-3142},5350.f,-1.f,false,47u,4u},
        Slip{"M4 East - Glassport Ridge",1897u,{-3667,0,-3065},6040.f,-1.f,true,47u,4u},
        Slip{"Glassport Ridge Exit",1498u,{-3486,0,-3085},5950.f,1.f,false,47u,4u},
        Slip{"M4 City - Glassport Ridge",1498u,{-3415,0,-3157},5270.f,1.f,true,47u,4u},
        Slip{"Northstar Raceway Exit",1294u,{-1033.8f,0,2868.7f},817.f,-1.f,false,48u,5u},
        Slip{"M5 East - Northstar Raceway",1294u,{-1097.5f,0,2879.4f},1253.f,-1.f,true,48u,5u},
        Slip{"Northstar Raceway Exit",1280u,{-1110.9f,0,3296.3f},1355.f,1.f,false,48u,5u},
        Slip{"M5 North - Northstar Raceway",1728u,{-796.4f,0,3251.0f},754.f,1.f,true,48u,5u},
        Slip{"East Heights Exit",1130u,{-2808.4f,0,2366.0f},3175.f,-1.f,false,49u,5u},
        Slip{"M5 East - East Heights",1130u,{-2806.1f,0,2305.3f},3612.f,-1.f,true,49u,5u},
        Slip{"East Heights Exit",1129u,{-3060.1f,0,2299.7f},3736.f,1.f,false,49u,5u},
        Slip{"M5 North - East Heights",1129u,{-3062.9f,0,2378.1f},3222.f,1.f,true,49u,5u},
        Slip{"Airport Terminal Exit",1917u,{2103.2f,0,2316.0f},880.f,-1.f,false,50u,3u},
        Slip{"M3 West - Airport Terminal",1917u,{2191.1f,0,2345.8f},1400.f,-1.f,true,50u,3u},
        Slip{"Airport Terminal Exit",1547u,{2214.6f,0,1970.0f},1441.f,1.f,false,50u,3u},
        Slip{"M3 North - Airport Terminal",1563u,{1913.6f,0,1996.6f},759.f,1.f,true,50u,3u},
        Slip{"West Terrace Exit",1520u,{2954.5f,0,1376.8f},2173.f,-1.f,false,51u,3u},
        Slip{"M3 West - West Terrace",1744u,{2933.9f,0,1115.8f},2797.f,-1.f,true,51u,3u},
        Slip{"West Terrace Exit",1557u,{2756.8f,0,1286.5f},2627.f,1.f,false,51u,3u},
        Slip{"M3 North - West Terrace",1536u,{2723.2f,0,1621.7f},1949.f,1.f,true,51u,3u},
        Slip{"West Freight Exit",1099u,{3134,0,-1533},800.f,-1.f,false,54u,6u},
        Slip{"M6 South - West Freight",1099u,{3200,0,-1558},1490.f,-1.f,true,54u,6u},
        Slip{"West Freight Exit",998u,{3013,0,-1707},1370.f,1.f,false,54u,6u},
        Slip{"M6 West - West Freight",998u,{2959,0,-1644},720.f,1.f,true,54u,6u},
        Slip{"Southhaven Docks Exit",1595u,{2637,0,-3593},3110.f,-1.f,false,55u,6u},
        Slip{"M6 South - Southhaven Docks",1595u,{2559,0,-3610},3810.f,-1.f,true,55u,6u},
        Slip{"Southhaven Docks Exit",1596u,{2599,0,-3432},3715.f,1.f,false,55u,6u},
        Slip{"M6 West - Southhaven Docks",1596u,{2676,0,-3415},3090.f,1.f,true,55u,6u}
    };
    for (const auto& slip:approaches) addBeltwaySlip(slip);
    // Cross the southern river channel between the two stretches of Heather Knoll.
    // Append it after the ramps to preserve the published street order.
    indexStreet(addStreet(1801u,1857u,"Heather Knoll Bridge",StreetKind::Bridge,11.f,3.2f,0,true,true));

    // Keep the cargo apron open to public traffic. The two piers have
    // separate outbound and inbound legs with a return at the quay head.
    const auto node=[&](float x,float z) {
        const auto id=static_cast<unsigned>(junctions_.size());
        junctions_.push_back({{x,port::apron,z},8.f,0.f,{}});
        indexJunction(id);
        return id;
    };
    const auto link=[&](unsigned from,unsigned to,std::string_view name) {
        // Continue through the cargo terminal so heavy traffic can
        // circulate without using a residential street to turn around.
        const bool cargo=name=="Shipwright Lane" || (name=="Southhaven Quay" &&
            junctions_[from].position.z<=-3475.f && junctions_[to].position.z>=-3800.f);
        indexStreet(addStreet(from,to,name,cargo?StreetKind::Avenue:StreetKind::Local,
            cargo?11.f:7.15f,cargo?2.4f:1.8f,0,true,true));
    };
    auto last=node(3780,-3060);
    link(1591u,last,"Breakwater Way");
    const auto promenade=[&](float z) {
        const auto next=node(3780,z);
        link(last,next,"Southhaven Quay");
        last=next;
        return next;
    };
    const auto pier=[&](float z,float x,std::string_view name) {
        const auto out=promenade(z+20.f),back=promenade(z-20.f);
        const auto end=node(x,z+20.f),turn=node(x,z-20.f);
        link(out,end,name);
        link(end,turn,name);
        link(turn,back,name);
    };
    pier(-3245,4225,"North Cargo Pier");
    indexStreet(addStreet(1579u,promenade(-3475),"Customs Road",StreetKind::Avenue,11.f,2.4f,0,true,true));
    pier(-3595,4170,"South Cargo Pier");
    link(1583u,promenade(-3800),"Shipwright Lane");
    const auto corner=promenade(-3898),mid=node(3550,-3898),east=node(3236,-3898);
    link(corner,mid,"Container Terminal Road");
    link(mid,east,"Container Terminal Road");
    link(mid,1582u,"Dry Dock Street");
    link(east,1586u,"Port Authority Road");
    // Interchanges 60–67. Append after the port streets to keep road references stable.
#include "regional_access.inc"

    // Extend Fern Hill's dead end into a distributor along the stadium lots.
    // Append both pairs to preserve the published street and motorway indices.
    const auto south=static_cast<unsigned>(junctions_.size());
    junctions_.push_back({{-1914.f,city_detail::terrainProfile(-1914.f,1660.f),1660.f},10.f,1.8f,{}});
    indexJunction(south);
    link(1693u,south,"Stadium Way");
    link(south,1738u,"Stadium Drive");
    const auto gate=static_cast<unsigned>(junctions_.size());
    junctions_.push_back({{-1698.f,26.8f,1684.f},10.f,1.8f,{}});
    indexJunction(gate);
    const auto tunnel=static_cast<unsigned>(junctions_.size());
    junctions_.push_back({{-1747.f,20.f,1738.f},8.f,1.8f,{}});
    indexJunction(tunnel);
    link(1738u,tunnel,"Stadium Underpass");
    link(tunnel,gate,"Stadium Underpass");
    link(gate,853u,"Stadium Underpass");
    for (const auto& slip:std::array{
        Slip{"Stadium South Exit",south,{-1945.f,0,1598.f},14035.f,-1.f,false,stadium::interchange},
        Slip{"M40 Stadium North",1738u,{-1771.f,0,1860.f},46.f,-1.f,true,stadium::interchange},
        Slip{"Stadium North Exit",gate,{-1681.f,0,1718.f},14419.f,1.f,false,stadium::interchange},
        Slip{"M40 Stadium South",gate,{-1726.f,0,1658.f},14165.f,1.f,true,stadium::interchange}
    }) addBeltwaySlip(slip);
    // Append the missing links after the published stadium accesses.
    for (const auto& [from,to]:std::array{std::pair{1707u,1054u},std::pair{1859u,1622u}})
        indexStreet(addStreet(from,to,"Southhaven Freight Parkway",StreetKind::Avenue,11.f,2.4f,0,true,true));
}

void CityLayout::addBeltwaySlip(const Slip& slip) {
    auto foot=slip.foot;
    const auto delta=foot-junctions_[slip.junction].position;
    const auto heading=rf::normalized(V3{delta.x,0.f,delta.z});
    const auto across=rf::cross(V3{0,1,0},heading)*Highway::rampHalfWidth;
    foot.y=port::grade(foot.x,foot.z,city_detail::terrainProfile(foot.x,foot.z));
    for (const float distance:{0.f,3.f,6.f,9.f}) for (const float side:{-1.f,1.f}) {
        const auto edge=foot+heading*distance+across*side;
        foot.y=std::max(foot.y,port::grade(edge.x,edge.z,city_detail::terrainProfile(edge.x,edge.z))-distance*.024f);
    }
    // Surveyed landings on either side of the stadium underpass.
    if (slip.interchange==stadium::interchange && slip.side>0.f && !slip.entering) foot.y=31.87f;
    if (slip.interchange==stadium::interchange && slip.side>0.f && slip.entering) foot.y=30.78f;
    // Raise the landing onto the ridge shoulder before the grade flattens.
    if (slip.interchange==47u && !slip.entering && slip.side<0.f) foot.y+=2.6f;
    const auto terminal=static_cast<unsigned>(junctions_.size());
    junctions_.push_back({foot,Highway::rampHalfWidth,0.f,{}});
    const auto street=addStreet(slip.junction,terminal,slip.name,StreetKind::Local,Highway::rampHalfWidth,.75f,
        slip.entering?1:-1,!insideBeltway(junctions_[slip.junction].position),true);
    junctions_[terminal].radius=Highway::rampHalfWidth;
    indexJunction(terminal);
    indexStreet(street);
    motorwayApproaches_.push_back({street,slip.regionalRoute,slip.merge,slip.side,slip.entering,slip.interchange,true});
}

} // namespace relay
