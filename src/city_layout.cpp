#include "city/tunnels.hpp"
#include <iterator>
#include <string>
#include "city_layout.hpp"
#include "city_survey.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>
#include "city/layout_math.hpp"
#include "city/southern_ridge.hpp"
#include "city/spatial_index.hpp"

namespace relay {

using namespace city_detail;

bool CityLayout::Zone::contains(V3 position) const {
    return position.x>=bounds.lo.x && position.x<=bounds.hi.x &&
        position.z>=bounds.lo.z && position.z<=bounds.hi.z && inside(position,points);
}

int CityLayout::cellIndex(float x,float z) const {
    if (x<bounds_.lo.x || x>bounds_.hi.x || z<bounds_.lo.z || z>bounds_.hi.z) return -1;
    const float u=(x-bounds_.lo.x)/cellSize,v=(z-bounds_.lo.z)/cellSize;
    return int(v)*columns+int(u);
}

unsigned CityLayout::addStreet(unsigned from,unsigned to,std::string_view name,StreetKind kind,float width,
    float sidewalk,int rampDirection,bool outskirts,bool plannedNeighborhood) {
    auto& a=junctions_[from];
    auto& b=junctions_[to];
    const unsigned id=unsigned(streets_.size());
    const float length=rf::flatDistance(a.position,b.position);
    const V3 direction=(b.position-a.position)/length;
    CityStreet street{{from,to},name,a.position,direction,{-direction.z,0,direction.x},length,width,sidewalk,kind,
        0,0,length,0.f,0.f,0.f,0.f,{}};
    if (from==182u && to==183u) street.circuit=CircuitSection::PaddockStraight;
    if (from==183u && to==184u) street.circuit=CircuitSection::BankedBend;
    street.rampDirection=rampDirection;
    street.outskirts=outskirts;
    street.plannedNeighborhood=plannedNeighborhood;
    streets_.push_back(std::move(street));
    for (auto* junction:{&a,&b}) {
        junction->radius=std::max(junction->radius,width+1.65f);
        junction->sidewalk=std::max(junction->sidewalk,sidewalk);
        junction->streets.push_back(id);
    }
    // Every local ramp terminates in its own deck joint, not a cul-de-sac.
    if (rampDirection) b.sidewalk=0.f;
    return id;
}

void CityLayout::indexJunction(unsigned id) {
    const auto& junction=junctions_[id];
    const float edge=junction.radius+junction.sidewalk;
    const auto p=junction.position;
    streetBounds_.lo.x=std::min(streetBounds_.lo.x,p.x-edge);
    streetBounds_.lo.z=std::min(streetBounds_.lo.z,p.z-edge);
    streetBounds_.hi.x=std::max(streetBounds_.hi.x,p.x+edge);
    streetBounds_.hi.z=std::max(streetBounds_.hi.z,p.z+edge);
    index(p,p,48.f,[&](Cell& cell){ cell.junctions.push_back(id); });
}

void CityLayout::indexStreet(unsigned id) {
    const auto& street=streets_[id];
    const float padding=street.halfWidth+30.f+(street.curved()?std::abs(street.bow)+std::abs(street.meander):0.f);
    index(street.start,street.at(street.length),padding,[&](Cell& cell){ cell.roads.push_back(id); });
}

void CityLayout::indexGarage(unsigned id) {
    const auto& site=garages_[id];
    index(site.door,site.door,std::hypot(site.buildingHalfWidth()+2.f,std::max(site.buildingDepth()+2.f,site.apron+1.f)),
        [&](Cell& cell){ cell.garages.push_back(id); });
}

void CityLayout::indexFuel(unsigned id) {
    const auto p=fuelSites_[id].forecourt;
    index(p,p,40.f,[&](Cell& cell){ cell.fuel.push_back(id); });
}

const CityLayout::Cell* CityLayout::serviceCell(V3 p) const {
    const auto i=cellIndex(p.x,p.z);
    return i<0?nullptr:&cells_[std::size_t(i)];
}

CityLayout::CityLayout() : cells_(columns*rows) {
    junctions_.reserve(survey::CrownWest+std::size(survey::infillJunctions));
    streets_.reserve(std::size(survey::streets)+std::size(survey::outskirtsStreets)+survey::beltwayAccess.size()+
        std::size(survey::centerInfill)+std::size(survey::regionalInfill));
    const auto addJunction=[&](survey::Point point) {
        V3 p=survey::worldPosition(point);
        p.y=terrainProfile(p.x,p.z);
        junctions_.push_back({p,7.6f,0.f,{}});
    };
    for (const auto point:survey::junctions) addJunction(point);
    for (const auto point:survey::outskirtsJunctions) addJunction(point);
    constexpr std::array roadHalfWidths{7.35f,11.60f,6.15f,10.85f,16.3f};
    constexpr std::array downtownExpansion{1.40f,2.71f,0.f,1.25f,0.f};
    constexpr std::array sidewalks{2.62f,3.45f,2.25f,3.04f,1.75f};
    constexpr std::array downtownSidewalks{.70f,.90f,0.f,.37f,0.f};
    for (const auto& row:survey::streets) {
        const auto kind=static_cast<StreetKind>(row.kind);
        const auto& a=junctions_[row.a];
        const auto& b=junctions_[row.b];
        const float density=centralDensity((a.position+b.position)*.5f);
        const float width=roadHalfWidths[unsigned(kind)]+density*downtownExpansion[unsigned(kind)];
        const float sidewalk=sidewalks[unsigned(kind)]+density*downtownSidewalks[unsigned(kind)];
        addStreet(row.a,row.b,row.name,kind,width,sidewalk,0,false);
    }
    for (const auto& row:survey::outskirtsStreets) {
        const auto kind=static_cast<StreetKind>(row.kind);
        const float width=kind==StreetKind::Avenue?11.60f:kind==StreetKind::Orchard?6.25f:7.3f;
        const float sidewalk=kind==StreetKind::Avenue?3.15f:kind==StreetKind::Orchard?1.12f:1.75f;
        addStreet(row.a,row.b,row.name,kind,width,sidewalk,0,true);
    }
    for (const auto& access:survey::beltwayAccess) {
        auto end=survey::worldPosition(access.approachEnd);
        end.y=terrainProfile(end.x,end.z);
        const auto origin=junctions_[access.junction].position;
        const auto tangent=rf::normalized(V3{end.x-origin.x,0.f,end.z-origin.z});
        const auto across=rf::cross({0,1,0},tangent)*Highway::rampHalfWidth;
        // Keep the ramp foot flush across both shoulders where the terrain starts to fall away.
        for (const float along:{0.f,3.f,6.f,9.f}) for (const float side:{-1.f,1.f}) {
            const auto edge=end+tangent*along+across*side;
            end.y=std::max(end.y,terrainProfile(edge.x,edge.z)-along*.024f);
        }
        const auto terminal=unsigned(junctions_.size());
        junctions_.push_back({end,Highway::rampHalfWidth,0.f,{}});
        addStreet(access.junction,terminal,access.name,StreetKind::Local,Highway::rampHalfWidth,.75f,
            access.entrance?1:-1,true);
        junctions_.back().radius=Highway::rampHalfWidth;
    }
    for (const auto point:survey::infillJunctions) addJunction(point);
    for (const auto& road:survey::centerInfill)
        addStreet(road.a,road.b,road.name,StreetKind::Local,5.6f,2.f,0,false);
    for (const auto& road:survey::regionalInfill) {
        const auto kind=static_cast<StreetKind>(road.kind);
        const bool country=kind==StreetKind::Orchard;
        addStreet(road.a,road.b,road.name,kind,country?6.25f:5.95f,country?1.12f:1.9f,0,true);
    }
    const auto serviceSite=[&](const CityStreet& garageStreet,float along,float side,float setback,Facility kind) {
        const float apron=garageStreet.sidewalk+setback;
        auto door=garageStreet.at(along,side*(garageStreet.halfWidth+apron));
        door.y+=.117f;
        const V3 outward=garageStreet.lateral(along)*(-side);
        return GarageSite{{unsigned(&garageStreet-streets_.data()),along},door,outward,rf::cross({0,1,0},outward),
            side,apron,kind};
    };
    const auto& canal=streetBetween(foundryWestJunction,6);
    const auto& repairRoad=streetBetween(4,5);
    const auto& north=streetBetween(48,49);
    const auto& exchange=streetBetween(12,277);
    const auto& eastbank=streetBetween(164,156);
    const auto& theater=streetBetween(90,280);
    garages_={serviceSite(canal,61.f,-1.f,2.7f,Facility::Tuning),
        serviceSite(canal,88.f,1.f,3.6f,Facility::BodyWorks),
        serviceSite(repairRoad,repairRoad.length*.47f,-1.f,3.3f,Facility::Repair),
        serviceSite(north,north.length*.49f,1.f,4.f,Facility::MotorExchange),
        serviceSite(exchange,exchange.length*.61f,-1.f,4.3f,Facility::SelectMotors),
        serviceSite(eastbank,eastbank.length*.48f,-1.f,4.6f,Facility::GrandTouring),
        serviceSite(theater,118.f,1.f,5.1f,Facility::Signature)};
    for (unsigned id=0;id<garages_.size();++id) indexGarage(id);
    streetBounds_.lo=streetBounds_.hi=junctions_.front().position;
    for (unsigned id=0;id<junctions_.size();++id) indexJunction(id);

    buildRiver();

    for (const auto point:survey::lake) {
        V3 p=survey::worldPosition(point);
        p.y=waterLevel;
        lake_.push_back(p);
    }
    // Parkways bow around open space, while longer rural links have room for reverse curves.
    struct Bend { unsigned first, last; float bow, reverse; };
    constexpr Bend bends[]{
        {0,17,-13,4},{3,4,8,-5},{11,12,-8,0},{16,17,14,-6},{19,29,-12,5},
        {54,55,8,0},{62,63,-12,0},{63,64,-8,3},{83,116,-5,0},{88,117,5,0},{93,112,11,4},
        {97,163,-9,0},{120,158,-9,0},{127,156,10,0},
        {128,181,9,0},{176,181,8,0},{183,184,13,0},{184,185,-20,3},
        {185,186,10,13},{186,187,19,0},{187,188,-13,13},{188,189,14,0},{190,191,-12,0},
        {191,213,13,5},{193,194,-13,6},{239,245,12,0},{241,250,-14,8},{258,265,13,-8},
        {survey::NorthFields,survey::Highridge,-19,8},{survey::Highridge,survey::NorthFarm,28,8},
        {survey::Glasshouse,survey::EastMill,-22,5},{survey::EastMill,survey::HollowEnd,18,-6},
        {survey::SouthPasture,survey::SouthMill,-26,13},{survey::VineFarm,survey::SouthMeadowCross,15,-9},
        {survey::WestPaddock,survey::WestMarsh,23,-9},{survey::WestPaddock,survey::BeaconHill,-16,9},
        {survey::WestFarm,survey::FenCross,14,6},
        {survey::Moorlook,survey::SlateEnd,25,-8},{survey::SlateEnd,survey::BeaconRidge,-17,5},
        {survey::Northwood,survey::NorthWhiteBarn,-19,8},{survey::MillMeadow,survey::GranaryEast,14,-4},
        {survey::TamarackHill,survey::DryCreek,18,-6},{survey::DryCreek,survey::SouthAirfield,-12,7},
        {survey::CharterEnd,survey::FirCrescent,-14,5}
    };
    for (const auto& bend:bends) {
        auto& road=streets_[std::size_t(&streetBetween(bend.first,bend.last)-streets_.data())];
        const auto p=road.start,q=road.at(road.chord);
        const float from=junctions_[bend.first].radius+8.f,to=junctions_[bend.last].radius+8.f;
        const auto room=[&](V3 point,V3 original) {
            for (const auto& other:streets_) {
                if (&other==&road) continue;
                const auto projection=other.project(point);
                const auto closest=other.at(std::clamp(projection.along,0.f,other.length));
                const float margin=road.halfWidth+other.halfWidth+std::max(road.sidewalk,other.sidewalk)+1.25f;
                if (rf::flatDistance(point,closest)>=margin) continue;
                const auto baseline=other.project(original);
                const auto base=other.at(std::clamp(baseline.along,0.f,other.length));
                if (rf::flatDistance(point,closest)+.22f<rf::flatDistance(original,base)) return false;
            }
            return waterDistance(point.x,point.z)>=std::min(road.halfWidth+road.sidewalk+1.f,waterDistance(original.x,original.z))-.22f;
        };
        for (const float strength:{1.f,.7f,.45f,0.f}) {
            road.bend(from,to,bend.bow*strength,bend.reverse*strength);
            bool clear=true;
            for (float s=from+2.f;s<road.length-to-2.f && road.curved();s+=4.f) {
                const V3 point=road.at(s);
                const V3 delta=point-p;
                const float along=delta.x*road.direction.x+delta.z*road.direction.z;
                if (!room(point,rf::mix(p,q,along/road.chord))) { clear=false; break; }
            }
            if (clear || !road.curved()) break;
        }
    }
    // These surveyed links bypass junctions 88, 106 and 150 without a
    // connection. Sweep the entire pavement clear of the neighbouring circles
    // before indexing and placing parcels, driveways and drainage.
    const auto bypass=[&](unsigned from,unsigned to,float offset) {
        auto& road=streets_[std::size_t(&streetBetween(from,to)-streets_.data())];
        const V3 slope=road.side*(offset/(.3125f*road.chord));
        road.align(road.direction+slope,road.direction-slope);
    };
    bypass(103,106,25.f);
    bypass(88,89,31.f);
    bypass(143,178,-20.f);
    for (unsigned id=0;id<streets_.size();++id) indexStreet(id);
    const auto setZone=[](Zone& zone,std::span<const survey::Point> area) {
        zone.bounds.lo=zone.bounds.hi=survey::worldPosition(area.front());
        for (const auto row:area) {
            const V3 p=survey::worldPosition(row);
            zone.points.push_back(p);
            zone.bounds.lo.x=std::min(zone.bounds.lo.x,p.x);
            zone.bounds.lo.z=std::min(zone.bounds.lo.z,p.z);
            zone.bounds.hi.x=std::max(zone.bounds.hi.x,p.x);
            zone.bounds.hi.z=std::max(zone.bounds.hi.z,p.z);
        }
    };
    setZone(civicSquare_,survey::civicSquare);
    setZone(orchards_,survey::orchards);
    setZone(eastFields_,survey::eastFields);

    const auto ring=Highway::beltwayPlan();
    metropolitanBounds_.lo=metropolitanBounds_.hi=ring.front().center;
    for (unsigned i=1;i<ring.size();++i) {
        const auto a=ring[i-1u].center,b=ring[i].center;
        metropolitanBounds_.lo.x=std::min(metropolitanBounds_.lo.x,b.x);
        metropolitanBounds_.lo.z=std::min(metropolitanBounds_.lo.z,b.z);
        metropolitanBounds_.hi.x=std::max(metropolitanBounds_.hi.x,b.x);
        metropolitanBounds_.hi.z=std::max(metropolitanBounds_.hi.z,b.z);
        if (a.z==b.z) continue;
        const auto first=std::size_t((std::min(a.z,b.z)-bounds_.lo.z)/cellSize);
        const auto last=std::size_t((std::max(a.z,b.z)-bounds_.lo.z)/cellSize);
        for (auto row=first;row<=last;++row) beltwayEdges_[row].push_back(i);
    }
    placeFuelSites();
    std::vector<std::vector<V3>> rampRunways;
    for (unsigned i=0;i<survey::beltwayAccess.size();++i) {
        const auto& access=survey::beltwayAccess[i];
        const auto& street=streetBetween(access.junction,survey::firstRampTerminal+i);
        rampRunways.push_back(Highway::localRunway(street.at(street.length),street.heading(street.length,true),
            0u,survey::worldPosition(access.merge),access.side,access.entrance));
    }
    const auto ashFord=addRuralRoads();
    addMotorwayApproaches(rampRunways,false);
    extendStreetNetwork(rampRunways);
    addMotorwayApproaches(rampRunways,true);
    addAirportInterchange();
    addBeltwayInterchanges();

    for (unsigned i=0;i<streets_.size();++i) {
        auto& street=streets_[i];
        street.poolBegin=unsigned(pools_.size());
        if (street.kind!=StreetKind::Bridge && street.length>26.f) {
            const float spacing=street.outskirts?32.f:18.f;
            const unsigned count=unsigned((street.length-22.f)/spacing)+1;
            for (unsigned j=0;j<count;++j) {
                const unsigned seed=i*19997u+j*39703u+71u;
                if (random01(seed)<.36f) continue;
                const float s=11.f+(street.length-22.f)*(float(j)+.27f+.46f*random01(seed+1u))/float(count);
                const float surfaceGrade=std::abs(streetElevation(street,s+2.5f,0.f)-
                    streetElevation(street,s-2.5f,0.f))/5.f;
                if (surfaceGrade>.038f) continue;
                const float side=random01(seed+2u)<.5f?-1.f:1.f;
                const float offset=side*(street.halfWidth-rf::mix(1.15f,3.6f,random01(seed+3u)));
                V3 p=street.at(s,offset);
                p.y=streetElevation(street,s,offset)+.008f;
                const float depth=rf::mix(.0028f,.0105f,random01(seed+6u))*(1.f-surfaceGrade*15.f);
                pools_.push_back({p,rf::normalized(street.tangent(s)),street.lateral(s),rf::mix(1.2f,3.8f,random01(seed+4u)),
                    rf::mix(.43f,1.08f,random01(seed+5u)),depth,rf::mix(-1.f,1.f,random01(seed+7u))});
            }
        }
        street.poolEnd=unsigned(pools_.size());
    }
    highway_.build(*this,true);
    addSuburbanStreets();
    placeRegionalServices(false);
    addFrontageStreets();
    frontageStreetEnd_=static_cast<unsigned>(streets_.size());
    placeDestinations(false);
    addAirportRoads(ashFord);
    addAirportTurnarounds();
    formPortDistrict();
    addHighlandRoads();
    highway_.build(*this,true);
    // Reserve all slip roads before siting the outer forecourts.
    placeOuterFuelStops();
    // Append commercial lots without moving any previously published driveways.
    placeRegionalServices(true);
    placeDestinations(true);
    // Append after the survey to preserve every existing street ID. The
    // south portal feeds the existing split M40 entry and exit interchange.
    const auto& stadiumPass=tunnels::routes[0];
    const auto stadiumLink=addStreet(stadiumPass.from,stadiumPass.to,"Stadium Tunnel",
        StreetKind::Local,6.1f,1.35f,0,true,true);
    // Keep the central pitch foundation and the two ramp approaches
    // undisturbed. Bow gently under the eastern half of the stadium.
    streets_[stadiumLink].bend(stadiumPass.portal,stadiumPass.portal,23.f,0.f);
    indexStreet(stadiumLink);
    for (auto& s:streets_) s.tunnel=static_cast<unsigned char>(tunnels::survey(s));
    // Grade after the procedural survey so steeper land cannot delete a
    // residential connection, move a service or renumber roads in old saves.
    for (auto& node:junctions_) {
        auto& p=node.position;
        p.y=southern::grade(p.x,p.z,p.y);
    }
    for (auto& street:streets_) {
        const auto a=junctions_[street.junctions[0]].position,b=junctions_[street.junctions[1]].position;
        if (!southern::inHills(a.x,a.z) && !southern::inHills(b.x,b.z)) continue;
        street.start.y=a.y;
        street.direction.y=(b.y-a.y)/street.chord;
    }
    highway_.build(*this);
    planIntersections();
    roadMarkings_=buildApproachMarkings(*this);
    for (const auto& section:highway_.sections()) {
        for (const auto& station:section.stations) {
            const float edge=std::max(-section.edge(station,-1.f),section.edge(station,1.f))+6.f;
            streetBounds_.lo.x=std::min(streetBounds_.lo.x,station.center.x-edge);
            streetBounds_.lo.z=std::min(streetBounds_.lo.z,station.center.z-edge);
            streetBounds_.hi.x=std::max(streetBounds_.hi.x,station.center.x+edge);
            streetBounds_.hi.z=std::max(streetBounds_.hi.z,station.center.z+edge);
        }
    }
    railway_.build(*this);
}

const CityLayout& cityLayout() {
    static const CityLayout city;
    return city;
}

std::span<const unsigned> CityLayout::route(Venue venue) const {
    switch (venue) {
    case Venue::Westbank: return survey::race0;
    case Venue::River: return survey::race1;
    case Venue::Orchard: return survey::race3;
    case Venue::Lakeside: return survey::race2;
    case Venue::DocklandsSprint: return survey::docklandsSprint;
    case Venue::CrownSprint: return survey::crownSprint;
    case Venue::SouthgateSprint: return survey::southgateSprint;
    case Venue::ExchangeCircuit: return survey::exchangeCircuit;
    case Venue::MeridianCircuit: return survey::meridianCircuit;
    case Venue::QuaysideCircuit: return survey::quaysideCircuit;
    case Venue::QuarterMile: case Venue::HalfMile: return survey::dragRoute;
    case Venue::GlassportEndurance: return survey::cityEndurance;
    case Venue::OrchardEndurance: return survey::orchardEndurance;
    case Venue::HighridgeCircuit: return survey::highridgeCircuit;
    case Venue::WhiteBarnSprint: return survey::whiteBarnSprint;
    case Venue::GlasshouseCircuit: return survey::glasshouseCircuit;
    case Venue::EastfieldSprint: return survey::eastfieldSprint;
    case Venue::GranaryEndurance: return granaryCourse_;
    case Venue::VineyardSprint: return survey::vineyardSprint;
    case Venue::BeaconRidgeCircuit: return survey::beaconRidgeCircuit;
    case Venue::MoorlandEndurance: return survey::moorlandEndurance;
    case Venue::CrownPasturesCircuit: return survey::crownPasturesCircuit;
    case Venue::HedgerowSprint: return survey::hedgerowSprint;
    case Venue::CopperHillEndurance: return survey::copperHillEndurance;
    case Venue::CharterFieldsSprint: return survey::charterFieldsSprint;
    case Venue::MeadowgateCircuit: return survey::meadowgateCircuit;
    case Venue::OldMillSprint: return survey::oldMillSprint;
    case Venue::FenlandSprint: return survey::fenlandSprint;
    case Venue::SlateHillsEndurance: return survey::slateHillsEndurance;
    case Venue::NorthwoodCircuit: return survey::northwoodCircuit;
    case Venue::SlateFieldClassic: return survey::slateFieldClassic;
    case Venue::GranaryEnduranceTrail: return survey::granaryEnduranceTrail;
    case Venue::MillBrookCircuit: return survey::millBrookCircuit;
    case Venue::SouthGranarySprint: return survey::southGranarySprint;
    case Venue::MoorGateSprint: return survey::moorGateSprint;
    case Venue::BeltwayCircuit: case Venue::CrossCitySprint: case Venue::NorthSouthStaging:
    case Venue::NorthfieldsInterchangeCircuit: case Venue::MarketToMeadowSprint: case Venue::BeltwayStaging:
    case Venue::InnerBeltwayCircuit: case Venue::NorthLinkSprint: case Venue::HarborInterchangeCircuit:
    case Venue::OrchardExchangeSprint: case Venue::RunwayTwelveSprint: case Venue::RunwayThirtyDrag:
    case Venue::TowerCircuit:
    case Venue::NorthstarOval: case Venue::NorthstarInfield: case Venue::NorthstarSouth:
    case Venue::NorthstarEast: case Venue::NorthstarShore: case Venue::NorthstarGP:
    case Venue::NorthstarEndurance: return {};
    case Venue::Count: break;
    }
    throw std::invalid_argument("Unknown Glassport route");
}

const CityStreet& CityLayout::streetBetween(unsigned a,unsigned b) const {
    for (const auto id:junctions_.at(a).streets) {
        const auto& street=streets_[id];
        if (street.junctions[0]==b || street.junctions[1]==b) return street;
    }
    throw std::logic_error("Glassport has no street between junctions "+std::to_string(a)+" and "+std::to_string(b));
}

} // namespace relay
