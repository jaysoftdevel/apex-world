#include "city/salvage_sites.hpp"
#include "city/stadium.hpp"
#include "city/southern_ridge.hpp"
#include "northstar_entry.hpp"
#include "open_world.hpp"

#include <algorithm>
#include <limits>

namespace relay {
namespace {
int promenadeCell(float coordinate) { return int(std::floor(coordinate/16.f)); }
}

void PromenadeGround::addTriangle(V3 a,V3 b,V3 c,Deck deck) {
    const float area=rf::cross(b-a,c-a).y;
    if (std::abs(area)<.0001f) return;
    if (area<0.f) std::swap(b,c);
    const auto index=unsigned(triangles_.size());
    triangles_.insert(triangles_.end(),{a,b,c});
    decks_.push_back(deck);
    for (int x=promenadeCell(std::min({a.x,b.x,c.x}));x<=promenadeCell(std::max({a.x,b.x,c.x}));++x)
        for (int z=promenadeCell(std::min({a.z,b.z,c.z}));z<=promenadeCell(std::max({a.z,b.z,c.z}));++z)
            cells_[{x,z}].push_back(index);
}
void PromenadeGround::addQuad(V3 a,V3 b,V3 c,V3 d) {
    addTriangle(a,b,c,Deck::Promenade);
    addTriangle(a,c,d,Deck::Promenade);
}
void PromenadeGround::addStackedQuad(V3 a,V3 b,V3 c,V3 d,bool sheltered,float thickness) {
    const auto deck=sheltered?Deck::CoveredParking:Deck::OpenParking;
    addTriangle(a,b,c,deck);
    addTriangle(a,c,d,deck);
    if (thickness<=0.f) return;
    const V3 slab{0,thickness,0};
    // Undersides stop the camera and chassis without becoming wheel-support planes.
    const auto underside=[&](V3 p,V3 q,V3 r) {
        if (rf::cross(q-p,r-p).y>0.f) std::swap(q,r);
        triangles_.insert(triangles_.end(),{p-slab,q-slab,r-slab});
        decks_.push_back(deck);
    };
    underside(a,b,c);
    underside(a,c,d);
}
std::optional<PromenadeGround::Top> PromenadeGround::top(float x,float z) const {
    return sample(x,z,std::nullopt);
}
std::optional<PromenadeGround::Top> PromenadeGround::drivingTop(V3 p) const {
    // Tire patches are projected from the suspension mount and can sit slightly below an inclined ramp.
    return sample(p.x,p.z,p.y+.35f);
}
std::optional<PromenadeGround::Top> PromenadeGround::sample(float x,float z,std::optional<float> ceiling) const {
    const auto cell=cells_.find({promenadeCell(x),promenadeCell(z)});
    if (cell==cells_.end()) return {};
    std::optional<Top> top;
    for (const unsigned index:cell->second) {
        const auto deck=decks_[index/3u];
        if (!ceiling && deck!=Deck::Promenade) continue;
        const V3 a=triangles_[index],u=triangles_[index+1]-a,v=triangles_[index+2]-a;
        const V3 normal=rf::cross(u,v),delta{x-a.x,0.f,z-a.z};
        const float s=rf::cross(delta,v).y/normal.y,t=rf::cross(u,delta).y/normal.y;
        constexpr float tolerance=.00002f;
        if (s<-tolerance || t<-tolerance || s+t>1.f+tolerance) continue;
        const float height=a.y+s*u.y+t*v.y;
        if (ceiling && deck!=Deck::Promenade && height>*ceiling) continue;
        if (!top || height>top->height) top=Top{height,rf::normalized(normal),deck==Deck::CoveredParking};
    }
    return top;
}

OpenWorld::OpenWorld() {
    tracks_.reserve(venueCount);
    for (unsigned i=0;i<venueCount;++i) tracks_.emplace_back(Venue(i));
    const auto& city=cityLayout();
    // Existing checkpoints store the destination's index in this list.
    constexpr unsigned firstFuel=9;
    constexpr unsigned originalEvents=unsigned(Venue::OrchardEndurance)+1u;
    constexpr unsigned previousRegionalEvents=unsigned(Venue::MoorlandEndurance)+1u;
    constexpr unsigned previousEvents=unsigned(Venue::OrchardExchangeSprint)+1u;
    constexpr unsigned firstAirportEvent=unsigned(Venue::RunwayTwelveSprint);
    constexpr unsigned firstRegionalInterchange=18;
    waypoints_.resize(firstFuel+CityLayout::originalFuelCount);
    waypoints_[0]=facilityWaypoint(Facility::Tuning);
    waypoints_[5]=facilityWaypoint(Facility::MotorExchange);
    waypoints_[6]=facilityWaypoint(Facility::SelectMotors);
    waypoints_[7]=facilityWaypoint(Facility::Repair);
    waypoints_[8]=facilityWaypoint(Facility::BodyWorks);
    const auto& fuels=city.fuelSites();
    for (unsigned i=0;i<CityLayout::originalFuelCount;++i) waypoints_[firstFuel+i]=fuelWaypoint(fuels[i]);
    for (std::size_t i=0;i<tracks_.size();++i) {
        const auto& course=tracks_[i];
        if (northstarRace(course.venue())) {
            // Public, two-way frontage. Keep the meetup rings off the racing
            // surface and away from the gate junction and both approach bends.
            constexpr std::array offsets{256.f,196.f,136.f,10.f,-50.f,-110.f,-170.f};
            static_assert(offsets.size()==unsigned(Venue::NorthstarEndurance)-unsigned(Venue::NorthstarOval)+1);
            const float z=offsets[i-unsigned(Venue::NorthstarOval)];
            const auto road=city.nearestRoad(northstar::origin+V3{456.f,0.f,z},true);
            const auto& street=city.streets()[road.street];
            const bool forward=z>70.f;
            auto p=street.at(road.along,street.laneCenter(forward,0));
            p.y=city.elevation(p.x,p.z);
            events_[i]={course.venue(),p,street.heading(road.along,forward)};
            continue;
        }
        if (airportRace(course.venue())) {
            const auto lane=city.airportEventLane();
            const float station=32.f+36.f*float(i-firstAirportEvent);
            events_[i]={course.venue(),city.roadPosition({lane,station}),city.streets()[lane].heading(station,true)};
            continue;
        }
        const auto approach=course.at(-10.f);
        if (const auto motorway=course.motorway();motorway && !course.mixedCourse()) {
            std::optional<WorldEvent> access;
            float nearest=std::numeric_limits<float>::max();
            const auto& highways=city.highway().sections();
            const auto start=city.highway().contact(approach.position+V3{0,.23f,0},.20f);
            const float side=start?std::copysign(1.f,start->offset):-1.f;
            for (const auto& entrance:highways) {
                if (entrance.mainline() || !entrance.entrance || entrance.connector() ||
                    entrance.mergeHighway!=*motorway || side*entrance.mergeSide<=0.f) continue;
                const auto& feeder=city.streets()[entrance.street];
                const auto merge=highways[*motorway].at(entrance.mergeDistance).center;
                for (const float fraction:{.61f,.80f,.42f}) {
                    const float station=feeder.length*fraction;
                    auto position=feeder.at(station);
                    position.y=city.elevation(position.x,position.z);
                    if (std::ranges::any_of(std::span(events_).first(i),[&](const auto& event) {
                            return rf::flatDistance(event.position,position)<eventRadius;
                        })) continue;
                    const float distance=rf::flatDistance(approach.position,merge)+std::abs(.61f-fraction)*12.f;
                    if (distance>=nearest) continue;
                    nearest=distance;
                    access=WorldEvent{course.venue(),position,feeder.heading(station,true)};
                }
            }
            if (access) {
                // Meet on the feeder road. The racing grid itself is on the closed motorway.
                events_[i]=*access;
                continue;
            }
        }
        const auto [position,heading]=city.recoveryPoint(approach.position,approach.tangent);
        events_[i]={course.venue(),position,heading};
    }
    const auto eventWaypoint=[&](unsigned i) {
        auto pin=roadWaypoint(events_[i].position);
        pin.name=trackInfo(events_[i].venue).name;
        pin.event=events_[i].venue;
        return pin;
    };
    for (unsigned i=0;i<4u;++i) waypoints_[i+1]=eventWaypoint(i);
    for (unsigned i=4u;i<originalEvents;++i) waypoints_.push_back(eventWaypoint(i));
    const auto appended=[&](unsigned street) {
        return std::ranges::any_of(city.motorwayApproaches(),[&](const auto& approach) {
            return approach.appendedBeltway && approach.street==street;
        });
    };
    // Keep previous pin indices stable. Both directions of each new
    // regional interchange go after the last published Northstar event.
    enum class RampGroup { Original, Regional, Beltway, Highlands, Expressways, Additional, Stadium };
    const auto group=[&](const HighwaySection& r) {
        if (r.stadiumBranch()) return RampGroup::Stadium;
        if (r.interchange>=60u) return RampGroup::Additional;
        if (appended(r.street)) {
            if (r.mergeHighway!=0u) return RampGroup::Expressways;
            return r.interchange>=37u?RampGroup::Highlands:RampGroup::Beltway;
        }
        return r.interchange>=firstRegionalInterchange?RampGroup::Regional:RampGroup::Original;
    };
    const auto ramps=[&](RampGroup wanted) {
        for (const auto& ramp:city.highway().sections()) {
            if (!ramp.entryRamp() || group(ramp)!=wanted) continue;
            waypoints_.push_back({ramp.name,{ramp.street,ramp.approach},ramp.stations.front().center,false,false,{},{},true});
        }
    };
    ramps(RampGroup::Original);
    waypoints_.push_back(facilityWaypoint(Facility::GrandTouring));
    waypoints_.push_back(facilityWaypoint(Facility::Signature));

    for (unsigned i=originalEvents;i<previousRegionalEvents;++i) waypoints_.push_back(eventWaypoint(i));
    ramps(RampGroup::Regional);
    for (const auto& site:std::span(city.garages()).first(CityLayout::previousGarageCount).subspan(unsigned(Facility::Count)))
        waypoints_.push_back(facilityWaypoint(site));
    for (const auto& site:std::span(fuels).first(CityLayout::publishedFuelCount).subspan(CityLayout::originalFuelCount))
        waypoints_.push_back(fuelWaypoint(site));
    waypoints_.push_back(facilityWaypoint(Facility::Safehouse));
    const auto landmark=[&](const CityDestination& site) {
        const auto location=site.commercial()?site.entrance():city.roadPosition(site.approach);
        waypoints_.push_back({site.name,site.approach,location,false,false,{},{},false,site.kind});
    };
    for (const auto& site:city.destinationSites()) if (!site.retail() && !outerLandmark(site.kind)) landmark(site);
    for (unsigned i=previousRegionalEvents;i<previousEvents;++i) waypoints_.push_back(eventWaypoint(i));
    const auto arrival=city.airportArrival();
    waypoints_.push_back({airport::name,arrival,city.roadPosition(arrival),
        false,false,{},{},false,DestinationKind::Airport});
    // New entries are appended after all previously published waypoint IDs.
    ramps(RampGroup::Beltway);
    for (const auto& site:city.destinationSites()) if (outerLandmark(site.kind)) landmark(site);
    for (unsigned i=previousEvents;i<firstAirportEvent;++i) waypoints_.push_back(eventWaypoint(i));
    for (const auto& site:std::span(fuels).first(CityLayout::previousFuelCount).subspan(CityLayout::publishedFuelCount)) waypoints_.push_back(fuelWaypoint(site));
    for (unsigned i=firstAirportEvent;i<unsigned(Venue::NorthstarOval);++i) waypoints_.push_back(eventWaypoint(i));
    for (const auto& [label,location]:std::array{
        std::pair{airport::galleryName,V3{3101.f,0.f,airport::eventDriveZ}},
        std::pair{airport::plazaName,V3{airport::compassPlaza.x,0.f,airport::publicParkingZ}}}) {
        auto pin=roadWaypoint(airport::toWorld(location));
        pin.name=label;
        pin.destination=DestinationKind::Airport;
        waypoints_.push_back(pin);
    }
    for (const auto& station:city.railway().stations()) {
        auto pin=roadWaypoint(station.approach);
        pin.name=station.name;
        pin.destination=DestinationKind::RailStation;
        waypoints_.push_back(pin);
    }
    // Append to keep the indices of existing saved destinations stable.
    // End navigation at the split for the checkpoint and public parking.
    auto gate=roadWaypoint(northstar::entryPoint(427.f,0.f,70.f));
    gate.name=northstar::gateName;
    gate.destination=DestinationKind::MotorPark;
    waypoints_.push_back(gate);
    auto ridge=roadWaypoint({southern::lookoutX,0,southern::lookoutZ});
    ridge.name="Glassport Sign Overlook";
    ridge.destination=DestinationKind::RidgeSign;
    waypoints_.push_back(ridge);
    ramps(RampGroup::Highlands);
    for (const auto& site:std::span(city.garages()).subspan(CityLayout::previousGarageCount))
        waypoints_.push_back(facilityWaypoint(site));
    for (const auto& site:std::span(fuels).subspan(CityLayout::previousFuelCount))
        waypoints_.push_back(fuelWaypoint(site));
    for (const auto& site:city.destinationSites()) if (site.retail()) landmark(site);
    for (unsigned i=unsigned(Venue::NorthstarOval);i<events_.size();++i)
        waypoints_.push_back(eventWaypoint(i));
    ramps(RampGroup::Expressways);
    auto port=roadWaypoint({3780.f,0.f,-3380.f});
    port.name="Southhaven Docks";
    port.destination=DestinationKind::Port;
    waypoints_.push_back(port);
    ramps(RampGroup::Additional);
    auto stadiumPin=roadWaypoint(stadium::mainGate);
    stadiumPin.name="Glassport Stadium";
    stadiumPin.destination=DestinationKind::Stadium;
    waypoints_.push_back(stadiumPin);
    ramps(RampGroup::Stadium);
    // Append only. Existing saved routes use waypoint indices.
    for (const auto& yard:salvage_sites::yards) {
        auto pin=roadWaypoint(yard.at(-yard.streetDistance,0,0));
        pin.name=yard.harbor?"Southhaven Salvage":"Northstar Breakers";
        pin.destination=DestinationKind::Salvage;
        waypoints_.push_back(pin);
    }
}
Waypoint OpenWorld::facilityWaypoint(Facility kind) const {
    return facilityWaypoint(cityLayout().facility(kind));
}
Waypoint OpenWorld::facilityWaypoint(const GarageSite& site) const {
    return {site.label(),site.approach,site.stall(),true,false,site.kind,{}};
}
Waypoint OpenWorld::fuelWaypoint(const FuelSite& site) const {
    return {site.name,site.approach,site.bay(),false,true,{},{}};
}
Waypoint OpenWorld::roadWaypoint(V3 position) const {
    const auto& city=cityLayout();
    const auto road=city.nearestRoad(position,true);
    return {city.streets()[road.street].name,road,city.roadPosition(road),false,false,{},{}};
}
Waypoint OpenWorld::mapWaypoint(V3 position,float tolerance) const {
    const auto& city=cityLayout();
    const auto& roads=city.highway();
    const float radius=Highway::outerLaneEdge+tolerance+2.f;
    float best=std::numeric_limits<float>::max(),height=-1.e6f;
    std::optional<Waypoint> pin;
    for (const auto seg:roads.nearby(position-V3{radius,500.f,radius},position+V3{radius,500.f,radius})) {
        const auto& road=roads.sections()[seg.road];
        const auto& a=road.stations[seg.from];
        const auto& b=road.stations[seg.from+1u];
        const auto d=b.center-a.center,q=position-a.center;
        const float u=rf::clamp((q.x*d.x+q.z*d.z)/std::max(.0001f,d.x*d.x+d.z*d.z));
        const auto at=road.at(rf::mix(a.distance,b.distance,u));
        const float across=rf::dot(position-at.center,at.right);
        const float gap=rf::flatDistance(position,at.center);
        if (gap>road.halfWidth+tolerance) continue;
        const float score=std::max(0.f,gap-road.halfWidth)+gap*.02f;
        if (score>best+.022f || (score>=best && at.center.y<=height)) continue;
        const float side=road.mainline()?std::copysign(1.f,across):road.entrance?-1.f:1.f;
        const float margin=road.mainline()?Highway::terminalTaperLength:std::min(5.f,road.length()*.1f);
        const float s=road.ring()?at.distance:std::clamp(at.distance,margin,road.length()-margin);
        const float offset=road.mainline()?side*Highway::laneCenter(Highway::lanesPerDirection-1u):
            road.connector()?-road.outerLinkLane():0.f;
        const auto point=road.at(s).at(offset);
        pin=Waypoint{road.name,city.nearestRoad(point,true),point};
        pin->motorway=MotorwayPoint{seg.road,s,side};
        best=score;
        height=at.center.y;
    }
    return pin?*pin:roadWaypoint(position);
}
std::optional<std::pair<V3,V3>> OpenWorld::travelArrival(const Waypoint& pin) const {
    // Resolve the original driveway, even when two branches share a facility type.
    const auto& city=cityLayout();
    if (pin.motorway) {
        const auto& m=*pin.motorway;
        const auto& sections=city.highway().sections();
        if (m.section>=sections.size()) return {};
        const auto station=sections[m.section].at(m.station);
        const auto forward=rf::cross(station.right,{0,1,0})*Highway::travelSign(m.side);
        return std::pair{pin.position,forward};
    }
    if (pin.ramp) return {};
    if (pin.event) {
        if (unsigned(*pin.event)>=events_.size()) return {};
        const auto& start=event(*pin.event);
        return std::pair{start.position,start.forward};
    }
    if (pin.garage) {
        for (const auto& g:city.garages())
            if (g.kind==pin.facility && rf::flatDistance(g.stall(),pin.position)<.5f)
                return std::pair{g.stall(),g.outward};
        return {};
    }
    if (pin.fuel) {
        for (const auto& pump:city.fuelSites())
            if (!pump.name.empty() && rf::flatDistance(pump.bay(),pin.position)<.5f)
                return std::pair{pump.bay(),pump.heading()};
        return {};
    }
    if (pin.destination==DestinationKind::MotorPark) {
        // The venue pin arrives on the public side, aligned to the inbound
        // lane with enough room to see the signs and turn into parking.
        auto arrival=northstar::visitorArrival;
        arrival.y=city.elevation(arrival.x,arrival.z);
        return std::pair{arrival,northstar::entryArms.front().approach};
    }
    if (pin.destination) for (const auto& site:city.destinationSites()) {
        if (site.commercial() && site.kind==pin.destination && site.name==pin.name)
            return std::pair{site.entrance(),site.outward};
    }
    // A landmark's visual centre may be a roof, a rail platform or a cliff.
    // Stay on its own public approach, clear of junctions and concrete medians.
    if (pin.road.street>=city.streets().size()) return {};
    const auto& road=city.streets()[pin.road.street];
    if (road.access!=CityStreet::AirportAccess::Public) return {};
    const auto margin=[&](unsigned end) {
        return std::min(city.junctions()[road.junctions[end]].radius+3.f,road.length*.42f);
    };
    const float s=std::clamp(pin.road.along,margin(0),road.length-margin(1));
    const bool forward=road.travelDirection()?road.travelDirection()>0:pin.road.along<=road.length*.5f;
    const auto heading=road.heading(s,forward);
    auto p=road.at(s,road.laneCenter(forward,road.lanesPerDirection()-1u));
    p.y=city.elevation(p.x,p.z);
    if (city.islandClearance(p)<2.7f || (p.y<=CityLayout::waterLevel+.48f && city.waterAt(p.x,p.z)))
        return city.closestStreetRecovery(p,heading);
    return std::pair{p,heading};
}
Venue OpenWorld::district(V3 position) const {
    return std::min_element(events_.begin(),events_.begin()+4,[&](const auto& a,const auto& b) {
        return rf::flatDistance(position,a.position)<rf::flatDistance(position,b.position);
    })->venue;
}
std::optional<Venue> OpenWorld::nearbyEvent(V3 position) const {
    float closest=eventRadius;
    std::optional<Venue> venue;
    for (const auto& start:events_) {
        const float distance=rf::flatDistance(start.position,position);
        if (distance<=closest && std::abs(start.position.y-position.y)<4.f) {
            closest=distance;
            venue=start.venue;
        }
    }
    return venue;
}
}
