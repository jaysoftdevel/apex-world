#include "northstar.hpp"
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
    const auto ramps=[&](bool regional,bool newAccess=false) {
        for (const auto& ramp:city.highway().sections()) {
            if (!ramp.entrance || ramp.connector() || appended(ramp.street)!=newAccess ||
                (!newAccess && (ramp.interchange>=firstRegionalInterchange)!=regional)) continue;
            waypoints_.push_back({ramp.name,{ramp.street,ramp.approach},ramp.stations.front().center,false,false,{},{},true});
        }
    };
    ramps(false);
    waypoints_.push_back(facilityWaypoint(Facility::GrandTouring));
    waypoints_.push_back(facilityWaypoint(Facility::Signature));

    for (unsigned i=originalEvents;i<previousRegionalEvents;++i) waypoints_.push_back(eventWaypoint(i));
    ramps(true);
    for (const auto& site:std::span(city.garages()).subspan(unsigned(Facility::Count)))
        waypoints_.push_back(facilityWaypoint(site));
    for (const auto& site:std::span(fuels).first(CityLayout::publishedFuelCount).subspan(CityLayout::originalFuelCount))
        waypoints_.push_back(fuelWaypoint(site));
    waypoints_.push_back(facilityWaypoint(Facility::Safehouse));
    const auto landmark=[&](const CityDestination& site) {
        const auto location=site.commercial()?site.entrance():city.roadPosition(site.approach);
        waypoints_.push_back({site.name,site.approach,location,false,false,{},{},false,site.kind});
    };
    for (const auto& site:city.destinationSites()) if (!outerLandmark(site.kind)) landmark(site);
    for (unsigned i=previousRegionalEvents;i<previousEvents;++i) waypoints_.push_back(eventWaypoint(i));
    const auto arrival=city.airportArrival();
    waypoints_.push_back({airport::name,arrival,city.roadPosition(arrival),
        false,false,{},{},false,DestinationKind::Airport});
    // New entries are appended after all previously published waypoint IDs.
    ramps(true,true);
    for (const auto& site:city.destinationSites()) if (outerLandmark(site.kind)) landmark(site);
    for (unsigned i=previousEvents;i<firstAirportEvent;++i) waypoints_.push_back(eventWaypoint(i));
    for (const auto& site:std::span(fuels).subspan(CityLayout::publishedFuelCount)) waypoints_.push_back(fuelWaypoint(site));
    for (unsigned i=firstAirportEvent;i<events_.size();++i) waypoints_.push_back(eventWaypoint(i));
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
    auto gate=roadWaypoint(northstar::path(northstar::Route::Access).front());
    gate.name=northstar::gateName;
    gate.destination=DestinationKind::MotorPark;
    waypoints_.push_back(gate);
    auto ridge=roadWaypoint({-2510,0,-2430});
    ridge.name="Glassport Ridge";
    ridge.destination=DestinationKind::RidgeSign;
    waypoints_.push_back(ridge);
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
