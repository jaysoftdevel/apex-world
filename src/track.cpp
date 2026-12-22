#include "city_layout.hpp"
#include "northstar.hpp"

#include <cmath>
#include <limits>

namespace relay {
namespace {
constexpr unsigned street=1u<<0, sport=1u<<1, pro=1u<<2, elite=1u<<3;
constexpr std::array<TrackInfo,venueCount> names{{
    {"Westbank Circuit","Circuit","City streets","Wind through the old town and along the western quay.",
        {.80f,1.f,.30f,1},2,EventType::Circuit,street|sport|pro,1,5},
    {"River Crossing","Circuit","City streets and bridges","Cross the Glass twice and thread the civic quarter.",
        {.30f,.86f,1.f,1},2,EventType::Circuit,street|sport|pro,2,8},
    {"Orchard Run","Circuit","Banked country lanes","Leave the paddock straight and climb through the southern orchards.",
        {1.f,.59f,.28f,1},2,EventType::Circuit,street|sport|pro,1,5},
    {"Lakeside Technical","Circuit","City streets","Follow the lake shore through the tight Eastbank blocks.",
        {.79f,.64f,1.f,1},2,EventType::Circuit,street|sport|pro,4,9},
    {"Docklands Sprint","Sprint","Westbank to Southbank","A point-to-point run across Southbank Bridge.",
        {.37f,.89f,1.f,1},1,EventType::Sprint,street|sport,1,4},
    {"Crown Sprint","Sprint","North Quarter streets","A one-way run past the northern wall and the station quarter.",
        {.37f,.89f,1.f,1},1,EventType::Sprint,sport|pro|elite,7,15},
    {"Southgate Sprint","Sprint","Orchard roads","A climb from Terrace Road onto the fast eastern orchard lanes.",
        {.37f,.89f,1.f,1},1,EventType::Sprint,street|sport|pro,2,7},
    {"Exchange Circuit","Circuit","Foundry streets","A compact two-lap circuit around the factory blocks.",
        {.64f,1.f,.40f,1},2,EventType::Circuit,street|sport,5,10},
    {"Meridian Circuit","Circuit","Civic boulevard","A fast lap through the gallery and market quarter.",
        {.64f,1.f,.40f,1},2,EventType::Circuit,pro|elite,12,20},
    {"Quayside Circuit","Circuit","Lakeside streets","A shoreline loop with a tight return through East Station Road.",
        {.64f,1.f,.40f,1},2,EventType::Circuit,sport|pro|elite,10,17},
    {"Dragway Quarter Mile","Drag","1/4 mile","Eight lanes on the West Airfield straight.",
        {1.f,.62f,.35f,1},1,EventType::Drag,street|sport|pro,1,10},
    {"Dragway Half Mile","Drag","1/2 mile","High-speed standing start with a dedicated braking area.",
        {1.f,.62f,.35f,1},1,EventType::Drag,pro|elite,11,20},
    {"Glassport Endurance","Endurance","Cross-city circuit","Four laps through Foundry, Civic and the Southbank crossing.",
        {.83f,.62f,1.f,1},4,EventType::Endurance,sport|pro|elite,12,20},
    {"Orchard Endurance","Endurance","Orchard circuit","Five laps on vineyard roads and the eastern belt.",
        {.83f,.62f,1.f,1},5,EventType::Endurance,street|sport|pro,6,12},
    {"Highridge Circuit","Circuit","Northern suburbs","Sweep through Highridge and the lanes around Crown Farm.",
        {.63f,.96f,.43f,1},2,EventType::Circuit,street|sport|pro,2,7},
    {"White Barn Sprint","Sprint","Northern country lanes","Race from White Barn Lane down to the northern Beltway junction.",
        {.38f,.84f,1.f,1},1,EventType::Sprint,street|sport,1,4},
    {"Glasshouse Circuit","Circuit","Eastern suburbs","Loop round the glasshouses and the sweeping Mill Brook Lane.",
        {.64f,1.f,.40f,1},2,EventType::Circuit,sport|pro|elite,8,15},
    {"Eastfield Sprint","Sprint","East Parkway to Hollow End","Head out from Chapel Gardens and race past the eastern mill.",
        {.37f,.89f,1.f,1},1,EventType::Sprint,street|sport|pro,5,10},
    {"Granary Endurance","Endurance","Southern suburbs","Race between the old mill and the southernmost crossroads.",
        {.84f,.63f,1.f,1},4,EventType::Endurance,sport|pro|elite,10,17},
    {"Vineyard Sprint","Sprint","South Silo to Vine Farm","Run from Granary Road through Easthope and the southern vineyards.",
        {.39f,.87f,.98f,1},1,EventType::Sprint,street|sport,1,5},
    {"Beacon Ridge Circuit","Circuit","Western suburbs","Climb Beacon Hill and sweep back around West Paddock.",
        {.69f,.97f,.46f,1},2,EventType::Circuit,street|sport|pro,3,9},
    {"Moorland Endurance","Endurance","Western country lanes","Take on the long turns and rolling crests around Moorlook.",
        {.84f,.63f,1.f,1},4,EventType::Endurance,sport|pro|elite,10,16},
    {"Crown Pastures Circuit","Circuit","Northern farm roads","A compact loop between Heather Lane and the northern pastures.",
        {.63f,.96f,.43f,1},2,EventType::Circuit,street|sport,4,9},
    {"Hedgerow Sprint","Sprint","Northern Beltway lanes","Climb from Hedgerow Road through White Barn and finish on North Pastures.",
        {.38f,.84f,1.f,1},1,EventType::Sprint,street|sport,1,4},
    {"Copper Hill Endurance","Endurance","Eastern mills and hills","Loop the old mill, glasshouses and Copper Hill through four laps.",
        {.84f,.63f,1.f,1},4,EventType::Endurance,pro|elite,12,19},
    {"Charter Fields Sprint","Sprint","East Beltway to Charter Fields","From Hollow End, sweep back across the parkway and finish at Fir Crescent.",
        {.38f,.84f,1.f,1},1,EventType::Sprint,sport|pro,7,12},
    {"Meadowgate Circuit","Circuit","Southern mill roads","Link the southern mill and silo through the long Easthope bends.",
        {.69f,.97f,.46f,1},2,EventType::Circuit,street|sport,2,6},
    {"Old Mill Sprint","Sprint","South Beltway to Vine Farm","Run from Mill Meadow past the grain silos and back through the vineyard.",
        {.39f,.87f,.98f,1},1,EventType::Sprint,sport|pro,10,16},
    {"Fenland Sprint","Sprint","Western marsh roads","Start on Marsh Road, climb Beacon Hill and finish near the old fen farm.",
        {.38f,.84f,1.f,1},1,EventType::Sprint,street|sport,1,5},
    {"Slate Hills Endurance","Endurance","Western ridge roads","Race four laps between the slate fields and the steep Moorlook ridge.",
        {.84f,.63f,1.f,1},4,EventType::Endurance,pro|elite,15,20},
    {"Beltway Circuit","Circuit","Beltway 40","Run a full lap of the closed Beltway on its outer carriageway.",
        {.37f,.85f,.95f,1},1,EventType::Circuit,sport|pro|elite,9,20},
    {"Cross-City Sprint","Sprint","East–West Expressway","Race across Glassport on the eastbound motorway.",
        {.38f,.90f,.83f,1},1,EventType::Sprint,street|sport|pro,4,14},
    {"North–South Staging","Staging","North–South Expressway","Stage side by side for a standing-start half mile.",
        {1.f,.67f,.33f,1},1,EventType::Staging,sport|pro|elite,5,20},
    {"Northfields Interchange Circuit","Circuit","Beltway and northern suburbs","Join the Beltway, take the next district exit and return through the northern neighborhoods.",
        {.66f,.92f,.40f,1},2,EventType::Circuit,sport|pro|elite,6,16},
    {"Market to Meadow Sprint","Sprint","City streets, Beltway and southern suburbs","Leave the city, run the Beltway and finish past the off-ramp in the outer neighborhoods.",
        {.32f,.89f,1.f,1},1,EventType::Sprint,street|sport|pro,3,13},
    {"Beltway Staging","Staging","Beltway 40","A staged quarter-mile sprint on the closed motorway.",
        {1.f,.55f,.29f,1},1,EventType::Staging,street|sport|pro,1,16},
    {"Inner Beltway Circuit","Circuit","Beltway 40 inner carriageway","A full motorway lap in the opposite direction on the inner lanes.",
        {.66f,.84f,1.f,1},1,EventType::Circuit,sport|pro|elite,7,18},
    {"North Link Sprint","Sprint","North–South Expressway","Race north across Glassport along the closed expressway.",
        {.36f,.81f,1.f,1},1,EventType::Sprint,sport|pro|elite,6,17},
    {"Harbor Interchange Circuit","Circuit","Harbor streets and Beltway","Run the highway above the waterfront, then take the local streets back to the grid.",
        {.41f,.84f,.87f,1},2,EventType::Circuit,street|sport|pro,4,13},
    {"Orchard Exchange Sprint","Sprint","Orchard lanes and Beltway","Leave the orchard district, join the ring and race through to the next neighborhood.",
        {.68f,.89f,.45f,1},1,EventType::Sprint,street|sport|pro,2,11},
    {"Northwood Lane Circuit","Circuit","White Barn lanes","A lap past White Barn and the northern hedgerows.",
        {.70f,.89f,.47f,1},2,EventType::Circuit,street|sport|pro,1,8},
    {"Slate Field Classic","Circuit","Beacon Ridge and Slate Field","Climb out of Beacon Ridge and race back through the slate country.",
        {.72f,.60f,.96f,1},3,EventType::Circuit,street|sport|pro,5,14},
    {"Granary Trail Endurance","Endurance","Easthope and Mill Meadow","Four laps linking Easthope, the granary, and Mill Meadow.",
        {.85f,.68f,1.f,1},4,EventType::Endurance,sport|pro|elite,9,20},
    {"Mill Brook Circuit","Circuit","Eastfield and Copper Hill","Sweep through Windbreak Lane and the country roads east of the Beltway.",
        {.66f,.94f,.53f,1},2,EventType::Circuit,street|sport|pro,2,11},
    {"South Granary Sprint","Sprint","Granary Crossroad and Orchard Road","Start on the crossroad and finish on the approach to Orchard Road.",
        {.40f,.87f,.95f,1},1,EventType::Sprint,street|sport|pro,1,9},
    {"Moor Gate Sprint","Sprint","Moorland and the west marshes","Fast rural links give way to the tight turns of Moor Road.",
        {.38f,.84f,.99f,1},1,EventType::Sprint,street|sport|pro,2,12},
    {"Runway 12R Sprint","Sprint","Closed airport runway","Race along the southern runway from a dedicated starting grid.",
        {.38f,.86f,1.f,1},1,EventType::Sprint,street|sport|pro,1,10},
    {"Runway 30R Half Mile","Drag","Closed airport runway","An eight-lane half mile with a long braking zone past the finish.",
        {1.f,.65f,.34f,1},1,EventType::Drag,sport|pro|elite,6,20},
    {"Control Tower Circuit","Circuit","Runways and taxiways","Link both runways with tight turns on the perimeter taxiways.",
        {.67f,.94f,.49f,1},2,EventType::Circuit,sport|pro|elite,4,18},
    {"Northstar Oval","Circuit","Speedway","Stay high on the oval and carry speed past the grandstand.",
        {.97f,.66f,.21f,1},4,EventType::Circuit,sport|pro|elite,2,20},
    {"Northstar Infield","Circuit","Technical course","Dive inside at the west turn and thread the infield bends.",
        {.41f,.91f,.79f,1},2,EventType::Circuit,street|sport|pro,1,13},
    {"South Esses","Circuit","Southern extension","Brake at the split for the double apex and the south hairpin.",
        {.96f,.45f,.27f,1},3,EventType::Circuit,street|sport|pro,1,16},
    {"East Bend","Circuit","Eastern extension","Take the inside fork through the Eastern switchbacks.",
        {.26f,.80f,.99f,1},3,EventType::Circuit,street|sport|pro,1,16},
    {"Riverside Circuit","Circuit","Eastern extension","Use the long outside sweep along the riverbank.",
        {.39f,.94f,.69f,1},3,EventType::Circuit,sport|pro|elite,3,20},
    {"Northstar Grand Prix","Circuit","South and east","Link the South Esses with the technical East Bend.",
        {.95f,.50f,.82f,1},3,EventType::Circuit,sport|pro|elite,4,20},
    {"Northstar Endurance","Endurance","Full outer course","Run both extensions using the long riverside sweep.",
        {.87f,.67f,1.f,1},4,EventType::Endurance,sport|pro|elite,6,20}
}};
constexpr std::array<SurfaceSpec, 8> surfaces{{
    {1.14f,.013f,0,.108f,.115f,.79f,"Asphalt"}, {.84f,.016f,0,.127f,.136f,.63f,"Wet asphalt"},
    {.79f,.051f,.82f,.177f,.212f,.82f,"Gravel"}, {.91f,.036f,.62f,.157f,.181f,.82f,"Clay"},
    {1.035f,.016f,0,.115f,.126f,.76f,"Concrete"}, {.55f,.068f,1,.192f,.240f,.68f,"Runoff"},
    {.92f,.024f,.06f,.125f,.135f,.73f,"Kerb"}, {.70f,.022f,.02f,.146f,.151f,.62f,"Wet apron"}
}};
}
const TrackInfo& trackInfo(Venue venue) { return names.at(unsigned(venue)); }
const SurfaceSpec& surfaceSpec(Surface surface) { return surfaces.at(unsigned(surface)); }

void Track::buildStreetCourse() {
    const auto venue=venue_;
    const auto& city=cityLayout();
    const auto route=city.route(venue);
    const std::size_t n=route.size();
    struct Corner { V3 entry, center, exit; float trim; const CityJunction* circle{}; };
    std::vector<Corner> corners;
    corners.reserve(n);
    const auto onStreet=[](const CityStreet& road,unsigned from,float distance) {
        return road.at(road.junctions[0]==from?distance:road.length-distance);
    };
    halfWidth_=8.f;
    for (std::size_t i=0;i<n;++i) {
        const unsigned id=route[i], before=route[(i+n-1)%n], after=route[(i+1)%n];
        if (!closed() && (i==0 || i+1==n)) {
            corners.push_back({{},{},{},0.f});
            continue;
        }
        const auto& incoming=city.streetBetween(before,id);
        const auto& outgoing=city.streetBetween(id,after);
        halfWidth_=std::min(halfWidth_,outgoing.halfWidth);
        const auto& node=city.junctions()[id];
        const V3 p=node.position;
        const float r=node.islandRadius>0.f?std::min(node.radius*1.08f,std::min(incoming.length,outgoing.length)*.46f):
            std::min(node.radius*.95f,std::min(incoming.length,outgoing.length)*.27f);
        corners.push_back({onStreet(incoming,id,r),p,onStreet(outgoing,id,r),r,node.islandRadius>0.f?&node:nullptr});
    }
    const auto push=[&](V3 p) {
        p.y=city.elevation(p.x,p.z);
        if (!points_.empty()) {
            const float distance=rf::flatDistance(p,points_.back().position);
            if (distance<.008f) return;
            length_+=distance;
        }
        points_.push_back({p,{},{},length_});
    };
    const auto leg=[&](const CityStreet& road,unsigned from,float start,float end,bool includeEnd=true) {
        const int steps=std::max(1,int(std::ceil(std::abs(end-start)/2.3f)));
        for (int i=1;i<steps+(includeEnd?1:0);++i)
            push(onStreet(road,from,rf::mix(start,end,float(i)/float(steps))));
    };
    const auto curve=[&](const Corner& turn) {
        if (turn.circle) {
            for (const auto p:turn.circle->circulation(turn.entry,turn.exit)) push(p);
            return;
        }
        for (int i=1;i<=9;++i) {
            const float t=float(i)/9.f;
            push(rf::mix(rf::mix(turn.entry,turn.center,t),rf::mix(turn.center,turn.exit,t),t));
        }
    };
    const auto& first=city.streetBetween(route[0],route[1]);
    if (!closed()) {
        const bool drag=trackInfo(venue).type==EventType::Drag;
        halfWidth_=drag?first.halfWidth:std::min(halfWidth_,first.halfWidth);
        const float firstEnd=first.length-corners[1].trim;
        const float start=drag?(venue==Venue::QuarterMile?72.f:168.f):
            std::min(firstEnd*.65f,std::max(49.f,firstEnd*.43f));
        push(onStreet(first,route[0],std::max(3.f,start-61.f)));
        leg(first,route[0],std::max(3.f,start-61.f),start);
        const float zero=length_;
        gates_.push_back({zero,first.halfWidth});
        if (drag) {
            const float distance=venue==Venue::QuarterMile?402.336f:804.672f;
            leg(first,route[0],start,start+distance);
            const float finish=length_;
            leg(first,route[0],start+distance,std::min(first.length-11.f,start+distance+150.f));
            length_=finish-zero;
        } else {
            leg(first,route[0],start,firstEnd);
            for (std::size_t i=1;i+1<n;++i) {
                const auto& turn=corners[i];
                const auto& road=city.streetBetween(route[i],route[i+1]);
                const float end=road.length-corners[i+1].trim;
                const bool final=i+2==n;
                const float gate=rf::mix(turn.trim,end,final?.62f:.50f);
                curve(turn);
                leg(road,route[i],turn.trim,gate);
                if (final) {
                    const float finish=length_;
                    leg(road,route[i],gate,end-2.f);
                    length_=finish-zero;
                } else {
                    gates_.push_back({length_,road.halfWidth});
                    leg(road,route[i],gate,end);
                }
            }
        }
        for (auto& point:points_) point.s-=zero;
        for (auto& gate:gates_) gate.distance-=zero;
    } else {
        const float firstFinish=first.length-corners[1].trim;
        const float start=rf::mix(corners[0].trim,firstFinish,.57f);
        push(onStreet(first,route[0],start));
        gates_.push_back({0.f,first.halfWidth});
        leg(first,route[0],start,firstFinish);
        for (std::size_t i=1;i<n;++i) {
            const auto& turn=corners[i];
            const auto& next=corners[(i+1)%n];
            const auto& road=city.streetBetween(route[i],route[(i+1)%n]);
            const float finish=road.length-next.trim;
            const float gate=rf::mix(turn.trim,finish,.52f);
            curve(turn);
            leg(road,route[i],turn.trim,gate);
            gates_.push_back({length_,road.halfWidth});
            leg(road,route[i],gate,finish);
        }
        curve(corners.front());
        leg(first,route[0],corners.front().trim,start,false);
        length_+=rf::flatDistance(points_.front().position,points_.back().position);
    }
}

void Track::buildNorthstarCourse() {
    // All configurations cross the same chequered line 146 m down the
    // main straight. Uniform spacing keeps curvature and AI lookahead
    // continuous across the joins between differently sampled branches.
    const auto lap=northstar::racingLoop(venue_);
    std::vector<float> stations(lap.size());
    for (std::size_t i=1;i<lap.size();++i)
        stations[i]=stations[i-1]+rf::flatDistance(lap[i],lap[i-1]);
    length_=stations.back();
    const unsigned count=unsigned(std::ceil(length_/2.f));
    halfWidth_=venue_==Venue::NorthstarOval?northstar::halfWidth(northstar::Route::Oval):7.f;
    points_.reserve(count);
    for (unsigned i=0;i<count;++i) {
        const float s=length_*float(i)/float(count);
        const float local=std::fmod(s+146.f,length_);
        const auto j=std::size_t(std::upper_bound(stations.begin(),stations.end(),local)-stations.begin());
        const float f=(local-stations[j-1])/(stations[j]-stations[j-1]);
        const auto point=rf::mix(lap[j-1],lap[j],f);
        points_.push_back({point,{},{},s});
        // Gates follow the selected branch, so remaining on the oval
        // cannot earn a lap on an extended configuration.
        if (i%40u==0 && length_-s>39.f) {
            const bool oval=northstar::edge(point,northstar::Route::Oval)<-9.f;
            gates_.push_back({s,oval?9.5f:halfWidth_});
        }
    }
}

Track::Track(Venue venue) : venue_(venue) {
    if (northstarRace(venue)) buildNorthstarCourse();
    else if (airportRace(venue)) buildAirportCourse();
    else if (mixedCourse()) buildMixedCourse();
    else if (venue==Venue::BeltwayCircuit || venue==Venue::InnerBeltwayCircuit || venue==Venue::BeltwayStaging)
        buildMotorwayCourse(0u);
    else if (venue==Venue::CrossCitySprint) buildMotorwayCourse(2u);
    else if (venue==Venue::NorthSouthStaging || venue==Venue::NorthLinkSprint) buildMotorwayCourse(1u);
    else buildStreetCourse();
    const std::size_t count = points_.size();
    bounds_.lo = bounds_.hi = points_[0].position;
    for (std::size_t i = 0; i < count; ++i) {
        auto& current = points_[i];
        const auto& previous = points_[closed()?(i+count-2)%count:i>2?i-2:0];
        const auto& next = points_[closed()?(i+2)%count:std::min(i+2,count-1)];
        const V3 a = i==0 && !closed()?rf::normalized(next.position-current.position):rf::normalized(current.position-previous.position);
        const V3 b = i+1==count && !closed()?a:rf::normalized(next.position-current.position);
        current.tangent = rf::normalized(a+b);
        current.side = rf::normalized(rf::cross({0,1,0},current.tangent));
        current.curvature = rf::dot(b-a, current.side) / (rf::flatDistance(previous.position,next.position)*.5f);
        bounds_.lo.x = std::min(bounds_.lo.x,current.position.x);
        bounds_.lo.y = std::min(bounds_.lo.y,current.position.y);
        bounds_.lo.z = std::min(bounds_.lo.z,current.position.z);
        bounds_.hi.x = std::max(bounds_.hi.x,current.position.x);
        bounds_.hi.y = std::max(bounds_.hi.y,current.position.y);
        bounds_.hi.z = std::max(bounds_.hi.z,current.position.z);
    }
    constexpr float searchRadius = 34;
    cellX_ = bounds_.lo.x-searchRadius;
    cellZ_ = bounds_.lo.z-searchRadius;
    columns_ = int(std::ceil((bounds_.hi.x+searchRadius-cellX_)/cellSize_));
    rows_ = int(std::ceil((bounds_.hi.z+searchRadius-cellZ_)/cellSize_));
    cells_.resize(std::size_t(columns_)*std::size_t(rows_));
    for (unsigned i=0; i<count-unsigned(!closed()); ++i) {
        const V3 a = points_[i].position, b = points_[(i+1)%count].position;
        const int x0 = std::max(0,int(std::floor((std::min(a.x,b.x)-cellX_-searchRadius)/cellSize_)));
        const int z0 = std::max(0,int(std::floor((std::min(a.z,b.z)-cellZ_-searchRadius)/cellSize_)));
        const int x1 = std::min(columns_-1,int((std::max(a.x,b.x)-cellX_+searchRadius)/cellSize_));
        const int z1 = std::min(rows_-1,int((std::max(a.z,b.z)-cellZ_+searchRadius)/cellSize_));
        for (int z=z0; z<=z1; ++z) {
            for (int x=x0; x<=x1; ++x) {
                const float left=cellX_+float(x)*cellSize_,front=cellZ_+float(z)*cellSize_;
                const float dx=std::max({left-std::max(a.x,b.x),std::min(a.x,b.x)-left-cellSize_,0.f});
                const float dz=std::max({front-std::max(a.z,b.z),std::min(a.z,b.z)-front-cellSize_,0.f});
                cells_[std::size_t(z*columns_+x)].push_back({i,dx*dx+dz*dz});
            }
        }
    }
    for (auto& cell:cells_)
        std::stable_sort(cell.begin(),cell.end(),[](const auto& a,const auto& b){return a.minimumSquared<b.minimumSquared;});
    constexpr float turnThreshold=.013f,step=3.8f;
    for (float s=0;s<length_;s+=step) {
        const float k=(at(s-3.f).curvature+at(s).curvature*2.f+at(s+3.f).curvature)*.25f;
        if (std::abs(k)<turnThreshold) continue;
        if (turns_.empty() || s-turns_.back().exit>13.f || k*turns_.back().curvature<0) {
            turns_.push_back({s,s,s+step,k});
            continue;
        }
        auto& previous=turns_.back();
        previous.exit=s+step;
        if (std::abs(k)>std::abs(previous.curvature)) { previous.curvature=k; previous.apex=s; }
    }
    std::erase_if(turns_,[](const auto& turn){return turn.exit-turn.entry<7.f && std::abs(turn.curvature)<.028f;});
}

float Track::wrap(float s) const {
    if (!closed()) return std::clamp(s,points_.front().s,points_.back().s);
    s = std::fmod(s,length_);
    return s < 0 ? s+length_ : s;
}
float Track::gap(float from, float to) const {
    return closed()?wrap(to-from+length_*.5f)-length_*.5f:to-from;
}
Track::Interval Track::interval(float s) const {
    s=wrap(s);
    const auto upper = std::upper_bound(points_.begin(),points_.end(),s,
        [](float value,const TrackPoint& point) {return value<point.s;});
    if (!closed() && upper==points_.end())
        return {points_[points_.size()-2],points_.back(),s,1.f};
    const auto& a = *std::prev(upper);
    const auto& b = upper == points_.end() ? points_.front() : *upper;
    const float t = (s-a.s)/((upper==points_.end()?length_:b.s)-a.s);
    return {a,b,s,t};
}
TrackPoint Track::at(float distance) const {
    const auto [a,b,s,t]=interval(distance);
    const V3 dir = rf::normalized(rf::mix(a.tangent,b.tangent,t));
    return {rf::mix(a.position,b.position,t),dir,rf::normalized(rf::cross({0,1,0},dir)),s,
            rf::mix(a.curvature,b.curvature,t)};
}
float Track::curvatureAt(float distance) const {
    const auto match=interval(distance);
    return rf::mix(match.from.curvature,match.to.curvature,match.fraction);
}
float Track::gateDistance(int sequence) const {
    if (!closed() && sequence>=gateCount()) return length_;
    int index=sequence%gateCount();
    if (index<0) index+=gateCount();
    return float((sequence-index)/gateCount())*length_+gates_[std::size_t(index)].distance;
}
float Track::gateHalfWidth(int sequence) const {
    if (!closed() && sequence>=gateCount()) return halfWidth_;
    const int index=(sequence%gateCount()+gateCount())%gateCount();
    return gates_[std::size_t(index)].halfWidth;
}

V3 Track::lane(float s,float offset,float raise) const {
    const auto point=at(s);
    V3 position=point.position+point.side*offset;
    if (motorway_) {
        const auto deck=cityLayout().highway().contact(position+V3{0,.23f,0},.20f);
        position.y=(deck && (mixedCourse() || deck->section==*motorway_)?deck->height:point.position.y)+raise;
    } else {
        const auto& city=cityLayout();
        // An island pinches the usable width. Limit a requested lateral lane
        // locally, retaining the full width and passing room on the straights.
        if (std::abs(offset)>.05f && city.islandClearance(point.position)<16.f) {
            const auto open=[&](V3 p){return city.islandClearance(p)>.37f && city.roadClearance(p)<-.38f;};
            if (!open(position)) {
                float low=0.f,high=1.f;
                for (int i=0;i<8;++i) {
                    const float t=(low+high)*.5f;
                    if (open(point.position+point.side*(offset*t))) low=t;
                    else high=t;
                }
                position=point.position+point.side*(offset*low);
            }
        }
        position.y=elevation(position.x,position.z)+raise;
    }
    return position;
}
Projection Track::project(V3 position) const {
    const float x=position.x,z=position.z;
    const int cx=int(std::floor((x-cellX_)/cellSize_)),cz=int(std::floor((z-cellZ_)/cellSize_));
    const std::vector<CellSegment>* cell=nullptr;
    if (cx>=0 && cz>=0 && cx<columns_ && cz<rows_)
        cell=&cells_[std::size_t(cz*columns_+cx)];
    float best = std::numeric_limits<float>::max(), fraction = 0;
    unsigned index = 0;
    const auto check = [&](unsigned i) {
        const auto& a = points_[i].position;
        const auto& b = points_[(i+1)%points_.size()].position;
        const float dx=b.x-a.x, dz=b.z-a.z;
        const float qx=x-a.x, qz=z-a.z;
        const float t=rf::clamp((qx*dx+qz*dz)/(dx*dx+dz*dz));
        const float ex=qx-dx*t, ez=qz-dz*t;
        const float d=ex*ex+ez*ez;
        if (d<best || (d==best && i<index)) {
            best=d;
            fraction=t;
            index=i;
        }
    };
    if (cell && !cell->empty()) {
        for (const auto& candidate:*cell) {
            if (candidate.minimumSquared>best) break;
            check(candidate.index);
        }
    } else {
        for (unsigned i=0;i<points_.size()-unsigned(!closed());++i)
            check(i);
    }
    const auto& a = points_[index];
    const unsigned next = (index+1)%unsigned(points_.size());
    const auto& b = points_[next];
    const float s = wrap(rf::mix(a.s,next?b.s:length_,fraction));
    const V3 nearestPoint = rf::mix(a.position,b.position,fraction);
    const float offset = rf::dot(V3{x-nearestPoint.x,0,z-nearestPoint.z},rf::mix(a.side,b.side,fraction));
    return Projection{s,offset,std::sqrt(best)};
}
std::optional<TurnAhead> Track::nextTurn(float s,float range,bool reverse) const {
    std::optional<TurnAhead> nearestTurn;
    for (const auto& turn:turns_) {
        const float offset=s-turn.entry;
        const float ahead=reverse?s-turn.exit:turn.entry-s;
        const float d=closed()?(wrap(offset)<turn.exit-turn.entry?0.f:wrap(ahead)):
            (offset>=0.f && s<turn.exit?0.f:ahead);
        if (d>=0.f && d<=range && (!nearestTurn || d<nearestTurn->distance)) nearestTurn=TurnAhead{d,reverse?-turn.curvature:turn.curvature};
    }
    return nearestTurn;
}

SurfaceContact Track::surfaceAt(float s,float offset) const {
    const auto point=at(s);
    const V3 p=point.position+point.side*offset;
    if (motorway_) return cityLayout().tirePatch(p+V3{0,.23f,0},point.tangent,.32f,.22f).material;
    return ground(p.x,p.z).material;
}
float Track::elevation(float x,float z) const { return cityLayout().elevation(x,z); }
GroundSample Track::ground(float x,float z,bool withNormal) const { return cityLayout().ground(x,z,withNormal); }
GroundSample Track::tirePatch(V3 p,V3 forward,float radius,float tread) const {
    return cityLayout().tirePatch(p,forward,radius,tread);
}
}
