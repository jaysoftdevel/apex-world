#include "airport.hpp"
#include "city_layout.hpp"
#include "northstar.hpp"
#include "city/layout_math.hpp"
#include "city/spatial_index.hpp"

#include <limits>
#include <stdexcept>

namespace relay::airport {

namespace {
constexpr std::array southBypassAlignment{
    perimeterAlignment.front(),V3{1090,0,2125},V3{1760,0,2180},visitorApproach
};
constexpr V3 westVisitorCourt{1000,0,2476},southVisitorCourt{2445,0,2018};
}

bool Rectangle::intersects(V3 a,V3 b,float margin) const {
    float first=0.f,last=1.f;
    const auto clip=[&](float start,float delta,float lo,float hi) {
        if (std::abs(delta)<.0001f) return start>=lo && start<=hi;
        const float u=(lo-start)/delta,v=(hi-start)/delta;
        first=std::max(first,std::min(u,v));
        last=std::min(last,std::max(u,v));
        return first<=last;
    };
    return clip(a.x,b.x-a.x,west-margin,east+margin) &&
           clip(a.z,b.z-a.z,south-margin,north+margin);
}

namespace {
bool insideSite(V3 local) {
    return city_detail::inside(local,outline);
}

float perimeterDistanceSquared(V3 local) {
    float distance=std::numeric_limits<float>::max();
    for (std::size_t i=0,j=outline.size()-1u;i<outline.size();j=i++) {
        const auto a=outline[j],edge=outline[i]-a;
        const auto offset=local-a;
        const float fraction=rf::clamp((offset.x*edge.x+offset.z*edge.z)/rf::dot(edge,edge));
        const float dx=offset.x-edge.x*fraction,dz=offset.z-edge.z*fraction;
        distance=std::min(distance,dx*dx+dz*dz);
    }
    return distance;
}
}

bool contains(V3 position,float margin) {
    const auto local=toLocal(position);
    if (!siteBounds.contains(local,margin)) return false;
    const bool inside=insideSite(local);
    if (margin==0.f || (margin>0.f && inside) || (margin<0.f && !inside)) return inside;
    const bool close=perimeterDistanceSquared(local)<=margin*margin;
    return margin>0.f?close:!close;
}

bool siteIntersects(V3 from,V3 to,float margin) {
    if (!siteBounds.intersects(toLocal(from),toLocal(to),margin)) return false;
    if (contains(from,margin) || contains(to,margin)) return true;
    const auto a=toLocal(from),b=toLocal(to);
    static const auto perimeter=[] {
        std::vector<V3> points(outline.begin(),outline.end());
        points.push_back(outline.front());
        return points;
    }();
    return city_detail::nearRampRunway(a,b,std::span(&perimeter,1),margin);
}

float siteGradeDistance(V3 local) {
    constexpr float blendReach=300.f;
    if (!siteBounds.contains(local,blendReach)) return blendReach;
    return insideSite(local)?0.f:std::sqrt(perimeterDistanceSquared(local));
}

bool vehicleAccess(V3 position,bool authorized) {
    const auto local=toLocal(position);
    if (passengerPrecinct.contains(local)) return false;
    if (local.z>=airsideFenceZ && siteBounds.contains(local) && insideSite(local)) return false;
    return authorized || !accessZone.contains(local);
}

float parkingDriveWeight(V3 position) {
    const auto local=toLocal(position);
    if (local.z<2376.f || local.z>publicParkingZ-3.f || local.x<1830.f || local.x>2810.f) return 0.f;
    const float falloff=city_detail::smooth((publicParkingZ-3.f-local.z)/2.5f);
    for (const auto& garage:garages) {
        const float side=std::abs(local.x-garage.throat.center().x);
        if (side<8.5f) return city_detail::smooth((8.5f-side)/1.4f)*falloff;
    }
    return 0.f;
}

bool reservesApproach(V3 point,float margin) {
    constexpr Rectangle corridor{440,3070,1700,3545};
    if (corridor.contains(point,margin))
        for (unsigned i=1;i<approachAlignment.size();++i)
            if (city_detail::segmentDistance(point,approachAlignment[i-1u],approachAlignment[i])<=margin) return true;
    constexpr Rectangle perimeter{1035,2160,3750,3745};
    const bool nearPerimeter=!contains(point,-30.f);
    point=toLocal(point);
    if (perimeter.contains(point,margin) && nearPerimeter)
        for (unsigned i=1;i<perimeterAlignment.size();++i)
            if (city_detail::segmentDistance(point,perimeterAlignment[i-1u],perimeterAlignment[i])<=margin+6.f) return true;
    constexpr Rectangle southwest{980,2085,2395,2500};
    if (southwest.contains(point,margin+12.f)) {
        // The neighbourhood planner runs before the bypass is laid. Reserve its
        // roadbed, including the swept bends, so later grading cannot cross it.
        for (std::size_t i=1;i<southBypassAlignment.size();++i)
            if (city_detail::segmentDistance(point,southBypassAlignment[i-1u],southBypassAlignment[i])<=margin+12.f)
                return true;
        return city_detail::segmentDistance(point,perimeterAlignment.front(),westVisitorCourt)<=margin ||
            city_detail::segmentDistance(point,visitorApproach,southVisitorCourt)<=margin;
    }
    return false;
}

bool reservesParkway(V3 point,float margin) {
    constexpr Rectangle corridor{1080.f,2060.f,2625.f,2630.f};
    return corridor.contains(point,margin) &&
        (city_detail::segmentDistance(point,parkwayStart,parkwayCurveEnd)<58.f+margin ||
         city_detail::segmentDistance(point,parkwayCurveEnd,parkwayEnd)<20.f+margin ||
         rf::flatDistance(point,parkwayStart)<100.f+margin);
}

Pavement pavementAt(V3 point) {
    if (!contains(point)) return Pavement::Turf;
    point=toLocal(point);
    for (const auto& runway:runways) if (runway.pavement.contains(point)) return Pavement::Asphalt;
    for (const auto& way:taxiways) if (way.contains(point)) return Pavement::Asphalt;
    for (const auto& garage:garages)
        if (garage.building.contains(point) || garage.throat.contains(point)) return Pavement::Concrete;
    for (const auto& apron:aprons) if (apron.contains(point)) return Pavement::Concrete;
    if (galleryForecourt.contains(point) || rf::flatDistance(point,compassPlaza)<17.f)
        return Pavement::Concrete;
    return Pavement::Turf;
}

namespace {
constexpr float openPitch=rf::pi*.485f;
}

V3 Barrier::axis(float lift) const {
    const float pitch=lift*openPitch;
    return arm*std::cos(pitch)+V3{0,std::sin(pitch),0};
}

Quat Barrier::rotation(float lift) const {
    const float pitch=-lift*openPitch*.5f,yaw=std::atan2(arm.x,arm.z)*.5f;
    const float sinPitch=std::sin(pitch),cosPitch=std::cos(pitch);
    const float sinYaw=std::sin(yaw),cosYaw=std::cos(yaw);
    return {cosYaw*sinPitch,sinYaw*cosPitch,-sinYaw*sinPitch,cosYaw*cosPitch};
}

bool Barrier::requestsAccess(V3 position,float speed,float lift) const {
    const V3 fromHinge=position-hinge;
    const float across=rf::dot(fromHinge,arm);
    const float along=rf::dot(fromHinge,approach);
    if (std::abs(fromHinge.y)>2.7f || across< -1.05f || across>length+.85f) return false;
    // Keep an open barrier raised while a vehicle is near its swept path.
    return (lift>.04f && std::abs(along)<8.f) || (speed<=8.f && along>=-24.f && along<=3.f);
}

std::array<Barrier,entryBarrierCount> localEntryBarriers() {
    return {Barrier{{1165.f,grade+1.06f,controlRoadZ+.75f},{0,0,1},{1,0,0},5.7f},
            Barrier{{1176.f,grade+1.06f,controlRoadZ-.75f},{0,0,-1},{-1,0,0},5.7f},
            Barrier{{southGateX-.75f,grade+1.06f,southGateZ-5.5f},{-1,0,0},{0,0,1},5.7f},
            Barrier{{southGateX+.75f,grade+1.06f,southGateZ+5.5f},{1,0,0},{0,0,-1},5.7f}};
}

std::array<Barrier,entryBarrierCount> entryBarriers() {
    auto gates=localEntryBarriers();
    for (auto& gate:gates) {
        gate.hinge=toWorld(gate.hinge);
        gate.arm=worldDirection(gate.arm);
        gate.approach=worldDirection(gate.approach);
    }
    return gates;
}

float lampPulse(const Lamp& lamp,double seconds) {
    if (lamp.type!=LampType::Approach) return 1.f;
    constexpr double cycle=1.8;
    const double offset=double(lamp.sequence)*.095;
    const float t=static_cast<float>(std::fmod(std::fmod(seconds,cycle)+cycle-offset,cycle));
    return .94f*std::max(0.f,1.f-t/.135f)+.06f;
}

} // namespace relay::airport

namespace relay {

void CityLayout::addAirportInterchange() {
    const auto node=[&](float x,float z) {
        const auto id=static_cast<unsigned>(junctions_.size());
        junctions_.push_back({{x,city_detail::terrainProfile(x,z),z},0.f,0.f,{}});
        return id;
    };
    const auto first=static_cast<unsigned>(junctions_.size());
    const auto create=[&](V3 p){return node(p.x,p.z);};
    const auto junction=create(airport::parkwayStart);
    junctions_[junction].motorwayFork=true;
    const auto curve=create(airport::parkwayCurveEnd);
    junctions_[curve].motorwayFork=true;
    const auto straight=create(rf::mix(airport::parkwayCurveEnd,airport::parkwayEnd,.56f));
    airportParkwayEnd_=create(airport::parkwayEnd);
    const auto section=[&](unsigned from,unsigned to,bool aligned=false) {
        const auto id=addStreet(from,to,airport::parkwayName,StreetKind::Avenue,14.55f,.5f,0,true,true);
        auto& street=streets_[id];
        street.airportAccess=street.airportExpress=true;
        if (aligned) street.align({0,0,1},rf::normalized(airport::parkwayEnd-airport::parkwayCurveEnd));
        indexStreet(id);
        return id;
    };
    section(junction,curve,true);
    const auto middle=section(curve,straight);
    const float gapCenter=streets_[middle].length*.51f;
    airportMedianOpening_={middle,gapCenter-20.f,gapCenter+20.f};
    section(straight,airportParkwayEnd_);
    const auto ring=Highway::beltwayPlan();
    const auto ramp=[&](unsigned fork,std::string_view name,V3 foot,V3 mouth,float side,bool enters) {
        const auto edge=node(foot.x,foot.z);
        const auto street=addStreet(fork,edge,name,StreetKind::Local,Highway::rampHalfWidth,.75f,
            enters?1:-1,true,true);
        streets_[street].airportAccess=true;
        junctions_[edge].radius=Highway::rampHalfWidth;
        indexStreet(street);
        const auto merge=std::ranges::min_element(ring,{},[&](const HighwayStation& station) {
            return rf::flatDistance(station.center,mouth);
        });
        motorwayApproaches_.push_back({street,0u,merge->distance,side,enters,airport::interchange});
    };
    ramp(junction,"M3 Airport Eastbound Exit",{1182,0,2130},{832,0,1990},-1.f,false);
    ramp(junction,"Beltway East Entry",{1354,0,2125},{1550,0,1770},-1.f,true);
    ramp(curve,"M3 Airport Westbound Flyover",{1603,0,2275},{1954,0,1374},1.f,false);
    ramp(curve,"Beltway West Flyover",{1370,0,2300},{415,0,2023},1.f,true);
    for (unsigned id=first;id<junctions_.size();++id) indexJunction(id);
}

void CityLayout::addAirportRoads(unsigned ashFord) {
    using Access=CityStreet::AirportAccess;
    const auto node=[&](float x,float z) {
        const auto id=static_cast<unsigned>(junctions_.size());
        junctions_.push_back({{x,city_detail::terrainProfile(x,z),z},0.f,0.f,{}});
        return id;
    };
    const auto link=[&](unsigned from,unsigned to,std::string_view name,float width,float sidewalk,
        Access access,float curve=0.f) {
        const auto id=addStreet(from,to,name,StreetKind::Local,width,sidewalk,0,true,true);
        auto& street=streets_[id];
        street.airportAccess=true;
        street.access=access;
        if (curve!=0.f) street.bend(junctions_[from].radius,junctions_[to].radius,curve,0.f);
        indexStreet(id);
        return id;
    };

    const auto first=static_cast<unsigned>(junctions_.size());
    const auto localNode=[&](float x,float z) {
        const auto p=airport::toWorld({x,0.f,z});
        return node(p.x,p.z);
    };
    unsigned from=ashFord;
    constexpr std::array bows{8.f,5.f,-6.f,-5.f};
    for (unsigned i=1;i<airport::approachAlignment.size();++i) {
        const auto p=airport::approachAlignment[i];
        const auto to=node(p.x,p.z);
        link(from,to,"Airport Boulevard",6.9f,1.35f,Access::Public,bows[i-1u]);
        from=to;
    }
    // Perimeter and district streets serve local traffic. The south
    // interchange is the only motorway connection at the airport.
    const auto local=[&](unsigned a,unsigned b,std::string_view name,float bow=0.f) {
        link(a,b,name,7.15f,1.9f,Access::Public,bow);
    };
    const auto metroBypass=localNode(2450.f,2110.f);
    unsigned bypass=from;
    std::array<unsigned,airport::perimeterAlignment.size()> perimeterNodes{from};
    for (std::size_t i=1;i<airport::perimeterAlignment.size();++i) {
        const auto p=airport::perimeterAlignment[i];
        const unsigned next=i+1u==airport::perimeterAlignment.size()?airportParkwayEnd_:localNode(p.x,p.z);
        if (next==airportParkwayEnd_) {
            // The public metro frontage stays on the station side. Route
            // local traffic around it, sharing both junctions.
            link(bypass,next,"Airport Metro Access",7.75f,2.1f,Access::Public);
            local(bypass,metroBypass,"Airport Perimeter Road");
            local(metroBypass,next,"Airport Perimeter Road");
        } else local(bypass,next,"Airport Perimeter Road",i%2u?3.5f:-3.5f);
        perimeterNodes[i]=next;
        bypass=next;
    }

    // Reconnect the local streets on the former northwest raceway site.
    enum NorthDistrict : unsigned {
        UpperWest, Quickthorn, UpperCenter, UpperEast, UpperCorner, NorthBend,
        EasternJunction, NorthMarket, EastMarket, Hazelfield, DistrictCount
    };
    constexpr std::array districtPoints{
        V3{2970,0,4418}, V3{3240,0,4450}, V3{3510,0,4450}, V3{4220,0,4450},
        V3{4360,0,4415}, V3{4425,0,4300}, V3{4425,0,4100}, V3{4425,0,3795},
        V3{4436,0,3525}, V3{3485,0,4095}
    };
    static_assert(districtPoints.size()==DistrictCount);
    std::array<unsigned,DistrictCount> districtNodes{};
    for (unsigned i=0;i<districtNodes.size();++i) districtNodes[i]=node(districtPoints[i].x,districtPoints[i].z);
    local(perimeterNodes[5],districtNodes[UpperWest],"Hazelfield Lane");
    local(perimeterNodes[6],districtNodes[Hazelfield],"Hazelfield Lane");
    local(districtNodes[Hazelfield],districtNodes[UpperCenter],"Hazelfield Lane");
    for (unsigned i=1;i<=EastMarket;++i)
        local(districtNodes[i-1u],districtNodes[i],i<=NorthBend?"North Boundary Road":"East Market Road");
    local(districtNodes[EastMarket],perimeterNodes[8],"East Market Road");
    // The approach is on the west side of the new circuit. Build the
    // public ring in a single winding, with a real node at the main gate.
    constexpr std::array ringOffsets{
        V3{350,0,410},V3{456,0,303},V3{456,0,70},V3{456,0,-218},
        V3{400,0,-343},V3{272,0,-404},V3{-270,0,-404},V3{-395,0,-331},
        V3{-456,0,-193},V3{-456,0,214},V3{-393,0,351},V3{-239,0,416},
        V3{135,0,416}
    };
    std::array<unsigned,ringOffsets.size()> motorPark{};
    for (unsigned i=0;i<motorPark.size();++i) {
        const auto p=northstar::origin+ringOffsets[i];
        motorPark[i]=node(p.x,p.z);
        junctions_[motorPark[i]].position.y=northstar::origin.y;
    }
    const auto entry=motorPark[2];
    const auto gate=northstar::path(northstar::Route::Access).front();
    const auto entrance=node(gate.x,gate.z);
    junctions_[entrance].position.y=gate.y;
    link(entry,entrance,northstar::gateName,northstar::halfWidth(northstar::Route::Access),1.25f,Access::Public);

    const auto westParkingAccess=localNode(1085.f,2314.f);
    local(from,westParkingAccess,"Airport West Bypass",-3.f);
    unsigned south=westParkingAccess;
    constexpr std::array bypassBows{-6.f,12.f,6.f};
    for (std::size_t i=1;i<airport::southBypassAlignment.size();++i) {
        const auto p=airport::southBypassAlignment[i];
        const unsigned next=i+1u==airport::southBypassAlignment.size()?airportParkwayEnd_:localNode(p.x,p.z);
        local(south,next,i==1u?"Airport West Bypass":"Airport South Bypass",bypassBows[i-1u]);
        south=next;
    }
    const auto westDropoff=localNode(1552.f,airport::controlRoadZ);
    const auto parking=localNode(1850.f,airport::controlRoadZ);
    const auto east=localNode(2190.f,airport::controlRoadZ);
    const auto southAccess=localNode(airport::southGateX,airport::controlRoadZ);
    const auto p2=localNode(2513.f,airport::controlRoadZ),p3=localNode(2788.f,airport::controlRoadZ);
    const auto service=localNode(2885.f,airport::controlRoadZ);
    const auto parkingHub=localNode(airport::southGateX,airport::publicParkingZ);
    const auto parkingWest=localNode(1280.f,airport::publicParkingZ);
    const auto parkingEast=localNode(3260.f,airport::publicParkingZ);
    const auto parkingRoad=[&](unsigned a,unsigned b,std::string_view name,float curve=0.f) {
        link(a,b,name,6.6f,2.f,Access::Public,curve);
    };
    parkingRoad(westParkingAccess,parkingWest,"Airport Hotels Approach",6.f);
    const auto oneWay=[&](unsigned a,unsigned b,std::string_view name,float width,float sidewalk=0.f) {
        const auto id=link(a,b,name,width,sidewalk,Access::Public);
        streets_[id].oneWay=1;
        return id;
    };
    const auto accessLane=[&](unsigned from, float west, float east, float z, float taper,
                              std::string_view frontageName,std::string_view laneName,float width) {
        const auto exit=localNode(west-taper,airport::publicParkingZ);
        const auto entry=localNode(east+taper,airport::publicParkingZ);
        const auto farWest=localNode(west,z),farEast=localNode(east,z);
        parkingRoad(from,exit,frontageName);
        parkingRoad(exit,entry,frontageName);
        oneWay(entry,farEast,laneName,width);
        const auto through=oneWay(farEast,farWest,laneName,width,1.f);
        oneWay(farWest,exit,laneName,width);
        return std::pair{entry,through};
    };
    unsigned frontage=parkingWest;
    constexpr std::string_view hotels="Airport Hotels and Parking",longStay="Airport Long Stay Parking";
    for (const auto& site:airport::businesses) {
        if (!site.hasDriveThrough()) continue;
        if (site.building.west>airport::southGateX && frontage!=parkingHub) {
            parkingRoad(frontage,parkingHub,hotels);
            frontage=parkingHub;
        }
        frontage=accessLane(frontage,site.building.west+6.f,site.building.east-6.f,
            airport::hotelDriveZ,15.f,frontage==parkingHub?longStay:hotels,site.name,airport::hotelDriveHalfWidth).first;
    }
    const auto [eventEntry,eventLane]=accessLane(frontage,airport::eventDriveWest,airport::eventDriveEast,
        airport::eventDriveZ,18.f,longStay,airport::raceCheckInRoad,4.4f);
    airportEventLane_=eventLane;
    parkingRoad(eventEntry,parkingEast,longStay);
    const auto galleryBypass=localNode(3254.f,2304.f);
    const auto longStayCorner=localNode(3198.f,2241.f);
    parkingRoad(parkingEast,galleryBypass,"Airport Long Stay Access",3.f);
    parkingRoad(galleryBypass,longStayCorner,"Airport Long Stay Access",4.f);
    // Meet the local perimeter road squarely.
    const auto longStayTurn=localNode(airport::perimeterAlignment[14].x,2241.f);
    parkingRoad(longStayCorner,longStayTurn,"Airport Long Stay Access",-3.f);
    parkingRoad(longStayTurn,perimeterNodes[14],"Airport Long Stay Access");
    parkingRoad(airportParkwayEnd_,parkingHub,"Terminal Parking Access");
    const auto freight=[&](unsigned a,unsigned b,std::string_view name) {
        return link(a,b,name,7.2f,1.55f,Access::Freight);
    };
    freight(from,westDropoff,"Terminal Service Drive");
    freight(westDropoff,parking,"Terminal Service Drive");
    freight(parking,east,"Terminal Service Drive");
    freight(east,southAccess,"Terminal Service Drive");
    freight(southAccess,p2,"Cargo Approach");
    freight(p2,p3,"Cargo Approach");
    freight(p3,service,"Cargo Approach");
    freight(parkingHub,southAccess,"Airport South Permit Access");

    const auto arrivals=localNode(1552.f,airport::terminalDropoffZ);
    const auto departures=localNode(2190.f,airport::terminalDropoffZ);
    const auto connector=localNode(1850.f,airport::terminalDropoffZ);
    // The drop-off road runs parallel to the pedestrian concourse.
    // Each end comes back to the service loop before the bollard line.
    freight(westDropoff,arrivals,"Arrivals Approach");
    freight(arrivals,connector,"Terminal Drop-off");
    freight(connector,departures,"Terminal Drop-off");
    freight(east,departures,"Departures Approach");
    const auto cargo=localNode(2885.f,2651.f);
    const auto cargoEast=localNode(3102.f,2659.f);
    const auto cargoExit=localNode(3108.f,2516.f);
    freight(service,cargo,"Air Cargo Road");
    freight(cargo,cargoEast,"Cargo Loading Loop");
    freight(cargoEast,cargoExit,"Cargo Loading Loop");
    freight(cargoExit,service,"Cargo Loading Loop");
    const auto westVisitor=localNode(airport::westVisitorCourt.x,airport::westVisitorCourt.z);
    link(from,westVisitor,"West Viewing Court",6.35f,1.8f,Access::Public);
    const auto southVisitor=localNode(airport::southVisitorCourt.x,airport::southVisitorCourt.z);
    link(metroBypass,southVisitor,"South Visitor Court",6.35f,1.8f,Access::Public);
    for (unsigned i=0;i<motorPark.size();++i)
        local(motorPark[i],motorPark[(i+1)%motorPark.size()],northstar::loop);

    // Highridge crosses the M40 between its inner and outer slip pairs.
    // Follow public streets out of town rather than laying another road
    // through the neighbourhood. Keep their names and legal directions.
    // Resolve the surveyed corridor by position, independent of infill IDs.
    const auto surveyed=[&](V3 p) {
        for (unsigned id=0;id<first;++id)
            if (rf::flatDistance(junctions_[id].position,p)<3.f) return id;
        throw std::logic_error("Northstar approach missing a surveyed junction");
    };
    constexpr float parkwayWidth=10.95f,walkway=3.05f;
    const auto widenLink=[&](unsigned a,unsigned b) {
        for (unsigned id:junctions_[a].streets) {
            auto& road=streets_[id];
            if (road.travelDirection() || road.junctions[road.junctions[0]==a?1:0]!=b) continue;
            // Upgrade the surveyed centreline in place before laying out
            // intersections and roadside scenery. Preserve street IDs.
            const float padding=parkwayWidth+30.f+(road.curved()?std::abs(road.bow)+std::abs(road.meander):0.f);
            index(road.start,road.at(road.length),padding,[&](Cell& cell){std::erase(cell.roads,id);});
            road.kind=StreetKind::Avenue;
            road.halfWidth=parkwayWidth;
            road.sidewalk=walkway;
            road.northstarDirection=road.junctions[0]==a?1:-1;
            for (const auto end:road.junctions) {
                auto& junction=junctions_[end];
                junction.radius=std::max(junction.radius,parkwayWidth+1.65f);
                junction.sidewalk=std::max(junction.sidewalk,walkway);
            }
            indexStreet(id);
            return;
        }
        throw std::logic_error("Northstar approach missing a two-way street");
    };
    unsigned previous=surveyed({88,0,1867});
    for (const V3 p:std::array{V3{88,0,2179},V3{88,0,2453},V3{-39,0,2715},
            V3{-319,0,3049},V3{-575,0,2992},V3{-590,0,3200},V3{-803,0,3311},
            V3{-1063,0,3331},V3{-1114,0,3627}}) {
        const auto next=surveyed(p);
        widenLink(previous,next);
        previous=next;
    }
    const auto west=surveyed({-1176,0,3937});
    widenLink(previous,west);
    // Two separate two-way approaches to the west frontage. End the
    // highlighted route at the junctions, before the service road.
    const auto approach=[&](unsigned a,unsigned b) {
        const auto id=addStreet(a,b,northstar::parkway,StreetKind::Avenue,parkwayWidth,walkway,0,true,true);
        streets_[id].northstarDirection=1;
        indexStreet(id);
    };
    approach(previous,motorPark[4]);
    approach(west,entry);
    // Give the riverside lots behind the circuit two public exits.
    unsigned bank=motorPark[9];
    for (const auto p:std::array{V3{-2410,0,4100},V3{-2520,0,4200},
            V3{-2490,0,4390},V3{-2260,0,4430}}) {
        const auto next=node(p.x,p.z);
        link(bank,next,"Northstar Riverside",6.25f,1.6f,Access::Public);
        bank=next;
    }
    link(bank,motorPark[10],"Northstar Riverside",6.25f,1.6f,Access::Public);
    // Open the former raceway block to local through traffic.
    const auto market=node(3950.f,4100.f);
    link(districtNodes[Hazelfield],market,"Market Avenue",7.3f,1.75f,Access::Public);
    link(market,districtNodes[EasternJunction],"Market Avenue",7.3f,1.75f,Access::Public);
    link(market,districtNodes[UpperEast],"Market Lane",6.25f,1.6f,Access::Public);
    link(perimeterNodes[7],market,"Market Lane",6.25f,1.6f,Access::Public);
    for (unsigned id=first;id<junctions_.size();++id) indexJunction(id);
    airportArrival_=nearestRoad(rf::mix(airport::parkwayCurveEnd,airport::parkwayEnd,.975f),true);
}

void CityLayout::addAirportTurnarounds() {
    const auto originalNodes=unsigned(junctions_.size());
    for (unsigned id=0;id<originalNodes;++id) {
        const auto position=junctions_[id].position;
        if (junctions_[id].streets.size()!=1u || !airport::contains(position,465.f) ||
            airport::contains(position,10.f)) continue;
        const auto& approach=streets_[junctions_[id].streets.front()];
        if (approach.travelDirection() || approach.access!=CityStreet::AirportAccess::Public ||
            approach.name==northstar::gateName) continue;
        const bool atEnd=approach.junctions[1]==id;
        const auto forward=approach.heading(atEnd?approach.length:0.f,atEnd);
        bool built=false;
        for (const float radius:{20.f,16.f,13.f}) {
            for (float turn:{0.f,.5f,-.5f,.95f,-.95f}) {
                const auto center=position+rf::rotate(forward,turn)*radius;
                const float start=std::atan2(position.z-center.z,position.x-center.x);
                const auto point=[&](float angle) {
                    V3 p=center+V3{radius*std::cos(angle),0.f,radius*std::sin(angle)};
                    p.y=city_detail::terrainProfile(p.x,p.z);
                    return p;
                };
                bool clear=true;
                for (unsigned i=1;i<12u;++i) {
                    const auto p=point(start-float(i)*rf::pi/6.f);
                    if (cellIndex(p.x,p.z)<0 || airport::contains(p,8.f) || highway_.reserves(p,7.f) ||
                        waterDistance(p.x,p.z)<9.f || (rf::flatDistance(p,position)>10.f && roadClearance(p)<6.f)) {
                        clear=false;
                        break;
                    }
                }
                if (!clear) continue;
                std::array<unsigned,4> nodes{id};
                for (unsigned i=1;i<nodes.size();++i) {
                    nodes[i]=unsigned(junctions_.size());
                    junctions_.push_back({point(start-float(i)*rf::pi*.5f),0.f,0.f,{}});
                }
                for (unsigned i=0;i<nodes.size();++i) {
                    const auto edge=addStreet(nodes[i],nodes[(i+1u)%nodes.size()],"Airport Turnaround",
                        StreetKind::Local,3.8f,1.25f,0,true,true);
                    auto& road=streets_[edge];
                    road.circle=center;
                    road.circleRadius=radius;
                    road.circleBearing=start-float(i)*rf::pi*.5f;
                    road.bow=radius*.30f;
                    road.length=radius*rf::pi*.5f;
                    road.direction.y=(junctions_[road.junctions[1]].position.y-road.start.y)/road.length;
                    road.airportAccess=true;
                    indexStreet(edge);
                }
                for (unsigned i=1;i<nodes.size();++i) indexJunction(nodes[i]);
                roundabouts_.emplace_back(center,radius-6.f);
                built=true;
                break;
            }
            if (built) break;
        }
    }
}

} // namespace relay
