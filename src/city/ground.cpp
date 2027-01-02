#include "city/salvage_sites.hpp"
#include "city/tunnels.hpp"
#include "city/stadium.hpp"
#include "northstar.hpp"
#include <iterator>
#include <string>
#include "city_layout.hpp"
#include "city_survey.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>
#include "city/layout_math.hpp"
#include "city/southern_ridge.hpp"
#include "city/forecourt.hpp"
#include "city/port.hpp"

namespace relay {

using namespace city_detail;

bool CityLayout::insideBeltway(V3 point) const {
    if (point.x<metropolitanBounds_.lo.x || point.x>metropolitanBounds_.hi.x ||
        point.z<metropolitanBounds_.lo.z || point.z>metropolitanBounds_.hi.z) return false;
    const auto ring=Highway::beltwayPlan();
    const auto row=std::size_t((point.z-bounds_.lo.z)/cellSize);
    bool inside=false;
    for (const auto edge:beltwayEdges_[row]) {
        const auto a=ring[edge-1u].center,b=ring[edge].center;
        if ((a.z>point.z)!=(b.z>point.z) && point.x<(b.x-a.x)*(point.z-a.z)/(b.z-a.z)+a.x)
            inside=!inside;
    }
    return inside;
}

LandUse CityLayout::landUse(V3 p) const {
    if (airport::contains(p)) return LandUse::Airport;
    if (civicSquare_.contains(p)) return LandUse::Civic;
    if (orchards_.contains(p)) return LandUse::Orchard;
    if (insideBeltway(p)) return LandUse::City;
    return eastFields_.contains(p)?LandUse::Orchard:LandUse::Meadow;
}

float CityLayout::urbanDensity(V3 p) const {
    if (!insideBeltway(p)) return 0.f;
    const float neighborhoods=std::max({districtDensity(p,{525,48},360.f,620.f)*.43f,
        districtDensity(p,{906,317},416.f,414.f)*.38f,districtDensity(p,{565,824},350.f,380.f)*.33f,
        districtDensity(p,{132,405},415.f,381.f)*.37f,districtDensity(p,{569,102},247.f,226.f)*.76f,
        districtDensity(p,{121,355},250.f,230.f)*.50f,districtDensity(p,{841,193},331.f,272.f)*.42f,
        districtDensity(p,{901,504},278.f,254.f)*.27f});
    return std::max({centralDensity(p),neighborhoods,.34f});
}

float CityLayout::streetElevation(const CityStreet& street,float along,float offset) const {
    const float junctionDistance=std::min(along-junctions_[street.junctions[0]].radius,
        street.length-along-junctions_[street.junctions[1]].radius);
    const float fade=smooth(junctionDistance/8.f);
    const float u=rf::clamp(std::abs(offset)/street.halfWidth);
    float curb=smooth((std::abs(offset)-street.halfWidth)/CityStreet::curbRampWidth);
    if (street.rampDirection) curb*=smooth((street.length-along)/Highway::rampGroundBlendLength);
    if (curb>0.f) {
        curb*=smooth(salvage_sites::edge(street.at(along,offset))/1.1f);
        if (const auto* cell=serviceCell(street.at(along,offset))) {
            for (const unsigned id:cell->garages) {
                const auto& garage=garages_[id];
                if (&street==&streets_[garage.approach.street] && offset*garage.streetSide>0.f)
                    curb*=smooth((std::abs(along-garage.approach.along)-garage.entranceHalfWidth())/1.1f);
            }
            for (const unsigned id:cell->fuel) {
                const auto& site=fuelSites_[id];
                if (&street!=&streets_[site.approach.street] || offset*site.streetSide<=0.f) continue;
                const float distance=std::min(std::abs(along-site.approach.along),std::abs(along-site.departure.along));
                curb*=smooth((distance-site.throatHalfWidth(site.apron))/1.05f);
            }
            if (!cell->destinations.empty())
                curb*=smooth(destinationLaneEdge(street.at(along,offset))/1.05f);
        }
    }
    const float arch=std::sin(rf::pi*rf::clamp(along/street.length));
    const auto& first=junctions_[street.junctions[0]];
    const auto& last=junctions_[street.junctions[1]];
    const float usable=street.length-first.radius-last.radius;
    float grade=usable>2.f?smooth((along-first.radius)/usable):smooth(along/street.length);
    // Ease into a constant climbing grade rather than concentrating the
    // height change at mid-block. The intersection tables stay level.
    const auto a=first.position,b=last.position;
    if (usable>2.f && (southern::inHills(a.x,a.z) || southern::inHills(b.x,b.z))) {
        const float u=rf::clamp((along-first.radius)/usable);
        const float ease=std::min(.15f,14.f/usable);
        const float t=std::min(u,1.f-u);
        const float rise=(t<ease?t*t/(2.f*ease):t-.5f*ease)/(1.f-ease);
        grade=u<.5f?rise:1.f-rise;
    }
    const float circuit=street.circuitWeight(along);
    float verge=CityStreet::curbRise*curb,crossfall=0.f;
    if (circuit>0.f) {
        const float edge=std::abs(offset)-street.halfWidth;
        const float kerb=street.circuit==CircuitSection::BankedBend?
            .064f*smooth(edge/.34f)*smooth((CityStreet::circuitKerbWidth-edge)/.41f):0.f;
        verge=rf::mix(verge,kerb-.013f*std::clamp(edge-CityStreet::circuitKerbWidth,0.f,12.1f),circuit);
        if (street.circuit==CircuitSection::BankedBend) {
            const float fraction=along/street.length;
            const float banking=.043f*smooth((fraction-.25f)/.17f)*smooth((.79f-fraction)/.20f);
            crossfall=std::clamp(offset,-street.halfWidth-3.f,street.halfWidth+3.f)*banking;
        }
    }
    // Depress the widened Southhaven crossing 16 cm under the surveyed
    // M6 deck. Both ramp junctions retain their original height and grade.
    if (street.junctions[0]==1595u && street.junctions[1]==1596u && street.kind==StreetKind::Avenue)
        crossfall-=.16f*arch*arch*fade;
    const float base=rf::mix(first.position.y,last.position.y,grade);
    return (street.tunnel?tunnels::floor(street,along,base):base)+
        fade*.058f*(1.f-u*u)+verge+crossfall+
        (street.kind==StreetKind::Bridge?.58f*arch*arch*fade:0.f);
}

float CityLayout::waterDistance(float x,float z) const {
    const V3 p{x,0.f,z};
    float distance=portGraded_?port::distance(x,z):80.f;
    for (const unsigned i:riverSpans(x,z)) {
        const auto& a=river_[i];
        const auto& b=river_[i+1];
        distance=std::min(distance,segmentDistance(p,a.position,b.position)-(a.halfWidth+b.halfWidth)*.5f);
    }
    if (x>335.f && x<760.f && z>-59.f && z<373.f) {
        float gap=80.f;
        for (std::size_t i=0,j=lake_.size()-1;i<lake_.size();j=i++) {
            V3 a=lake_[j],b=lake_[i];
            a.y=b.y=0.f;
            gap=std::min(gap,segmentDistance(p,a,b));
        }
        distance=std::min(distance,inside(p,lake_)?-gap:gap);
    }
    return distance;
}

bool CityLayout::waterAt(float x,float z) const {
    if (portGraded_ && port::wet(x,z)) return true;
    const V3 p{x,0.f,z};
    const auto contains=[&](V3 a,V3 b,V3 c) {
        const float ab=rf::cross(b-a,p-a).y,bc=rf::cross(c-b,p-b).y,ca=rf::cross(a-c,p-c).y;
        return (ab>=0.f && bc>=0.f && ca>=0.f) || (ab<=0.f && bc<=0.f && ca<=0.f);
    };
    for (const unsigned i:riverSpans(x,z)) {
        const auto a=riverBank(i,-1.f),b=riverBank(i+1,-1.f),c=riverBank(i+1,1.f),d=riverBank(i,1.f);
        if (x<std::min({a.x,b.x,c.x,d.x}) || x>std::max({a.x,b.x,c.x,d.x}) ||
            z<std::min({a.z,b.z,c.z,d.z}) || z>std::max({a.z,b.z,c.z,d.z})) continue;
        if (contains(a,b,c) || contains(a,c,d)) return true;
    }
    return x>335.f && x<760.f && z>-59.f && z<373.f && inside(p,lake_);
}

std::optional<float> CityLayout::waterCrossing(float x,float z) const {
    const auto road=locate(x,z);
    if (road.edge>road.sidewalk()+.12f) return {};
    const float height=sampleHeight(road,x,z);
    return height>waterLevel+.48f?std::optional<float>{height}:std::nullopt;
}

bool CityLayout::markingFits(unsigned street,V3 p) const {
    const int cell=cellIndex(p.x,p.z);
    if (cell<0) return false;
    const auto& local=cells_[std::size_t(cell)];
    const auto& road=streets_[street];
    for (const unsigned id:local.junctions) {
        if (road.rampDirection && id==road.junctions[1]) continue;
        const auto& junction=junctions_[id];
        if (rf::flatDistance(p,junction.position)<junction.radius+.12f) return false;
    }
    for (const unsigned id:local.roads) {
        if (id==street) continue;
        const auto& other=streets_[id];
        const auto [along,offset]=other.project(p);
        if (along>=0.f && along<=other.length && std::abs(offset)<other.halfWidth+.22f) return false;
    }
    return true;
}

CityLayout::GroundLocation CityLayout::locate(float x,float z,bool includeSidewalk,float* pavedEdge) const {
    const int cell=cellIndex(x,z);
    GroundLocation best;
    if (cell<0) return best;
    const auto& local=cells_[std::size_t(cell)];
    const V3 p{x,0.f,z};
    for (const unsigned id:local.junctions) {
        const auto& junction=junctions_[id];
        const float radial=rf::flatDistance(p,junction.position);
        float roadEdge=radial-junction.radius;
        if (junction.streets.size()==1u) {
            const auto& feeder=streets_[junction.streets.front()];
            if (feeder.rampDirection && feeder.junctions[1]==id) {
                // Both on- and off-ramps are surveyed from the city out.
                // Continue the asphalt below the deck, across both shoulders.
                // The old radial pavement drew a raised arc right through it.
                const V3 axis=feeder.heading(feeder.length,true);
                const auto delta=p-junction.position;
                const float along=rf::dot(delta,axis);
                const float across=std::abs(rf::dot(delta,rf::cross(V3{0,1,0},axis)));
                // Reuse the tapered verge width as room for the first
                // curve to pull the outer shoulder away from the tangent.
                const float flare=feeder.sidewalk*smooth(along/Highway::rampGroundBlendLength);
                roadEdge=std::min(roadEdge,std::max({-along,along-Highway::rampGroundBlendLength,
                    across-feeder.halfWidth-.22f-flare}));
            }
        }
        const float edge=roadEdge-(includeSidewalk?junction.sidewalk:0.f);
        if (pavedEdge) *pavedEdge=std::min(*pavedEdge,roadEdge-junction.sidewalk);
        if (edge<best.edge) best={nullptr,&junction,0.f,radial,edge};
    }
    for (const unsigned id:local.roads) {
        const auto& street=streets_[id];
        const auto [along,offset]=street.project(p);
        if (along<0.f || along>street.length) continue;
        const float roadEdge=std::abs(offset)-street.halfWidth;
        const float sidewalk=includeSidewalk || pavedEdge?street.vergeWidth(along,offset):0.f;
        const float edge=roadEdge-(includeSidewalk?sidewalk:0.f);
        if (pavedEdge) *pavedEdge=std::min(*pavedEdge,roadEdge-sidewalk);
        if (edge<best.edge) best={&street,nullptr,along,offset,edge};
    }
    return best;
}

float CityLayout::islandClearance(V3 p) const {
    float clear=100.f;
    if (const auto* cell=serviceCell(p)) for (auto id:cell->junctions) {
        const auto& node=junctions_[id];
        if (node.islandRadius>0.f)
            clear=std::min(clear,rf::flatDistance(p,node.position)-node.islandRadius-.12f);
    }
    return clear;
}

float CityLayout::roadClearance(V3 position) const {
    return locate(position.x,position.z).edge;
}

CityPaving CityLayout::paving(float x,float z) const {
    const V3 p{x,0.f,z};
    float verge=100.f;
    const auto location=locate(x,z,false,&verge);
    const auto* road=location.street;
    const float apron=drivewayWeight(p);
    if (apron>0.f) verge=std::min(verge,(.5f-apron)*2.f);
    // Include the full paved envelope in the road contour. This cuts the
    // kerb at each driveway without drawing a second coplanar apron.
    const float stadiumLane=stadium::nearby(p,16.f)?std::min(stadium::edge(p),stadium::access(p)):100.f;
    const float salvageLane=salvage_sites::edge(p);
    const float drivingLane=std::min({salvageLane,fuelLaneEdge(p),destinationLaneEdge(p),northstar::parkingEdge(p),stadiumLane});
    verge=std::min(verge,drivingLane);
    const auto& square=civicSquare_;
    if (x>=square.bounds.lo.x-9.f && x<=square.bounds.hi.x+9.f &&
        z>=square.bounds.lo.z-9.f && z<=square.bounds.hi.z+9.f) {
        float distance=100.f;
        for (unsigned i=0;i<square.points.size();++i)
            distance=std::min(distance,segmentDistance(p,square.points[i],square.points[(i+1u)%square.points.size()]));
        verge=std::min(verge,square.contains(p)?-distance:distance);
    }
    // The curb band fades across an apron while its outer pavement stays part of the same mesh.
    // Express the throat falloff in curb metres. With no driveway the
    // kerb starts at road zero and finishes at the full physical width.
    const float apronEdge=CityStreet::curbRampWidth*(apron/.34f-1.f);
    const float kerb=std::max({location.edge-CityStreet::curbRampWidth,apronEdge,.23f-drivingLane});
    return {std::min(location.edge,drivingLane),verge,kerb,sampleHeight(location,x,z),road?road->kind:StreetKind::Local,
        apron>.5f || stadiumLane<0.f || salvageLane<0.f,road && road->circuitWeight(location.along)>.32f,road,location.junction};
}

V3 CityPaving::sidewalkUV(V3 position,V3 reference) const {
    // One texture repeat covers four .65 m pavers along the curb and four .40 m rows across it.
    constexpr float alongRepeat=tileAlong, acrossRepeat=tileAcross, turn=2.f*rf::pi;
    constexpr float shoulder=CityStreet::curbRampWidth;
    if (street) {
        const auto [along,offset]=street->project(position);
        return {along/alongRepeat,0,(std::abs(offset)-street->halfWidth-shoulder)/acrossRepeat};
    }
    if (junction) {
        const auto delta=position-junction->position;
        const auto anchor=reference-junction->position;
        const float at=std::atan2(anchor.z,anchor.x);
        const float angle=at+std::remainder(std::atan2(delta.z,delta.x)-at,turn);
        const float rings=std::max(1.f,std::round(turn*(junction->radius+shoulder)/alongRepeat));
        return {angle*rings/turn,0,(std::hypot(delta.x,delta.z)-junction->radius-shoulder)/acrossRepeat};
    }
    return {position.x/alongRepeat,0,position.z/acrossRepeat};
}

RoadPoint CityLayout::nearestRoad(V3 position,bool publicOnly) const {
    RoadPoint best{};
    float nearest=std::numeric_limits<float>::infinity();
    const auto consider=[&](unsigned i) {
        const auto& road=streets_[i];
        if (publicOnly && road.access!=CityStreet::AirportAccess::Public) return;
        const float along=rf::clamp(road.project(position).along,0.f,road.length);
        const auto planar=road.at(along)-position;
        const float distance=planar.x*planar.x+planar.z*planar.z;
        if (distance<nearest || (distance==nearest && i<best.street)) {
            nearest=distance;
            best={i,along};
        }
    };
    const int cell=cellIndex(position.x,position.z);
    if (cell>=0) {
        for (const auto i:cells_[std::size_t(cell)].roads) consider(i);
        // The road cell index includes at least 30 metres of padding on every side.
        if (nearest<=30.f*30.f) return best;
    }
    for (unsigned i=0;i<streets_.size();++i) consider(i);
    return best;
}

V3 CityLayout::roadPosition(RoadPoint point) const {
    auto p=streets_[point.street].at(point.along);
    p.y=elevation(p.x,p.z);
    return p;
}

float CityLayout::landElevation(float x,float z) const {
    const float water=waterDistance(x,z);
    float hills=southern::uplands(x,z,terrainProfile(x,z));
    if (portGraded_ && x>2520.f && z<-2120.f) {
        hills=port::grade(x,z,hills);
        if (port::reserved(x,z) && z<=-3000.f && x>=3070.f)
            return water<0.f?waterLevel-4.f:hills;
    }
    return water<0.f?waterLevel-.11f-3.7f*smooth(-water/19.f):
        rf::mix(waterLevel-.11f,hills,smooth(water/13.f));
}

float CityLayout::sampleHeight(const GroundLocation& location,float x,float z) const {
    float height;
    // The circuit entrance continues on the raceway surface. Leave the
    // carriageway open across the end of the public street's radial curb.
    if (location.junction && location.edge>0.f && x>northstar::origin.x+360.f &&
        northstar::reserved({x,0.f,z}) && northstar::edge({x,0.f,z},northstar::Route::Access)<=0.f)
        return northstar::origin.y;
    const float sidewalk=location.sidewalk();
    const float blendEnd=std::max(8.f,sidewalk+3.6f);
    if (location.edge>blendEnd) {
        height=landElevation(x,z);
    } else {
        const float street=location.junction?location.junction->position.y+
            (sidewalk>0.f?CityStreet::curbRise*smooth(location.edge/CityStreet::curbRampWidth):0.f):
            streetElevation(*location.street,location.along,location.offset);
        height=location.edge<=sidewalk?street:
            rf::mix(street,landElevation(x,z),smooth((location.edge-sidewalk)/(blendEnd-sidewalk)));
    }
    const V3 position{x,0.f,z};
    if (const auto* cell=serviceCell(position)) {
        for (const unsigned id:cell->garages) {
            const auto& site=garages_[id];
            height=rf::mix(height,site.door.y,site.pavingWeight(position));
        }
        for (const unsigned id:cell->fuel) {
            const auto& site=fuelSites_[id];
            const float paving=site.pavingWeight(position);
            if (paving<=0.f) continue;
            const float ramp=rf::dot(position-site.forecourt,site.outward)/site.apron;
            height=rf::mix(height,site.forecourt.y,paving*(1.f-smooth(ramp)));
        }
        for (const unsigned id:cell->destinations) {
            const auto& site=destinations_[id];
            height=rf::mix(height,site.front.y,site.gradingWeight(position));
        }
    }
    // Cut a level viewing platform into the bank above Clover Close.
    // Blend it back into the footway without touching the carriageway.
    if (x<southern::lookoutX-7.f && x>southern::lookoutX-40.f && std::abs(z-southern::lookoutZ)<22.f) {
        const float into=southern::lookoutX-x;
        const float cut=std::min({(into-7.f)/1.8f,(40.f-into)/8.f,
            (22.f-std::abs(z-southern::lookoutZ))/8.f});
        // Continue the pavement uphill to the entry, without leaving the
        // natural shoulder as a berm between the footpath and terrace.
        float approach=108.16f;
        if (into<16.f && location.street) {
            const float curb=streetElevation(*location.street,location.along,location.offset);
            approach=rf::mix(curb,approach,smooth((into-7.f)/9.f));
        }
        height=rf::mix(height,approach,smooth(cut));
    }
    if (stadium::nearby(position,18.f) && location.edge>0.f) {
        const auto& apron=stadium::nearest(stadium::lots,position);
        const auto& lane=stadium::nearest(stadium::drives,position);
        const float gap=apron.edge(position);
        const float ramp=lane.edge(position);
        const float blend=smooth(location.edge/15.f);
        if (gap<14.f) height=rf::mix(height,apron.level,blend*smooth(1.f-gap/14.f));
        if (ramp<3.f && gap>0.f && (location.street || location.junction)) {
            // The nearest road can switch between its centreline and a
            // junction disc inside one driveway. Use the same ramp on both.
            const float edge=location.junction?location.junction->position.y:
                streetElevation(*location.street,location.along,
                    std::copysign(location.street->halfWidth,location.offset));
            const float t=location.edge/(location.edge+gap);
            // Parabolic transitions onto a constant grade avoid a steep
            // midpoint while meeting both pavements with a level tangent.
            constexpr float easing=.16f;
            const float end=std::min(t,1.f-t);
            const float grade=(end<easing?end*end/(2.f*easing):end-easing*.5f)/(1.f-easing);
            height=rf::mix(height,rf::mix(edge,lane.level,t<.5f?grade:1.f-grade),smooth(1.f-ramp/3.f));
        }
    }
    // Extend the track-side terrace to the road embankment, then taper
    // the other three edges into the meadow. Preserve the road crown.
    if (location.edge>0.f) if (const auto* yard=salvage_sites::nearby(position,24.f)) {
        const float margin=yard->harbor?6.f:24.f;
        const float gap=std::max({yard->gate.x-yard->streetDistance-x,
            x-yard->gate.x-salvage_sites::depth,std::abs(z-yard->gate.z)-salvage_sites::halfLength});
        const float blend=smooth(1.f-gap/margin)*smooth(location.edge/1.5f);
        height=rf::mix(height,yard->gate.y,blend);
    }
    const float visitor=northstar::parkingEdge(position);
    if (visitor<1.2f) height=rf::mix(northstar::origin.y,height,smooth(visitor/1.2f));
    height+=northstar::bankRise(position);
    return rf::mix(height,airport::grade,airport::parkingDriveWeight(position));
}

float CityLayout::elevation(float x,float z) const {
    return sampleHeight(locate(x,z),x,z);
}

float CityLayout::poolDepth(const GroundLocation& g,float x,float z) const {
    if (!g.street || g.edge>0.f) return 0.f;
    float depth=0.f;
    for (unsigned i=g.street->poolBegin;i<g.street->poolEnd;++i) {
        const auto& pool=pools_[i];
        const V3 d{x-pool.position.x,0.f,z-pool.position.z};
        const float along=rf::dot(d,pool.forward)/pool.length;
        if (std::abs(along)>=1.f) continue;
        const float across=rf::dot(d,pool.side)/pool.width;
        const float radialSquare=along*along+across*across;
        if (radialSquare>=1.f) continue;
        const float radial=std::sqrt(radialSquare);
        const float rim=radial<.001f?1.f:pool.rim(along/radial,across/radial);
        depth=std::max(depth,pool.depth*pool.basin(radial/rim));
    }
    return depth;
}

SurfaceContact CityLayout::contact(const GroundLocation& g,float x,float z) const {
    const V3 position{x,0.f,z};
    if (northstar::parkingEdge(position)<=0.f || (g.edge>0.f && salvage_sites::reserved(position,0.f)))
        return baseContact(Surface::Asphalt);
    if (drivewayWeight(position)>.50f) {
        if (std::min(fuelLaneEdge(position),destinationLaneEdge(position))<=0.f) return baseContact(Surface::Asphalt);
        return baseContact(Surface::Concrete);
    }
    auto asphalt=baseContact(Surface::Asphalt);
    asphalt.roughness=.16f;
    asphalt.waterDepth=poolDepth(g,x,z);
    if (g.edge<=0.f || stadium::reserved(position,.01f)) return asphalt;
    if (northstar::reserved(position)) {
        const float edge=northstar::pavementEdge(position);
        if (edge<=0.f) {
            asphalt.roughness=.12f;
            return asphalt;
        }
        if (edge<.9f) return baseContact(Surface::Kerb);
        if (edge<4.f || (std::abs(x-northstar::origin.x)<77.f &&
            z>northstar::origin.z+220.f && z<northstar::origin.z+231.f)) return baseContact(Surface::Concrete);
    }
    switch (airport::pavementAt(position)) {
    case airport::Pavement::Asphalt: return asphalt;
    case airport::Pavement::Concrete: return baseContact(Surface::Concrete);
    case airport::Pavement::Turf: break;
    }
    if (civicSquare_.contains({x,0.f,z})) return baseContact(Surface::Concrete);
    // Keep street, pool and service-lane contacts above. Interlocking
    // concrete pavers transmit their joints but carry no loose material.
    if (portGraded_ && port::paved(x,z) && !port::wet(x,z)) {
        auto blocks=baseContact(Surface::Concrete);
        blocks.roughness=.32f;
        blocks.compaction=1.f;
        return blocks;
    }
    auto apron=baseContact(g.street && g.street->kind==StreetKind::Orchard?Surface::Gravel:Surface::Concrete);
    apron.roughness=.45f;
    auto grass=baseContact(Surface::Grass);
    grass.roughness=.78f;
    grass.compaction=.40f;
    const float sidewalk=g.sidewalk();
    if (g.edge>=sidewalk && city_detail::forecourtEdge(*this,position,g.edge-sidewalk)<=0.f)
        return baseContact(Surface::Concrete);
    if (g.edge>sidewalk+.83f) return grass;
    const float circuit=g.street?g.street->circuitWeight(g.along):0.f;
    if (circuit>0.f) {
        const bool kerb=g.street->circuit==CircuitSection::BankedBend && g.edge<CityStreet::circuitKerbWidth;
        auto raceSurface=baseContact(kerb?Surface::Kerb:Surface::Concrete);
        raceSurface.roughness=kerb?.36f:.23f;
        apron=blend(apron,raceSurface,circuit);
    }
    return blend(blend(asphalt,apron,smooth(g.edge/rf::mix(.60f,.48f,circuit))),grass,smooth((g.edge-sidewalk)/.83f));
}

GroundSample CityLayout::ground(float x,float z,bool withNormal) const {
    const auto location=locate(x,z);
    constexpr float step=.15f;
    const V3 normal=withNormal?rf::normalized(V3{elevation(x-step,z)-elevation(x+step,z),2.f*step,
        elevation(x,z-step)-elevation(x,z+step)}):V3{0,1,0};
    return {sampleHeight(location,x,z),normal,contact(location,x,z)};
}

GroundSample CityLayout::tirePatch(V3 p,V3 direction,float radius,float tread) const {
    V3 forward=rf::normalized({direction.x,0.f,direction.z});
    if (rf::dot(forward,forward)<.5f) forward={0,0,1};
    const V3 side=rf::cross({0,1,0},forward);
    const float lateral=std::max(.02f,tread*.40f),longitudinal=std::max(.02f,radius*.38f);
    const auto sample=[&](V3 offset) { return ground(p.x+offset.x,p.z+offset.z); };
    const auto center=sample({});
    const auto a=sample(side*(-lateral)),b=sample(side*lateral);
    const auto c=sample(forward*(-longitudinal)),d=sample(forward*longitudinal);
    const V3 normal=rf::normalized(V3{0,1,0}-side*((b.height-a.height)/(2.f*lateral))-
        forward*((d.height-c.height)/(2.f*longitudinal)));
    auto material=blend(center.material,blend(blend(a.material,b.material,.5f),blend(c.material,d.material,.5f),.375f),.60f);
    material.surface=center.material.surface;
    return {std::max({center.height,(a.height+b.height)*.5f-.008f,(c.height+d.height)*.5f-radius*.075f}),normal,material};
}

std::pair<V3,V3> CityLayout::recoveryPoint(V3 position,V3 preferredHeading) const {
    if (const auto deck=highway_.recovery(position,preferredHeading)) return *deck;
    float best=std::numeric_limits<float>::max();
    V3 destination{},heading{};
    const V3 preferred=rf::normalized({preferredHeading.x,0.f,preferredHeading.z});
    const bool hasHeading=rf::dot(preferred,preferred)>.5f;
    for (const auto& road:streets_) {
        if (road.access!=CityStreet::AirportAccess::Public) continue;
        const auto projection=road.project(position);
        const float near=std::min(junctions_[road.junctions[0]].radius+2.4f,road.length*.42f);
        const float far=std::min(junctions_[road.junctions[1]].radius+2.4f,road.length*.42f);
        const float s=std::clamp(projection.along,near,road.length-far);
        const float facing=rf::dot(road.heading(s,true),preferred);
        const bool forward=road.travelDirection()?road.travelDirection()>0:
            hasHeading?facing>=0.f:projection.offset>=0.f;
        auto p=road.at(s,road.laneCenter(forward,0));
        const float distance=rf::flatDistance(position,road.at(s))+(hasHeading?4.5f*(1.f-std::abs(facing)):0.f);
        if (distance>=best || islandClearance(p)<2.7f) continue;
        best=distance;
        p.y=elevation(p.x,p.z);
        destination=p;
        heading=road.heading(s,forward);
    }
    return {destination,heading};
}

std::pair<V3,V3> CityLayout::closestStreetRecovery(V3 position,V3 preferredHeading) const {
    float best=std::numeric_limits<float>::max();
    std::pair<V3,V3> result{};
    const V3 preferred=rf::normalized({preferredHeading.x,0.f,preferredHeading.z});
    for (const auto& road:streets_) {
        if (road.access!=CityStreet::AirportAccess::Public) continue;
        const float endMargin=std::min(2.f,road.length*.35f);
        const float s=std::clamp(road.project(position).along,endMargin,road.length-endMargin);
        for (const bool forward:{true,false}) {
            if (road.travelDirection() && forward!=(road.travelDirection()>0)) continue;
            const V3 heading=road.heading(s,forward);
            for (unsigned lane=0;lane<road.lanesPerDirection();++lane) {
                const auto p=road.at(s,road.laneCenter(forward,lane));
                const float gap=rf::flatDistance(position,p)+.002f*(1.f-rf::dot(heading,preferred));
                if (gap>=best || islandClearance(p)<2.7f) continue;
                const float height=elevation(p.x,p.z);
                if (height<=waterLevel+.48f && waterAt(p.x,p.z)) continue;
                best=gap;
                result={{p.x,height,p.z},heading};
            }
        }
    }
    return best<std::numeric_limits<float>::max()?result:recoveryPoint(position,preferredHeading);
}

} // namespace relay
