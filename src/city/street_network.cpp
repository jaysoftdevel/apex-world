#include <iterator>
#include <string>
#include "city_layout.hpp"
#include "northstar.hpp"
#include "city_survey.hpp"

#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include "city/layout_math.hpp"
#include "city/spatial_index.hpp"

namespace relay {

using namespace city_detail;

namespace {

struct SuburbanBlock {
    V3 point;
    unsigned junction;
    float gap;
};

struct SuburbanLink {
    float score;
    unsigned from;
    unsigned to;
    bool established;
};

struct SuburbanLinkLess {
    bool operator()(const SuburbanLink& a,const SuburbanLink& b) const noexcept {
        if (a.score!=b.score) return a.score<b.score;
        if (a.established!=b.established) return a.established<b.established;
        if (a.from!=b.from) return a.from<b.from;
        return a.to<b.to;
    }
};

} // namespace

bool CityLayout::streetLinkClear(V3 from,V3 to,unsigned attachment,float verge,unsigned arrival) const {
    if (airport::siteIntersects(from,to,verge+4.f)) return false;
    const auto flat=[](V3 p) { return V3{p.x,0.f,p.z}; };
    const auto direction=rf::normalized(flat(to-from));
    const auto joins=[&](unsigned end,V3 outgoing) {
        if (end>=junctions_.size()) return true;
        const auto& junction=junctions_[end];
        for (const auto id:junction.streets) {
            const auto& street=streets_[id];
            const bool forward=street.junctions[0]==end;
            if (rf::dot(outgoing,street.heading(forward?0.f:street.length,forward))>.76f) return false;
        }
        return true;
    };
    if (!joins(attachment,direction) || !joins(arrival,direction*(-1.f))) return false;
    const float length=rf::flatDistance(from,to);
    const unsigned steps=std::max(1u,unsigned(std::ceil(length/5.f)));
    for (unsigned sample=0;sample<=steps;++sample) {
        const float fraction=float(sample)/float(steps);
        const float distance=length*fraction;
        const auto point=rf::mix(from,to,fraction);
        if (northstar::district(point,verge+21.f)) return false;
        if (airport::reservesApproach(point,verge+15.f) || airport::reservesParkway(point,verge+11.f)) return false;
        const int index=cellIndex(point.x,point.z);
        if (index<0 || civicSquare_.contains(point) || occupiesGarage(point,12.f)) return false;
        for (const auto& fuel:fuelSites_)
            if (!fuel.name.empty() && fuel.occupies(point,12.f)) return false;
        const auto& cell=cells_[std::size_t(index)];
        for (const auto id:cell.junctions) {
            if (id==attachment || id==arrival) continue;
            const auto& node=junctions_[id];
            if (rf::flatDistance(point,node.position)<node.radius+node.sidewalk+verge) return false;
        }
        for (const auto id:cell.roads) {
            const auto& street=streets_[id];
            const float edge=street.halfWidth+street.sidewalk+verge;
            if ((street.junctions[0]==attachment || street.junctions[1]==attachment) &&
                distance<edge*1.65f) continue;
            if ((street.junctions[0]==arrival || street.junctions[1]==arrival) &&
                length-distance<edge*1.65f) continue;
            const float along=std::clamp(street.project(point).along,0.f,street.length);
            if (rf::flatDistance(point,street.at(along))<edge) return false;
        }
    }
    return true;
}

void CityLayout::extendStreetNetwork(std::span<const std::vector<V3>> runways) {
    constexpr unsigned none=~0u;
    const auto ordinates=[](float first,float last,unsigned seed) {
        std::vector<float> result;
        for (float value=first;value<=last;) {
            result.push_back(value);
            const float edge=smooth((std::abs(value)-850.f)/1320.f);
            value+=rf::mix(110.f,152.f,edge)+26.f*random01(seed++);
        }
        return result;
    };
    const auto xs=ordinates(-2535.f,2450.f,46937u),zs=ordinates(-2600.f,2460.f,72167u);
    const unsigned width=unsigned(xs.size()),height=unsigned(zs.size()),count=width*height;
    struct LotNode {
        V3 position;
        unsigned component, id;
        bool available;
    };
    struct Alignment { V3 a,b; unsigned first, last, name; bool bridge{}, avenue{}, diagonal{}, active=true; };
    std::vector<LotNode> nodes(count,LotNode{{},0u,none,false});
    std::vector<Alignment> plan;
    std::vector<std::vector<unsigned>> draft(cells_.size());
    const auto addAlignment=[&](Alignment alignment) {
        const unsigned id=unsigned(plan.size());
        plan.push_back(alignment);
        index(alignment.a,alignment.b,23.f,[&](Cell& cell) {
            draft[std::size_t(&cell-cells_.data())].push_back(id);
        });
        return id;
    };
    const auto component=[&](unsigned vertex) {
        while (nodes[vertex].component!=vertex) {
            nodes[vertex].component=nodes[nodes[vertex].component].component;
            vertex=nodes[vertex].component;
        }
        return vertex;
    };
    const auto drySegment=[&](V3 a,V3 b) {
        const unsigned samples=std::max(1u,unsigned(std::ceil(rf::flatDistance(a,b)/7.f)));
        for (unsigned j=0;j<=samples;++j) {
            const auto p=rf::mix(a,b,float(j)/float(samples));
            if (waterDistance(p.x,p.z)<11.f) return false;
        }
        return true;
    };
    const auto insideDistrict=[&](V3 a,V3 b) {
        const unsigned samples=std::max(1u,unsigned(std::ceil(rf::flatDistance(a,b)/27.f)));
        for (unsigned j=0;j<=samples;++j) {
            const auto p=rf::mix(a,b,float(j)/float(samples));
            if (!insideBeltway(p)) return false;
        }
        return true;
    };
    const auto horizontal=[](V3 v) { return rf::normalized(V3{v.x,0.f,v.z}); };
    const auto alignmentClear=[&](const Alignment& candidate) {
        const auto start=candidate.a,end=candidate.b;
        const auto first=candidate.first,last=candidate.last;
        const float spacing=candidate.bridge || candidate.avenue?23.f:19.f;
        const unsigned samples=unsigned(std::ceil(rf::flatDistance(start,end)/5.f));
        for (unsigned j=0;j<=samples;++j) {
            const auto p=rf::mix(start,end,float(j)/float(samples));
            const int cell=cellIndex(p.x,p.z);
            if (cell<0) return false;
            for (const auto id:draft[std::size_t(cell)]) {
                const auto& road=plan[id];
                if (!road.active) continue;
                const bool atFirst=first!=none && (road.first==first || road.last==first);
                const bool atLast=road.first==last || road.last==last;
                if (atFirst || atLast) {
                    const auto here=atFirst?start:end;
                    const auto that=atFirst?end:start;
                    const auto other=(road.first==(atFirst?first:last))?road.b:road.a;
                    if (rf::dot(horizontal(that-here),horizontal(other-here))>.84f) return false;
                    if (rf::flatDistance(p,here)<39.f) continue;
                }
                const float distance=segmentDistance({p.x,0.f,p.z},
                    {road.a.x,0.f,road.a.z},{road.b.x,0.f,road.b.z});
                if (distance<spacing) return false;
            }
        }
        return true;
    };

    for (unsigned z=0;z<height;++z) for (unsigned x=0;x<width;++x) {
        const unsigned key=z*width+x;
        auto& node=nodes[key];
        const float east=xs[x],north=zs[z];
        // Alignments flow in different directions on either side of the river and across the hills.
        // Apply the same warp to neighboring streets so the district blocks stay connected.
        const float e=east+92.f*std::sin(north/255.f+east/1030.f)+45.f*std::sin((north-east)/264.f);
        const float n=north+105.f*std::sin(east/286.f-north/1220.f)+46.f*std::sin((east+north)/280.f);
        const float jitterX=(random01(key*6871u+417u)-.5f)*9.f;
        const float jitterZ=(random01(key*1451u+2059u)-.5f)*9.f;
        auto p=rf::rotate(V3{e+jitterX,0.f,n+jitterZ},.19f);
        p.y=terrainProfile(p.x,p.z);
        node.position=p;
        node.component=key;
        node.available=insideBeltway(p) && waterDistance(p.x,p.z)>25.f &&
            sidewalkClearance(p)>17.f && streetLinkClear(p,p) && !nearRampRunway(p,p,runways,24.f);
    }
    const auto connect=[&](unsigned from,unsigned to,unsigned line,bool avenue,bool diagonal) {
        const auto& a=nodes[from];
        const auto& b=nodes[to];
        if (!a.available || !b.available || !insideDistrict(a.position,b.position)) return none;
        const bool bridge=!drySegment(a.position,b.position);
        const float verge=bridge || avenue?16.5f:10.4f;
        if (nearRampRunway(a.position,b.position,runways,verge+Highway::rampHalfWidth+2.f) ||
            !streetLinkClear(a.position,b.position,none,verge)) return none;
        if (bridge) {
            if (diagonal || line%4u!=0u) return none;
            for (unsigned j=0;j<=24;++j) {
                const auto p=rf::mix(a.position,b.position,float(j)/24.f);
                if (inside(p,lake_)) return none;
            }
        }
        const Alignment route{a.position,b.position,from,to,line,bridge,avenue,diagonal};
        if (!alignmentClear(route)) return none;
        nodes[component(to)].component=component(from);
        return addAlignment(route);
    };
    // Lay the collecting avenues first, then local streets and selected cross-block links.
    std::vector<std::array<unsigned,2>> lotEdges(count,{none,none});
    for (bool arterial:{true,false}) for (unsigned z=0;z<height;++z) for (unsigned x=0;x<width;++x) {
        const unsigned here=z*width+x;
        if (x+1u<width && ((z%5u==1u)==arterial)) lotEdges[here][0]=connect(here,here+1u,z,arterial,false);
        if (z+1u<height && ((x%4u==2u)==arterial)) lotEdges[here][1]=connect(here,here+width,x+43u,arterial,false);
    }
    // Merge selected pairs of blocks. The other three sides keep the local connection open.
    for (unsigned z=0;z+1u<height;++z) for (unsigned x=0;x+1u<width;++x) {
        const unsigned here=z*width+x;
        if (random01(here*9211u+4271u)>.31f) continue;
        const std::array loop{lotEdges[here][0],lotEdges[here+1u][1],lotEdges[here+width][0],lotEdges[here][1]};
        if (!std::ranges::all_of(loop,[&](unsigned id) { return id!=none && plan[id].active; })) continue;
        auto& road=plan[loop[(here*7351u+7717u)%loop.size()]];
        if (!road.avenue && !road.bridge) road.active=false;
    }
    for (unsigned z=0;z+1u<height;++z) for (unsigned x=0;x+1u<width;++x) {
        const unsigned here=z*width+x;
        if (random01(here*7297u+2341u)>.21f) continue;
        const bool east=random01(here*613u+113u)>.5f;
        connect(here+unsigned(!east),here+width+unsigned(east),here,false,true);
    }
    const auto neighborhoodEdges=unsigned(plan.size());
    std::vector<bool> used(count),connected(count);
    for (const auto& road:plan) {
        if (!road.active) continue;
        used[road.first]=true;
        used[road.last]=true;
    }

    struct Tie { unsigned parcel, surveyed; float length; };
    std::vector<Tie> links;
    for (unsigned i=0;i<count;++i) {
        if (!used[i]) continue;
        for (unsigned j=0;j<junctions_.size();++j) {
            const auto& junction=junctions_[j];
            if (junction.streets.size()<2u || junction.streets.size()>3u || !insideBeltway(junction.position)) continue;
            const float length=rf::flatDistance(nodes[i].position,junction.position);
            if (length>=36.f && length<=198.f) links.push_back({i,j,length});
        }
    }
    std::ranges::sort(links,{},&Tie::length);
    std::vector<bool> linkedParcel(count),linkedSurvey(junctions_.size());
    std::vector<Tie> accepted;
    for (const auto link:links) {
        if (linkedParcel[link.parcel] || linkedSurvey[link.surveyed]) continue;
        const auto start=junctions_[link.surveyed].position,end=nodes[link.parcel].position;
        if (nearRampRunway(start,end,runways,16.f) || !streetLinkClear(start,end,link.surveyed) ||
            !insideDistrict(start,end) || !drySegment(start,end)) continue;
        const Alignment route{start,end,none,link.parcel,link.surveyed,false,false,false};
        if (!alignmentClear(route)) continue;
        addAlignment(route);
        linkedParcel[link.parcel]=true;
        linkedSurvey[link.surveyed]=true;
        connected[component(link.parcel)]=true;
        accepted.push_back(link);
    }
    for (unsigned i=0;i<count;++i) {
        if (!used[i] || !connected[component(i)]) continue;
        auto& node=nodes[i];
        node.id=unsigned(junctions_.size());
        junctions_.push_back({node.position,7.6f,0.f,{}});
    }

    constexpr std::array avenues{"Harbor Parkway","Alder Avenue","Parkside Drive","Oak Boulevard",
        "Glassport Avenue","Elm Parkway","Northfield Road","Cedar Avenue"};
    constexpr std::array streets{"Maple Street","Cypress Street","Willow Street","Juniper Street",
        "Laurel Street","Rowan Street","Linden Street","Alder Street","Ash Street","Beech Street",
        "Magnolia Street","Cedar Street","Chestnut Street","Olive Street","Spruce Street","Redwood Street"};
    constexpr std::array connectors{"Ridge Cut","Linden Crescent","Diagonal Way","Briar Terrace",
        "Crescent Lane","Hamilton Place","Triune Road","Bank Reach"};
    const auto append=[&](unsigned from,unsigned to,const Alignment& route) {
        const auto kind=route.bridge?StreetKind::Bridge:route.avenue?StreetKind::Avenue:StreetKind::Local;
        const auto name=route.avenue?avenues[route.name%avenues.size()]:route.diagonal?
            connectors[route.name%connectors.size()]:streets[route.name%streets.size()];
        const float width=route.bridge?10.85f:route.avenue?11.60f:6.25f;
        const float sidewalk=route.bridge?3.04f:route.avenue?3.15f:2.05f;
        indexStreet(addStreet(from,to,name,kind,width,sidewalk,0,false,true));
    };
    for (unsigned i=0;i<neighborhoodEdges;++i) {
        const auto& edge=plan[i];
        if (!edge.active) continue;
        const auto from=nodes[edge.first].id,to=nodes[edge.last].id;
        if (from==none || to==none) continue;
        append(from,to,edge);
    }
    for (unsigned i=0;i<accepted.size();++i) {
        const auto& tie=accepted[i];
        append(tie.surveyed,nodes[tie.parcel].id,plan[neighborhoodEdges+i]);
    }
    for (const auto& node:nodes)
        if (node.id!=none) indexJunction(node.id);
}

unsigned CityLayout::addRuralRoads() {
    enum Junction : unsigned {
        NorthWest, SouthWest, SouthEast, NorthEast, EastNorth, WestNorth, WestSouth, EastSouth,
        AshFord, NorthOrchards, MillField, GranaryYard, BrokenMoor, SouthMoor, MoorGate, NorthFork,
    };
    constexpr std::array positions{
        V3{-142.293f,0,3245.846f}, V3{5.087f,0,-3248.893f}, V3{426.267f,0,-3263.532f}, V3{288.381f,0,3233.304f},
        V3{3215.062f,0,436.057f}, V3{-3281.917f,0,165.843f}, V3{-3469.118f,0,-254.243f}, V3{3218.884f,0,164.642f},
        airport::approachAlignment.front(), V3{310,0,2965}, V3{-114,0,-3075}, V3{650,0,-3297},
        V3{-3570,0,-18}, V3{-3394,0,-475}, V3{-3168,0,-344}, V3{-590,0,3200}
    };
    const unsigned first=unsigned(junctions_.size());
    for (auto p:positions) {
        p.y=terrainProfile(p.x,p.z);
        junctions_.push_back({p,7.6f,0.f,{}});
    }
    const auto country=[&](unsigned a,unsigned b,std::string_view name) {
        indexStreet(addStreet(a,b,name,StreetKind::Orchard,6.25f,1.12f,0,true,true));
    };
    const auto link=[&](Junction a,Junction b,std::string_view name) { country(first+a,first+b,name); };
    const auto tie=[&](Junction a,unsigned b,std::string_view name) { country(first+a,b,name); };
    // Preserve the countryside crossroads and their connections to the surveyed lanes.
    link(NorthWest,NorthEast,"North Orchard Road");
    link(NorthWest,NorthFork,"North Orchard Road");
    tie(NorthFork,survey::Northwood,"North Orchard Road");
    link(NorthEast,AshFord,"Ash Ford Road");
    link(AshFord,NorthOrchards,"Ash Ford Road");
    tie(NorthOrchards,survey::NorthFarm,"Ash Ford Road");
    link(SouthWest,SouthEast,"Granary Crossroad");
    link(SouthWest,MillField,"Mill Field Road");
    tie(MillField,survey::SouthMill,"Mill Field Road");
    link(SouthEast,GranaryYard,"Granary Crossroad");
    tie(GranaryYard,survey::GranaryEast,"Granary Crossroad");
    link(EastNorth,EastSouth,"Glasshouse Road");
    tie(EastNorth,survey::HollowEnd,"Glasshouse Road");
    tie(EastSouth,survey::OldStoneFarm,"Glasshouse Road");
    link(WestNorth,BrokenMoor,"Moorland Road");
    link(BrokenMoor,WestSouth,"Moorland Road");
    tie(WestNorth,survey::Moorlook,"Moorland Road");
    link(WestSouth,SouthMoor,"Moor Gate Road");
    link(SouthMoor,MoorGate,"Moor Gate Road");
    tie(MoorGate,survey::WestMarsh,"Moor Gate Road");
    granaryCourse_={survey::SouthMill,first+MillField,first+SouthWest,first+SouthEast,first+GranaryYard,
        survey::GranaryEast,survey::MillMeadow};
    for (unsigned i=first;i<junctions_.size();++i) indexJunction(i);
    return first+AshFord;
}

void CityLayout::addSuburbanStreets() {
    constexpr auto noJunction=~0u;
    constexpr float halfWidth=5.65f;
    constexpr unsigned maxBlocksPerQuarter=24u;
    const std::array<std::array<std::string_view,4>,4> districts{{
        {{"Moorberry Lane","Heather Knoll","Bracken Way","Foxglove Close"}},
        {{"Granary Lane","Fallow Crescent","Meadowlark Way","Appletree Rise"}},
        {{"Northwood Lane","Birchwood Way","Fern Hill","Whitebarn Crescent"}},
        {{"Glazier Lane","Eastbrook Way","Sycamore Close","Greenbank Rise"}}
    }};
    std::array<unsigned,4> blocks{};
    const auto safe=[&](V3 from,V3 to) {
        const float span=rf::flatDistance(from,to);
        if (std::abs(from.y-to.y)>span*.085f) return false;
        const auto steps=std::max(1u,unsigned(std::ceil(span/8.f)));
        for (unsigned sample=0;sample<=steps;++sample) {
            const auto point=rf::mix(from,to,float(sample)/float(steps));
            if (insideBeltway(point) || point.x<bounds_.lo.x+38.f || point.x>bounds_.hi.x-38.f ||
                point.z<bounds_.lo.z+38.f || point.z>bounds_.hi.z-38.f ||
                waterDistance(point.x,point.z)<17.f || highway_.reserves(point,25.f) ||
                std::abs(terrainProfile(point.x,point.z)-point.y)>4.8f) return false;
        }
        return true;
    };
    const auto layRoad=[&](unsigned from,unsigned to,const std::string_view name,float sidewalk,float bend) {
        const auto id=addStreet(from,to,name,StreetKind::Local,halfWidth,sidewalk,0,true,true);
        if (bend!=0.f) streets_[id].bend(22.f,22.f,bend,bend*.24f);
        indexStreet(id);
    };
    const auto collector=[&](std::span<const V3> alignment,std::string_view name) {
        const auto anchor=[&](V3 point) {
            const auto found=std::ranges::min_element(junctions_,{},[&](const CityJunction& candidate) {
                return rf::flatDistance(point,candidate.position);
            });
            return rf::flatDistance(point,found->position)<2.f?unsigned(found-junctions_.begin()):noJunction;
        };
        const auto start=anchor(alignment.front()),finish=anchor(alignment.back());
        if (start==noJunction || finish==noJunction) return;
        std::vector<V3> route{junctions_[start].position};
        for (std::size_t step=1;step<alignment.size();++step) {
            const auto target=step+1u==alignment.size()?junctions_[finish].position:alignment[step];
            const auto from=route.back();
            const auto parts=unsigned(std::ceil(rf::flatDistance(from,target)/324.f));
            for (unsigned part=1;part<=parts;++part) {
                auto point=rf::mix(from,target,float(part)/float(parts));
                point.y=step+1u==alignment.size() && part==parts?target.y:terrainProfile(point.x,point.z);
                route.push_back(point);
            }
        }
        for (std::size_t step=1;step<route.size();++step) {
            if (!safe(route[step-1u],route[step]) ||
                !streetLinkClear(route[step-1u],route[step],step==1u?start:noJunction,
                    14.f,step+1u==route.size()?finish:noJunction)) return;
        }
        unsigned previous=start;
        const float walk=std::min({1.12f,junctions_[start].sidewalk,junctions_[finish].sidewalk});
        for (std::size_t step=1;step+1u<route.size();++step) {
            const auto next=unsigned(junctions_.size());
            junctions_.push_back({route[step],7.6f,walk,{}});
            layRoad(previous,next,name,walk,0.f);
            indexJunction(next);
            previous=next;
        }
        layRoad(previous,finish,name,walk,0.f);
    };
    // Collectors between the old crossroad hubs give the outlying corners their own frontage.
    constexpr V3 bluebell[]{
        {288.381f,0,3233.304f},{1120,0,3420},{2030,0,3110},{2770,0,2440},{3170,0,1510},{3215.062f,0,436.057f}};
    constexpr V3 briar[]{
        {3218.884f,0,164.642f},{3390,0,-765},{2970,0,-1690},{2310,0,-2380},{1315,0,-2970},{650,0,-3297}};
    constexpr V3 willow[]{
        {-3116.9f,0,603.5f},{-3210,0,1480},{-2940,0,2310},{-3020,0,3170},{-3480,0,3060},
        {-3610,0,2110},{-3590,0,1210},{-3570,0,-18}};
    constexpr V3 hawthorn[]{
        {-3394,0,-475},{-3480,0,-1390},{-2920,0,-2310},{-2170,0,-3000},{-1270,0,-3500},
        {-315,0,-3510},{5.087f,0,-3248.893f}};
    collector(bluebell,"Bluebell Road");
    collector(briar,"Briarwood Drive");
    collector(willow,"Willow Ridge Road");
    collector(hawthorn,"Hawthorn Road");

    // Keep an intermediate layer of residential frontages between the old spokes
    // and the outlying roads, following the dry banks in the west.
    constexpr V3 northeastern[]{
        {310,0,2965},{970,0,2750},{1900,0,2400},{2445,0,2080},{2675,0,1490},{2492.1f,0,834.25f}};
    constexpr V3 southeastern[]{
        {2495.65f,0,-78.1f},{2510,0,-865},{2100,0,-1650},{1450,0,-2270},{600,0,-2765.45f}};
    constexpr V3 northwestern[]{
        {-2815.15f,0,784.55f},{-2560,0,1470},{-2220,0,2190},{-2490,0,2720},{-3020,0,3170}};
    constexpr V3 southwestern[]{
        {-2825.8f,0,-408.25f},{-2660,0,-1210},{-2160,0,-1985},{-1340,0,-2580},{-1110,0,-3010},{-1270,0,-3500}};
    collector(northeastern,"Ridgeview Road");
    collector(southeastern,"Aspen Valley Road");
    collector(northwestern,"Willow Valley Road");
    collector(southwestern,"Clover Valley Road");

    // Extend off drivable country corridors in small blocks with two connections.
    // Later rows use the streets already built, so homes lead back to the main network.
    unsigned first=0;
    constexpr V3 eastExtension[]{
        {3218.884f,0,164.642f},{3865,0,-343},{4210,0,-1360},{4250,0,-2680},
        {3770,0,-3750},{2830,0,-4200},{1710,0,-4207},{650,0,-3297}
    };
    collector(eastExtension,"East Boundary Road");
    for (unsigned row=0;row<4u;++row) {
        const auto last=unsigned(streets_.size());
        for (unsigned i=first;i<last;++i) {
            const auto& road=streets_[i];
            if (!road.outskirts || road.rampDirection || road.kind==StreetKind::Bridge ||
                road.length<98.f || road.length>485.f || (row>0u && i%3u==2u)) continue;
            const auto [start,finish]=road.junctions;
            const auto from=junctions_[start].position,to=junctions_[finish].position;
            if (junctions_[start].streets.size()>=4u || junctions_[finish].streets.size()>=4u ||
                insideBeltway(from) || insideBeltway(to)) continue;
            const auto middle=(from+to)*.5f;
            const auto sector=unsigned(middle.x>0.f)+2u*unsigned(middle.z>0.f);
            if (blocks[sector]>=maxBlocksPerQuarter) continue;
            const float distance=std::hypot(middle.x,middle.z);
            const float spread=smooth((distance-1900.f)/2600.f);
            const auto tangent=rf::normalized(V3{to.x-from.x,0.f,to.z-from.z});
            const auto lateral=rf::cross(V3{0,1,0},tangent);
            const unsigned seed=i*4973u+row*1723u;
            const float nearDepth=rf::mix(84.f,151.f,spread)+34.f*random01(seed+521u);
            const float farDepth=nearDepth*rf::mix(.79f,1.18f,random01(seed+719u));
            const float direction=rf::dot(middle,lateral)>0.f?1.f:-1.f;
            for (float side:{direction,-direction}) {
                auto a=from+lateral*(nearDepth*side)+tangent*rf::mix(-18.f,27.f,random01(seed+1253u));
                auto b=to+lateral*(farDepth*side)-tangent*rf::mix(-15.f,28.f,random01(seed+1931u));
                a.y=terrainProfile(a.x,a.z);
                b.y=terrainProfile(b.x,b.z);
                if (!safe(from,a) || !safe(a,b) || !safe(b,to) ||
                    !streetLinkClear(from,a,start,13.f) || !streetLinkClear(a,b,noJunction,15.f) ||
                    !streetLinkClear(b,to,noJunction,13.f,finish)) continue;
                const float walk=std::min({rf::mix(1.46f,1.03f,spread),junctions_[start].sidewalk,junctions_[finish].sidewalk});
                const auto aId=unsigned(junctions_.size()),bId=aId+1u;
                junctions_.push_back({a,7.6f,walk,{}});
                junctions_.push_back({b,7.6f,walk,{}});
                const auto name=districts[sector][blocks[sector]%districts[sector].size()];
                layRoad(start,aId,name,walk,0.f);
                layRoad(aId,bId,name,walk,rf::mix(-5.3f,5.3f,random01(seed+2471u)));
                layRoad(bId,finish,name,walk,0.f);
                indexJunction(aId);
                indexJunction(bId);
                ++blocks[sector];
                break;
            }
        }
        first=last;
    }

    // Connect unserved meadow blocks to the existing suburban streets, then
    // join neighboring branches into local loops. Warp the survey grid so
    // routes turn with the terrain and settle into differently sized blocks.
    constexpr int divisions=36;
    std::array<SuburbanBlock,divisions*divisions> suburbs;
    // Initialize every junction sentinel explicitly, including skipped blocks.
    suburbs.fill(SuburbanBlock{{},noJunction,0.f});
    const auto atBlock=[](int x,int z) { return unsigned(z*divisions+x); };
    const auto district=[](V3 p) { return unsigned(p.x>0.f)+2u*unsigned(p.z>0.f); };
    for (int z=0;z<divisions;++z) for (int x=0;x<divisions;++x) {
        const float u=rf::mix(bounds_.lo.x+130.f,bounds_.hi.x-130.f,float(x)/float(divisions-1));
        const float v=rf::mix(bounds_.lo.z+130.f,bounds_.hi.z-130.f,float(z)/float(divisions-1));
        const unsigned block=atBlock(x,z);
        const float dx=64.f*std::sin(v*.0029f+u*.0014f)+33.f*std::sin(u*.0039f-v*.0023f);
        const float dz=69.f*std::sin(u*.0027f-v*.0017f)+29.f*std::sin(v*.0041f+u*.0025f);
        V3 point{u+dx*(x==0 || x==divisions-1?.38f:1.f),0.f,
            v+dz*(z==0 || z==divisions-1?.38f:1.f)};
        if (landUse(point)!=LandUse::Meadow || waterDistance(point.x,point.z)<24.f ||
            highway_.reserves(point,24.f) || sidewalkClearance(point)<22.f) continue;
        point.y=terrainProfile(point.x,point.z);
        const auto closest=nearestRoad(point);
        suburbs[block]={point,noJunction,rf::flatDistance(point,streets_[closest.street].at(closest.along))};
    }
    std::priority_queue<SuburbanLink,std::vector<SuburbanLink>,SuburbanLinkLess> links;
    const auto enqueue=[&](unsigned from,unsigned to,bool established) {
        const auto& block=suburbs[to];
        if (block.gap==0.f) return;
        const V3 start=established?junctions_[from].position:suburbs[from].point;
        const float length=rf::flatDistance(start,block.point);
        if (length<86.f || length>375.f) return;
        const float coverage=std::min(block.gap,600.f);
        links.push({coverage*.81f-length*.46f,from,to,established});
    };
    for (unsigned id=0;id<junctions_.size();++id) {
        const auto& node=junctions_[id];
        if (node.streets.size()>3u || node.sidewalk<.67f || landUse(node.position)!=LandUse::Meadow) continue;
        if (std::ranges::any_of(node.streets,[&](unsigned road) { return streets_[road].rampDirection!=0; })) continue;
        for (unsigned block=0;block<suburbs.size();++block) enqueue(id,block,true);
    }
    const auto openNeighbors=[&](unsigned node) {
        const int x=int(node%divisions),z=int(node/divisions);
        for (const auto& neighbor:std::array{std::pair{x-1,z},std::pair{x+1,z},std::pair{x,z-1},std::pair{x,z+1}}) {
            const auto [a,b]=neighbor;
            if (a>=0 && a<divisions && b>=0 && b<divisions) enqueue(node,atBlock(a,b),false);
        }
    };
    std::array<float,4> addedMetres{};
    while (!links.empty()) {
        const SuburbanLink link=links.top();
        links.pop();
        const unsigned start=link.established?link.from:suburbs[link.from].junction;
        auto& next=suburbs[link.to];
        const unsigned finish=next.junction;
        if (junctions_[start].streets.size()>=4u || (finish!=noJunction && junctions_[finish].streets.size()>=4u)) continue;
        const auto a=junctions_[start].position,b=next.point;
        const float length=rf::flatDistance(a,b);
        const auto quarter=district((a+b)*.5f);
        // Fit a locally useful network while retaining wider outer blocks.
        if (addedMetres[quarter]+length>55000.f || !safe(a,b) || !streetLinkClear(a,b,start,10.f,finish)) continue;
        const auto steps=unsigned(std::ceil(length/20.f));
        bool buildable=true;
        for (unsigned k=1;k<steps;++k)
            if (landUse(rf::mix(a,b,float(k)/float(steps)))!=LandUse::Meadow) { buildable=false; break; }
        if (!buildable) continue;
        const float walk=std::min(1.48f,junctions_[start].sidewalk);
        if (finish==noJunction) {
            next.junction=unsigned(junctions_.size());
            junctions_.push_back({b,7.6f,walk,{}});
            indexJunction(next.junction);
        }
        const auto name=districts[quarter][(link.to/5u)%districts[quarter].size()];
        layRoad(start,next.junction,name,walk,0.f);
        addedMetres[quarter]+=length;
        if (finish==noJunction) openNeighbors(link.to);
    }

    // Fill the widest remaining blocks with short connectors. Their middle
    // junction gives the neighboring lots frontage where the long routes diverge.
    std::vector<std::pair<float,V3>> pockets;
    const auto distanceToStreet=[&](V3 p) {
        const auto nearest=nearestRoad(p);
        return rf::flatDistance(p,streets_[nearest.street].at(nearest.along));
    };
    for (float x=bounds_.lo.x+80.f;x<bounds_.hi.x-80.f;x+=125.f) {
        for (float z=bounds_.lo.z+80.f;z<bounds_.hi.z-80.f;z+=125.f) {
            V3 p{x,terrainProfile(x,z),z};
            if (landUse(p)!=LandUse::Meadow || waterDistance(x,z)<25.f || highway_.reserves(p,25.f)) continue;
            const float distance=distanceToStreet(p);
            if (distance>170.f) pockets.emplace_back(distance,p);
        }
    }
    std::ranges::stable_sort(pockets,std::greater{},&std::pair<float,V3>::first);
    for (const auto& item:pockets) {
        const auto p=item.second;
        if (distanceToStreet(p)<=170.f) continue;
        std::vector<std::pair<float,unsigned>> junctionCandidates;
        for (unsigned id=0;id<junctions_.size();++id) {
            const auto& node=junctions_[id];
            if (node.streets.size()>=4u || node.sidewalk<.67f || landUse(node.position)!=LandUse::Meadow) continue;
            const float distance=rf::flatDistance(p,node.position);
            if (distance<=410.f) junctionCandidates.emplace_back(distance,id);
        }
        std::ranges::sort(junctionCandidates);
        const auto aligns=[&](unsigned id) {
            const auto from=junctions_[id].position;
            if (!safe(from,p) || !streetLinkClear(from,p,id,10.f)) return false;
            for (float t:{.125f,.25f,.375f,.5f,.625f,.75f,.875f})
                if (landUse(rf::mix(from,p,t))!=LandUse::Meadow) return false;
            return true;
        };
        unsigned start=noJunction,finish=noJunction;
        for (const auto& [distance,id]:junctionCandidates) {
            const auto from=junctions_[id].position;
            if (start!=noJunction) {
                const auto a=rf::normalized(junctions_[start].position-p),b=rf::normalized(from-p);
                if (rf::dot(a,b)>.36f) continue;
            }
            if (!aligns(id)) continue;
            if (start==noJunction) start=id;
            else { finish=id; break; }
        }
        if (start==noJunction || (finish==noJunction && distanceToStreet(p)<=214.f)) continue;
        const auto quarter=district(p);
        const auto hub=unsigned(junctions_.size());
        const float walk=std::min({1.35f,junctions_[start].sidewalk,
            finish==noJunction?1.35f:junctions_[finish].sidewalk});
        junctions_.push_back({p,7.6f,walk,{}});
        const auto name=districts[quarter][hub%districts[quarter].size()];
        layRoad(start,hub,name,walk,0.f);
        if (finish!=noJunction) layRoad(hub,finish,name,walk,0.f);
        indexJunction(hub);
    }

    // Close the frontage loop on the east bank before the river leaves the map.
    constexpr V3 southernBank[]{
        {-1081,0,-4206},{-1035,0,-4423},{-721,0,-4450},{-456,0,-4206}
    };
    collector(southernBank,"South Bank Road");
}

void CityLayout::addFrontageStreets() {
    constexpr unsigned noJunction=~0u;
    constexpr float halfWidth=5.5f;
    constexpr std::array urbanNames{"Saffron Lane","Copper Row","Marlowe Street","Larch Court",
        "Chapel Mews","Aster Lane","Cooper Walk","Pemberton Row"};
    constexpr std::array suburbanNames{"Honeysuckle Lane","Piper Grove","Clover Close","Meadow Court",
        "Violet Way","Rookery Lane","Linden Green","Alder Rise"};
    frontageStreetBegin_=unsigned(streets_.size());
    const auto districtFor=[](V3 p,bool outskirts) {
        return unsigned(p.x>0.f)+2u*unsigned(p.z>0.f)+4u*unsigned(outskirts);
    };
    const auto availableJunction=[&](unsigned id) {
        const auto& junction=junctions_[id];
        return !junction.streets.empty() && junction.streets.size()<4u && junction.sidewalk>=.95f &&
            std::ranges::all_of(junction.streets,[&](unsigned i) {
                return !streets_[i].rampDirection && streets_[i].kind!=StreetKind::Bridge &&
                    streets_[i].circuit==CircuitSection::None;
            });
    };
    // Give each new street a viable block on either side. Reject sliver
    // parcels caused by a second, nearly parallel approach at the same node.
    const auto opening=[&](unsigned end,V3 path) {
        float nearest=-1.f;
        const auto axis=rf::normalized(V3{path.x,0.f,path.z});
        if (end!=noJunction) for (auto i:junctions_[end].streets) {
            const auto& road=streets_[i];
            const bool first=road.junctions[0]==end;
            const auto arm=road.heading(first?0.f:road.length,first);
            nearest=std::max(nearest,rf::dot(arm,axis));
        }
        return nearest;
    };
    const auto clearAlignment=[&](V3 from,V3 to,bool outskirts,unsigned start,unsigned end) {
        if (!outskirts && std::max(opening(start,to-from),opening(end,from-to))>.585f) return false;
        const float span=rf::flatDistance(from,to);
        if (span<45.f || span>280.f || std::abs(from.y-to.y)>span*.075f) return false;
        const unsigned samples=unsigned(std::ceil(span/5.f));
        for (unsigned sample=0;sample<=samples;++sample) {
            const auto p=rf::mix(from,to,float(sample)/float(samples));
            const auto use=landUse(p);
            if (insideBeltway(p)==outskirts || use==LandUse::Civic || use==LandUse::Orchard ||
                p.x<bounds_.lo.x+40.f || p.x>bounds_.hi.x-40.f ||
                p.z<bounds_.lo.z+40.f || p.z>bounds_.hi.z-40.f ||
                waterDistance(p.x,p.z)<21.f || highway_.reserves(p,19.f) ||
                std::abs(terrainProfile(p.x,p.z)-p.y)>3.4f) return false;
        }
        return streetLinkClear(from,to,start,12.f,end);
    };
    // Measure both sides of the proposed street. A narrow shortcut through an
    // already served block would use land without creating useful frontage.
    const auto usableFrontage=[&](V3 from,V3 to,bool outskirts) {
        const auto v=to-from;
        const auto side=rf::normalized(V3{-v.z,0.f,v.x});
        unsigned usable=0;
        for (float station:{.23f,.40f,.60f,.77f}) for (float sign:{-1.f,1.f}) {
            const auto p=rf::mix(from,to,station)+side*(sign*(outskirts?20.f:22.f));
            const auto use=landUse(p);
            if (!outskirts) {
                // Both far corners of a 14 by 16 metre lot must be buildable.
                const V3 end=rf::normalized(v)*7.f;
                const auto back=p+side*(sign*8.f);
                if (sidewalkClearance(back-end)<2.2f || sidewalkClearance(back+end)<2.2f ||
                    occupiesService(back,8.f) || highway_.reserves(back,8.f)) continue;
            }
            if (insideBeltway(p)!=outskirts && use!=LandUse::Civic && use!=LandUse::Orchard && sidewalkClearance(p)>10.f &&
                waterDistance(p.x,p.z)>13.f && !highway_.reserves(p,12.f) && !occupiesService(p,6.f))
                ++usable;
        }
        return usable;
    };
    const auto sidewalk=[](bool outskirts) { return outskirts?1.45f:1.75f; };
    const auto layRoad=[&](unsigned from,unsigned to,unsigned district,unsigned serial) {
        const bool outskirts=district>=4u;
        const auto& names=outskirts?suburbanNames:urbanNames;
        indexStreet(addStreet(from,to,names[(serial+district*3u)%names.size()],StreetKind::Local,
            halfWidth,sidewalk(outskirts),0,outskirts,true));
    };

    struct Anchor { unsigned id; V3 point; bool outskirts; };
    std::vector<Anchor> anchors;
    for (unsigned id=0;id<junctions_.size();++id)
        if (availableJunction(id)) anchors.push_back({id,junctions_[id].position,!insideBeltway(junctions_[id].position)});
    struct Link { unsigned start,end,district; float score; };
    std::vector<Link> links;
    for (std::size_t a=0;a<anchors.size();++a) {
        const auto [start,from,outskirts]=anchors[a];
        for (std::size_t b=a+1u;b<anchors.size();++b) {
            const auto [end,to,outerEnd]=anchors[b];
            if (outskirts!=outerEnd) continue;
            const float length=rf::flatDistance(from,to);
            const auto center=(from+to)*.5f;
            if (length<54.f || length>(outskirts?275.f:190.f) || sidewalkClearance(center)<19.f) continue;
            const unsigned rooms=usableFrontage(from,to,outskirts);
            if (rooms>=4u)
                links.push_back({start,end,districtFor(center,outskirts),float(rooms)+length*.014f-
                    (outskirts?0.f:std::max(opening(start,to-from),opening(end,from-to))*1.65f)});
        }
    }
    std::stable_sort(links.begin(),links.end(),[](const Link& a,const Link& b) { return a.score>b.score; });
    std::array<unsigned,8> linkCount{};
    for (const auto& link:links) {
        const auto start=link.start,end=link.end,district=link.district;
        const bool outskirts=district>=4u;
        if (linkCount[district]>=(outskirts?13u:18u) || !availableJunction(start) || !availableJunction(end)) continue;
        const auto a=junctions_[start].position,b=junctions_[end].position;
        if (!clearAlignment(a,b,outskirts,start,end) || usableFrontage(a,b,outskirts)<4u) continue;
        layRoad(start,end,district,linkCount[district]++);
    }

    // Add small loops along the overlooked sides of an existing street. Both
    // ends join the road graph; the two new junctions expose the deeper lots.
    struct Court { unsigned street,district; V3 a,b; float score; };
    std::vector<Court> courts;
    for (unsigned id=0;id<frontageStreetBegin_;++id) {
        const auto& street=streets_[id];
        const auto [start,end]=street.junctions;
        if (!availableJunction(start) || !availableJunction(end) || street.rampDirection ||
            street.kind==StreetKind::Bridge || street.kind==StreetKind::Drag || street.length<62.f ||
            street.length>245.f) continue;
        const auto from=junctions_[start].position,to=junctions_[end].position;
        const auto forward=street.heading(street.length*.5f,true);
        const V3 side{-forward.z,0.f,forward.x};
        const auto center=(from+to)*.5f;
        const bool outskirts=!insideBeltway(center);
        const auto district=districtFor(center,outskirts);
        const float depth=(outskirts?75.f:57.f)+random01(id*8849u+173u)*(outskirts?29.f:19.f);
        for (const float sign:{1.f,-1.f}) {
            auto a=from+side*(depth*sign)-forward*(street.length*.08f);
            auto b=to+side*(depth*sign*rf::mix(.89f,1.1f,random01(id*7411u+583u)))+forward*(street.length*.09f);
            a.y=terrainProfile(a.x,a.z);
            b.y=terrainProfile(b.x,b.z);
            const auto middle=(a+b)*.5f;
            if (insideBeltway(middle)==outskirts || sidewalkClearance(middle)<24.f) continue;
            const unsigned rooms=usableFrontage(a,b,outskirts);
            if (rooms>=5u) courts.push_back({id,district,a,b,float(rooms)+sidewalkClearance(middle)*.035f});
        }
    }
    std::stable_sort(courts.begin(),courts.end(),[](const Court& a,const Court& b) { return a.score>b.score; });
    std::array<unsigned,8> courtCount{};
    std::vector<bool> used(frontageStreetBegin_);
    for (const auto& court:courts) {
        const bool outskirts=court.district>=4u;
        const auto [start,end]=streets_[court.street].junctions;
        if (used[court.street] || courtCount[court.district]>=(outskirts?12u:10u) ||
            !availableJunction(start) || !availableJunction(end)) continue;
        const auto from=junctions_[start].position,to=junctions_[end].position;
        if (!clearAlignment(from,court.a,outskirts,start,noJunction) ||
            !clearAlignment(court.a,court.b,outskirts,noJunction,noJunction) ||
            !clearAlignment(court.b,to,outskirts,noJunction,end) ||
            usableFrontage(court.a,court.b,outskirts)<5u) continue;
        const float walk=sidewalk(outskirts);
        const auto a=unsigned(junctions_.size()),b=a+1u;
        junctions_.push_back({court.a,7.6f,walk,{}});
        junctions_.push_back({court.b,7.6f,walk,{}});
        const unsigned district=court.district,serial=linkCount[district]+courtCount[district]++;
        layRoad(start,a,district,serial);
        layRoad(a,b,district,serial);
        layRoad(b,end,district,serial);
        indexJunction(a);
        indexJunction(b);
        used[court.street]=true;
    }
}

void CityLayout::addMotorwayApproaches(std::vector<std::vector<V3>>& runways,bool afterInfill) {
    constexpr unsigned generated=~0u;
    struct Access {
        std::string_view name;
        unsigned junction;
        V3 foot;
        float merge;
        unsigned trunk, interchange;
        float side;
        bool entrance;
        bool afterInfill=false;
        V3 origin{};
        float approachRise{};
    };
    // Short right-hand slip roads connect existing city junctions to the urban axes.
    // Each group serves both directions with separate acceleration and deceleration space.
    // Reserve the first alignments as streets are planned, then attach the remaining slips to finished blocks.
    constexpr std::array accesses{
        Access{"Grape Row Exit",253,{81.23f,0,-1180.30f},-1395.30f,1,10,-1.f,false},
        Access{"Meadow Road Entry",244,{39.30f,0,-1056.52f},-924.52f,1,10,-1.f,true},
        Access{"Terrace Road Exit",217,{292.77f,0,-798.79f},-666.79f,1,10,1.f,false,false,{},.008f},
        Access{"Southgate Entry",224,{373.63f,0,-1109.03f},-1267.03f,1,10,1.f,true},
        Access{"Botanical Way Exit",75,{44.27f,0,854.45f},746.45f,1,11,-1.f,false,true},
        Access{"Palisade Entry",49,{-21.01f,0,1002.77f},1160.77f,1,11,-1.f,true},
        Access{"Crown Crescent Exit",365,{207.84f,0,1173.00f},1331.00f,1,11,1.f,false,false,{},.005f},
        Access{"Arts District Entry",368,{284.88f,0,1067.12f},961.12f,1,11,1.f,true},
        Access{"Westbank Eastbound Exit",371,{-1509.30f,0,168.27f},-1641.30f,2,12,-1.f,false,false,{},.02f},
        Access{"Westbank Eastbound Entry",372,{-1261.24f,0,156.35f},-1076.24f,2,12,-1.f,true},
        Access{"Spruce Street Exit",generated,{-1403.25f,0,-122.37f},-1311.25f,2,12,1.f,false,true,
            {-1442.58f,0,-174.12f}},
        Access{"Westbank Westbound Entry",23,{-798.59f,0,-106.65f},-930.59f,2,12,1.f,true,false,{},.02f},
        Access{"Field Depot Exit",259,{1173.29f,0,419.56f},1067.29f,2,13,-1.f,false},
        Access{"East Parkway Entry",260,{1278.44f,0,357.84f},1464.62f,2,13,-1.f,true,true,{},.29f},
        Access{"Elm Parkway Exit",generated,{1240.09f,0,44.06f},1332.09f,2,13,1.f,false,true,
            {1221.13f,0,11.12f}},
        Access{"Elm Parkway Entry",generated,{1048.21f,0,60.36f},924.21f,2,13,1.f,true,true,
            {1081.77f,0,78.20f},.02f},
        Access{"Printers Street Exit",144,{54.8882f,0,-460.343f},-652.343f,1,14,-1.f,false,true},
        Access{"Low Orchard Road Entry",227,{-44.6102f,0,-453.010f},-351.010f,1,14,-1.f,true,true},
        Access{"Rampart Street Entry",98,{298.059f,0,-259.243f},-393.243f,1,14,1.f,true,true},
        Access{"Parliament Road Exit",104,{76.6991f,0,996.361f},834.361f,1,15,-1.f,false,true},
        Access{"Gallery Lane Exit",132,{277.067f,0,547.411f},649.411f,1,15,1.f,false,true},
        Access{"West Quayside Exit",18,{-302.243f,0,258.527f},-404.243f,2,16,-1.f,false,true},
        Access{"Linden Street Exit",generated,{-647.141f,0,-20.9109f},-545.141f,2,16,1.f,false,true,
            {-661.792f,0,-35.9559f}},
        Access{"Ash Street Entry",generated,{-705.626f,0,-124.879f},-807.626f,2,16,1.f,true,true,
            {-695.018f,0,-143.003f}},
        Access{"Willow Street Exit",258,{1012.460f,0,371.236f},910.455f,2,17,-1.f,false,true},
        Access{"Redwood Street Entry",generated,{593.402f,0,302.456f},785.402f,2,17,-1.f,true,true,
            {562.590f,0,355.102f}},
        Access{"Laurel Street Entry",generated,{941.394f,0,21.7201f},719.394f,2,17,1.f,true,true,
            {961.670f,0,27.1847f}},
        Access{"Hillcrest Outer Exit",generated,{-449.3560f,0,2083.2800f},992.9060f,0,18,-1.f,false,true,
            {-390.5000f,0,2087.3999f}},
        Access{"Easthope Outer Exit",generated,{600.6440f,0,-2205.5034f},7884.2530f,0,19,-1.f,false,true,
            {546.7000f,0,-2229.3999f}},
        Access{"Beacon Ridge Outer Entry",generated,{-2389.5553f,0,523.1275f},13208.9380f,0,20,-1.f,true,true,
            {-2424.6499f,0,475.7000f}},
        Access{"Juniper Inner Exit",generated,{-1405.8108f,0,-1969.1284f},10290.5190f,0,21,1.f,false,true,
            {-1351.2548f,0,-1946.6642f}},
        Access{"Juniper Inner Entry",generated,{-682.0064f,0,-1969.2633f},9207.2880f,0,21,1.f,true,true,
            {-714.6610f,0,-1959.7935f}},
        Access{"Chestnut Inner Exit",generated,{1798.4592f,0,-1128.4194f},6555.9600f,0,22,1.f,false,true,
            {1779.9810f,0,-1072.3877f}},
        Access{"Chestnut Inner Entry",generated,{1835.6175f,0,-943.8492f},6063.7620f,0,22,1.f,true,true,
            {1814.8046f,0,-950.9783f}},
        Access{"Parkside Inner Exit",generated,{-1799.6354f,0,1268.4578f},14056.2920f,0,23,1.f,false,true,
            {-1770.0005f,0,1226.9515f}},
        Access{"Parkside Inner Entry",generated,{-1362.1589f,0,1857.8278f},14502.4260f,0,23,1.f,true,true,
            {-1328.7942f,0,1851.2859f},.65f},
        Access{"Maple Inner Exit",generated,{1946.8273f,0,1307.3890f},3991.7430f,0,24,1.f,false,true,
            {1927.7105f,0,1318.2769f}},
        Access{"Maple Inner Entry",generated,{944.6383f,0,1861.0121f},2455.9350f,0,24,1.f,true,true,
            {953.1260f,0,1840.7153f}},
        Access{"South Alder Exit",generated,{64.6145f,0,-1420.2835f},-1579.2833f,1,25,-1.f,false,true,
            {72.0586f,0,-1369.8297f}},
        Access{"North Chestnut Entry",generated,{-114.3746f,0,1151.7387f},1316.8828f,1,26,-1.f,true,true,
            {-137.6445f,0,1126.9493f}},
        Access{"Arts District Exit",generated,{275.9572f,0,1478.7492f},1599.6931f,1,26,1.f,false,true,
            {296.8618f,0,1451.9351f}},
        Access{"Low Terrace Entry",generated,{281.7291f,0,-1013.9044f},-1178.5409f,1,25,1.f,true,true,
            {291.1000f,0,-994.0000f}},
        Access{"Quayside Eastbound Exit",generated,{-309.1489f,0,271.0037f},-493.8199f,2,27,-1.f,false,true,
            {-294.6500f,0,287.5500f}},
        Access{"Lakeside Entry",generated,{466.8242f,0,273.5165f},643.6997f,2,28,-1.f,true,true,
            {422.4500f,0,312.4000f}},
        Access{"West Spruce Exit",generated,{-1884.6246f,0,-75.4242f},-1730.3832f,2,27,1.f,false,true,
            {-1906.4862f,0,-72.9601f}},
        Access{"Quayside Westbound Entry",generated,{-195.5821f,0,12.9672f},-315.0772f,2,27,1.f,true,true,
            {-181.0500f,0,-3.5500f},.12f},
        Access{"Rampart Southbound Exit",98,{308.0460f,0,-162.3160f},-69.3156f,1,30,1.f,false,true,{},.06f},
        Access{"Crown Southbound Entry",107,{240.8250f,0,985.2390f},873.2390f,1,31,1.f,true,true,{},.06f},
        Access{"Eastgate Eastbound Exit",generated,{856.4640f,0,309.6770f},725.4640f,2,32,-1.f,false,true,
            {854.7530f,0,335.6200f},.06f},
        Access{"Eastbank Eastbound Entry",161,{412.6000f,0,242.9940f},561.5990f,2,33,-1.f,true,true,{},.06f},
        Access{"Marina Westbound Exit",165,{471.9960f,0,25.0549f},564.9960f,2,33,1.f,false,true,{},.06f},
        Access{"Dockside Westbound Entry",64,{-298.2040f,0,-102.4730f},-391.2040f,2,34,1.f,true,true,{},.06f},
    };
    for (const auto& access:accesses) {
        if (access.afterInfill!=afterInfill) continue;
        auto junction=access.junction;
        if (junction==generated) {
            const auto found=std::ranges::find_if(junctions_,[&](const CityJunction& candidate) {
                return rf::flatDistance(candidate.position,access.origin)<.10f;
            });
            if (found==junctions_.end()) throw std::logic_error(std::string(access.name)+" has no street junction");
            junction=unsigned(found-junctions_.begin());
        }
        auto foot=access.foot;
        foot.y=terrainProfile(foot.x,foot.z);
        const auto delta=foot-junctions_[junction].position;
        const auto heading=rf::normalized(V3{delta.x,0.f,delta.z});
        const auto across=rf::cross(V3{0,1,0},heading)*Highway::rampHalfWidth;
        for (const float distance:{0.f,3.f,6.f,9.f}) for (const float side:{-1.f,1.f}) {
            const auto edge=foot+heading*distance+across*side;
            foot.y=std::max(foot.y,terrainProfile(edge.x,edge.z)-distance*.024f);
        }
        foot.y+=access.approachRise;
        const auto terminal=unsigned(junctions_.size());
        junctions_.push_back({foot,Highway::rampHalfWidth,0.f,{}});
        const bool suburban=access.trunk==0u && !insideBeltway(junctions_[junction].position);
        const auto street=addStreet(junction,terminal,access.name,StreetKind::Local,Highway::rampHalfWidth,.75f,
            access.entrance?1:-1,suburban,true);
        junctions_[terminal].radius=Highway::rampHalfWidth;
        indexJunction(terminal);
        indexStreet(street);
        motorwayApproaches_.push_back({street,access.trunk,access.merge,access.side,access.entrance,access.interchange});
        if (!afterInfill)
            runways.push_back(Highway::localRunway(foot,heading,access.trunk,Highway::axisCenter(access.trunk,access.merge),
                access.side,access.entrance,std::numeric_limits<float>::infinity()));
    }
}

} // namespace relay
