#include "airport.hpp"
#include "city_layout.hpp"
#include "city/layout_math.hpp"

namespace relay::airport {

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

bool reservesApproach(V3 point,float margin) {
    constexpr Rectangle corridor{approachAlignment.front().x,controlRoadZ,boundary.west,approachAlignment.front().z};
    if (!corridor.contains(point,margin)) return false;
    for (unsigned i=1;i<approachAlignment.size();++i)
        if (city_detail::segmentDistance(point,approachAlignment[i-1u],approachAlignment[i])<=margin) return true;
    return false;
}

Pavement pavementAt(V3 point) {
    if (!boundary.contains(point)) return Pavement::Turf;
    for (const auto& runway:runways) if (runway.pavement.contains(point)) return Pavement::Asphalt;
    for (const auto& way:taxiways) if (way.contains(point)) return Pavement::Asphalt;
    for (const auto& garage:garages)
        if (garage.building.contains(point) || garage.throat.contains(point)) return Pavement::Concrete;
    for (const auto& apron:aprons) if (apron.contains(point)) return Pavement::Concrete;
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

std::array<Barrier,entryBarrierCount> entryBarriers() {
    return {Barrier{{1165.f,grade+1.06f,controlRoadZ+.75f},{0,0,1},{1,0,0},5.7f},
            Barrier{{1176.f,grade+1.06f,controlRoadZ-.75f},{0,0,-1},{-1,0,0},5.7f},
            Barrier{{southGateX-.75f,grade+1.06f,2278.f},{-1,0,0},{0,0,1},5.7f},
            Barrier{{southGateX+.75f,grade+1.06f,2289.f},{1,0,0},{0,0,-1},5.7f}};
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
    const auto junction=node(1260.f,2188.f);
    const auto curve=node(1650.f,2201.f);
    const auto straight=node(2010.f,2204.f);
    airportParkwayEnd_=node(airport::southGateX,2196.f);
    const auto section=[&](unsigned from,unsigned to,float bow) {
        const auto id=addStreet(from,to,airport::parkwayName,StreetKind::Avenue,14.55f,.5f,0,true,true);
        auto& street=streets_[id];
        street.airportAccess=street.airportExpress=true;
        if (bow!=0.f) street.bend(junctions_[from].radius,junctions_[to].radius,bow,0.f);
        indexStreet(id);
    };
    section(junction,curve,-2.8f);
    section(curve,straight,0.f);
    section(straight,airportParkwayEnd_,1.9f);
    const auto ring=Highway::beltwayPlan();
    const auto ramp=[&](std::string_view name,V3 foot,V3 mouth,bool enters) {
        const auto edge=node(foot.x,foot.z);
        const auto street=addStreet(junction,edge,name,StreetKind::Local,Highway::rampHalfWidth,.75f,
            enters?1:-1,true,true);
        streets_[street].airportAccess=true;
        junctions_[edge].radius=Highway::rampHalfWidth;
        indexStreet(street);
        const auto merge=std::ranges::min_element(ring,{},[&](const HighwayStation& station) {
            return rf::flatDistance(station.center,mouth);
        });
        motorwayApproaches_.push_back({street,0u,merge->distance,-1.f,enters,airport::interchange});
    };
    ramp("M3 Airport Exit",{1182,0,2130},{832,0,1990},false);
    ramp("Beltway East Entry",{1354,0,2125},{1550,0,1770},true);
    for (unsigned id=first;id<junctions_.size();++id) indexJunction(id);
}

void CityLayout::addAirportRoads(unsigned ashFord) {
    const auto node=[&](float x,float z) {
        const auto id=static_cast<unsigned>(junctions_.size());
        junctions_.push_back({{x,city_detail::terrainProfile(x,z),z},0.f,0.f,{}});
        return id;
    };
    const auto link=[&](unsigned from,unsigned to,std::string_view name,float width,float sidewalk,float curve=0.f) {
        const auto id=addStreet(from,to,name,StreetKind::Local,width,sidewalk,0,true,true);
        auto& street=streets_[id];
        street.airportAccess=true;
        if (curve!=0.f) street.bend(junctions_[from].radius,junctions_[to].radius,curve,0.f);
        indexStreet(id);
        return id;
    };

    const auto first=static_cast<unsigned>(junctions_.size());
    unsigned from=ashFord;
    constexpr std::array bows{8.f,5.f,-6.f,-5.f};
    for (unsigned i=1;i<airport::approachAlignment.size();++i) {
        const auto p=airport::approachAlignment[i];
        const auto to=node(p.x,p.z);
        link(from,to,"Airport Boulevard",6.9f,1.35f,bows[i-1u]);
        from=to;
    }
    const auto parking=node(1850.f,airport::controlRoadZ);
    const auto east=node(2190.f,airport::controlRoadZ);
    const auto southAccess=node(airport::southGateX,airport::controlRoadZ);
    const auto p2=node(2513.f,airport::controlRoadZ),p3=node(2788.f,airport::controlRoadZ);
    const auto service=node(2885.f,airport::controlRoadZ);
    link(from,parking,"Terminal Drive",6.9f,1.45f);
    link(parking,east,"Terminal Drive",6.9f,1.45f);
    link(east,southAccess,"Terminal Drive",6.9f,1.45f);
    link(southAccess,p2,"Terminal Drive",6.9f,1.45f);
    link(p2,p3,"Terminal Drive",6.9f,1.45f);
    link(p3,service,"Terminal Drive",6.9f,1.45f);
    link(airportParkwayEnd_,southAccess,"Airport South Access",6.9f,1.45f);
    const std::array parkingNodes{parking,p2,p3};
    for (unsigned i=0;i<airport::garages.size();++i) {
        const auto gate=airport::garages[i].throat;
        link(parkingNodes[i],node(gate.center().x,gate.north),"Airport Parking",6.25f,0.f);
    }

    const auto arrivals=node(1552.f,airport::arrival.z);
    const auto departures=node(2190.f,airport::arrival.z);
    const auto connector=node(1850.f,airport::arrival.z);
    link(parking,connector,"Arrivals Approach",6.65f,1.55f);
    link(east,departures,"Departures Approach",6.65f,1.55f);
    link(arrivals,connector,"Arrivals Drive",7.20f,1.70f);
    link(connector,departures,"Departures Drive",7.20f,1.70f);
    link(service,node(2885.f,2673.f),"Air Cargo Road",6.35f,1.40f);
    for (unsigned id=first;id<junctions_.size();++id) indexJunction(id);
    airportArrival_=nearestRoad(airport::arrival);
}

} // namespace relay
