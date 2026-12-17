#include "airport.hpp"
#include "city_layout.hpp"
#include "city/layout_math.hpp"

#include <limits>

namespace relay::airport {

namespace {
constexpr std::array southBypassAlignment{
    perimeterAlignment.front(),V3{1090,0,2125},V3{1760,0,2180},visitorApproach
};
constexpr V3 westVisitorCourt{1000,0,2476},southVisitorCourt{2385,0,2095};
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
    // Both ends join the ordinary city network: Airport Boulevard towards
    // Ash Ford and the M3 interchange towards the Beltway.
    unsigned bypass=from;
    std::array<unsigned,airport::perimeterAlignment.size()> perimeterNodes{from};
    unsigned northSide=0;
    for (std::size_t i=1;i<airport::perimeterAlignment.size();++i) {
        const auto p=airport::perimeterAlignment[i];
        const unsigned next=i+1u==airport::perimeterAlignment.size()?airportParkwayEnd_:localNode(p.x,p.z);
        if (i==7u) {
            const auto midway=(p+airport::perimeterAlignment[i-1u])*.5f;
            northSide=localNode(midway.x,midway.z);
            link(bypass,northSide,"Airport Perimeter Road",7.75f,2.1f,Access::Public);
            bypass=northSide;
        }
        link(bypass,next,"Airport Perimeter Road",7.75f,2.1f,Access::Public,i%2u?3.5f:-3.5f);
        perimeterNodes[i]=next;
        bypass=next;
    }

    // The wedge between the rotated airport and the map edges belongs to the
    // city. Link its public streets back to the perimeter at several points.
    enum NorthDistrict : unsigned {
        UpperWest, Quickthorn, UpperCenter, UpperEast, UpperCorner,
        Hazelfield, LindenGreen, EastRise, EasternJunction, AirfieldView,
        NorthMarket, EastMarket, DistrictCount
    };
    constexpr std::array districtPoints{
        V3{2935,0,4455}, V3{3270,0,4442}, V3{3610,0,4455}, V3{4185,0,4455}, V3{4425,0,4438},
        V3{3485,0,4095}, V3{3825,0,4112}, V3{4160,0,4100}, V3{4425,0,4100}, V3{4095,0,3790},
        V3{4425,0,3795}, V3{4436,0,3525}
    };
    static_assert(districtPoints.size()==DistrictCount);
    std::array<unsigned,DistrictCount> districtNodes{};
    for (unsigned i=0;i<districtNodes.size();++i) districtNodes[i]=node(districtPoints[i].x,districtPoints[i].z);
    const auto districtStreet=[&](unsigned a,unsigned b,std::string_view name) {
        indexStreet(addStreet(a,b,name,StreetKind::Local,6.35f,1.8f,0,true,true));
    };
    const auto districtRoad=[&](NorthDistrict a,NorthDistrict b,std::string_view name) {
        districtStreet(districtNodes[a],districtNodes[b],name);
    };
    districtStreet(perimeterNodes[5],districtNodes[UpperWest],"Hazelfield Lane");
    districtStreet(perimeterNodes[6],districtNodes[Hazelfield],"Hazelfield Lane");
    districtStreet(northSide,districtNodes[LindenGreen],"Linden Green Road");
    districtStreet(perimeterNodes[7],districtNodes[AirfieldView],"Airfield View Road");
    districtStreet(perimeterNodes[8],districtNodes[EastMarket],"East Market Road");
    for (unsigned i=1;i<=UpperCorner;++i) districtStreet(districtNodes[i-1u],districtNodes[i],"North Boundary Road");
    districtRoad(UpperCenter,Hazelfield,"Hazelfield Lane");
    districtRoad(Hazelfield,LindenGreen,"Linden Green Road");
    districtRoad(LindenGreen,EastRise,"Linden Green Road");
    districtRoad(EastRise,EasternJunction,"Linden Green Road");
    districtRoad(EastRise,UpperEast,"Airfield View Road");
    districtRoad(AirfieldView,EastRise,"Airfield View Road");
    districtRoad(AirfieldView,NorthMarket,"North Market Lane");
    districtRoad(UpperCorner,EasternJunction,"East Market Road");
    districtRoad(EasternJunction,NorthMarket,"East Market Road");
    districtRoad(NorthMarket,EastMarket,"East Market Road");

    const auto westParkingAccess=localNode(1085.f,2314.f);
    link(from,westParkingAccess,"Airport West Bypass",7.4f,2.1f,Access::Public,-3.f);
    unsigned south=westParkingAccess;
    constexpr std::array bypassBows{-10.f,12.f,6.f};
    for (std::size_t i=1;i<airport::southBypassAlignment.size();++i) {
        const auto p=airport::southBypassAlignment[i];
        const unsigned next=i+1u==airport::southBypassAlignment.size()?airportParkwayEnd_:localNode(p.x,p.z);
        link(south,next,i==1u?"Airport West Bypass":"Airport South Bypass",7.4f,2.1f,Access::Public,bypassBows[i-1u]);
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
    parkingRoad(longStayCorner,perimeterNodes[14],"Airport Long Stay Access",-3.f);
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
    link(airportParkwayEnd_,southVisitor,"South Visitor Court",6.35f,1.8f,Access::Public);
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
        if (approach.travelDirection() || approach.access!=CityStreet::AirportAccess::Public) continue;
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
