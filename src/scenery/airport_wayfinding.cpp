#include "airport_art.hpp"
#include "northstar.hpp"
#include "highway_panel.hpp"

namespace relay::scenery {
namespace {

using namespace airfield;

struct Guide {
    std::string_view title,subtitle;
    int arrow{};
    bool motorway{};
};

void face(Art& art,V3 center,V3 normal,float width,float height,const Guide& destination,bool overhead) {
    HighwayPanel panel(art,center,normal,width,height);
    if (destination.motorway) panel.motorway(-width*.412f,0.f,height*.48f);
    const float align=destination.motorway?-.16f:-width*.09f;
    panel.text(destination.title,align,height*.143f,height*.262f);
    panel.text(destination.subtitle,align,-height*.196f,height*.172f);
    const auto turn=destination.arrow?rf::normalized(panel.face().right*float(destination.arrow)+up*.24f):up;
    panel.arrow(width*.40f,-height*.19f,turn,height*.39f);
    panel.publish();
    lightHighwaySign(art,panel.face(),overhead,~0u,overhead?.84f:.75f);
    ++art.art.airportGuideSigns;
}

bool groundBoard(Art& art,const CityLayout& city,const CityStreet& road,bool forward,float station,Guide guide) {
    const auto heading=road.heading(station,forward);
    const auto normal=heading*-1.f;
    const auto across=rf::cross(up,normal);
    const float side=forward?1.f:-1.f;
    auto ground=road.at(station,side*(road.halfWidth+4.38f));
    ground.y=city.elevation(ground.x,ground.z);
    const auto left=ground-across*1.72f,right=ground+across*1.72f;
    for (const auto& foot:{left,right}) {
        const auto local=airport::toLocal(foot);
        const bool atAirport=airport::contains(foot);
        const bool occupied=atAirport?
            airport::cargoHall.contains(local,1.1f) ||
            airport::aviationGallery.contains(local,12.f) ||
            rf::flatDistance(local,airport::compassPlaza)<17.5f ||
            std::ranges::any_of(airport::businesses,[&](const auto& site){return site.building.contains(local,1.1f);}) ||
            std::ranges::any_of(airport::garages,[&](const auto& site) {
                return site.building.contains(local,1.1f) || site.throat.contains(local,1.1f);
            }):city.occupiesService(foot,.65f);
        if (city.roadClearance(foot)<1.17f || occupied || northstar::reserved(foot,4.f) || city.waterAt(foot.x,foot.z) ||
            !clearAboveRoad(city.highway(),foot,5.1f)) return false;
        auto base=foot;
        base.y=city.elevation(foot.x,foot.z);
        if (!airport::vehicleAccess(foot,true) || !art.fixtureFits(base,.45f,ground.y+4.30f-base.y)) return false;
    }
    const auto panel=ground+up*3.53f+normal*.165f;
    const auto reach=across*2.42f;
    if (!art.spanFits(panel-reach,panel+reach,1.04f)) return false;
    art.reserveSpan(panel-reach,panel+reach,1.04f);
    for (auto foot:{left,right}) {
        foot.y=city.elevation(foot.x,foot.z);
        art.reserveFixture(foot,.45f,ground.y+4.30f-foot.y);
        boxWithCollision(art,BoardConcrete,foot+up*.20f,{.59f,.42f,.63f},concrete);
        art.beam(Galvanized,foot+up*.25f,ground+across*rf::dot(foot-ground,across)+up*4.25f,.15f,.23f,steel);
        art.obstacle(foot+up*2.03f,{.19f,4.07f,.26f});
    }
    face(art,ground+up*3.53f+normal*.165f,normal,4.83f,1.57f,guide,false);
    return true;
}

void roadside(Art& art,const CityLayout& city,const CityStreet& road,bool forward,Guide guide) {
    for (const float distance:{58.f,43.f,74.f,89.f,33.f,51.f,39.f,27.f,98.f}) {
        if (distance>road.length*.45f) continue;
        const float station=forward?road.length-distance:distance;
        if (groundBoard(art,city,road,forward,station,guide)) return;
    }
}

bool tryGantry(Art& art,const CityLayout& city,const CityStreet& road,bool forward,float station,
            std::span<const Guide> destinations) {
    const auto heading=road.heading(station,forward);
    const auto normal=heading*-1.f;
    const auto across=rf::cross(up,normal);
    auto center=road.at(station);
    center.y=city.streetElevation(road,station,0.f);
    const float radius=road.halfWidth+2.16f;
    constexpr float header=7.1f;
    const auto p=center-across*radius+up*header,q=center+across*radius+up*header;
    // Include any panel projecting beyond the support leg on the airfield side.
    const auto farEdge=std::max(radius,destinations.size()==1u?11.7f:float(destinations.size())*8.35f);
    const auto endPanel=center+up*header+across*farEdge;
    if (!art.spanFits(p,endPanel,1.31f)) return false;
    for (auto top:{p,q}) {
        const auto base=V3{top.x,city.elevation(top.x,top.z),top.z};
        if (city.roadClearance(base)<1.1f || northstar::reserved(base,4.f) ||
            !art.fixtureFits(base,.71f,top.y+.52f-base.y)) return false;
    }
    art.reserveSpan(p,endPanel,1.31f);
    const auto buildLeg=[&](V3 top) {
        auto base=top;
        base.y=city.elevation(base.x,base.z);
        const float height=top.y-base.y;
        art.reserveFixture(base,.71f,height+.52f);
        boxWithCollision(art,BoardConcrete,base+up*.40f,{.96f,.80f,.99f},concrete);
        art.beam(BridgeSteel,base+up*.43f,top+up*.22f,.42f,.49f,steel);
        art.obstacle(base+up*(height*.5f),{.46f,height,.53f});
        for (const float sign:{-1.f,1.f}) {
            const auto corner=base+heading*(sign*.32f);
            art.cyl(Galvanized,corner+up*.834f,{.087f,.068f,.087f},steel);
        }
    };
    buildLeg(p);
    buildLeg(q);
    art.beam(Galvanized,p-up*.42f,q-up*.42f,.43f,.31f,steel);
    art.beam(Galvanized,p+up*.40f,q+up*.40f,.43f,.32f,steel);
    const auto count=std::max(3u,unsigned(std::ceil(radius/1.82f)));
    for (unsigned index=0;index<count;++index) {
        const auto start=rf::mix(p,q,float(index)/float(count));
        const auto end=rf::mix(p,q,float(index+1u)/float(count));
        const float first=index%2u?.39f:-.39f;
        art.beam(BridgeSteel,start+up*first,end-up*first,.145f,.12f,steel);
    }
    const float width=destinations.size()==1u?10.0f:7.95f;
    for (std::size_t index=0;index<destinations.size();++index) {
        const float offset=destinations.size()==1u?6.7f:(float(index)+.5f)*8.35f;
        const auto board=center+across*offset+up*header+normal*.42f;
        for (float side:{-.36f,.36f}) {
            const auto back=board+across*(width*side)-normal*.17f;
            art.cube(Galvanized,back,{.095f,1.18f,.20f},steel,std::atan2(normal.x,normal.z));
        }
        face(art,board,normal,width,1.78f,destinations[index],true);
    }
    return true;
}

void gantry(Art& art,const CityLayout& city,const CityStreet& road,bool forward,float station,
            std::span<const Guide> destinations) {
    for (float move:{0.f,4.f,-4.f,8.f,-8.f,14.f,-14.f,20.f,-20.f}) {
        const float candidate=station+move;
        if (candidate<7.f || candidate>road.length-7.f) continue;
        if (tryGantry(art,city,road,forward,candidate,destinations)) return;
    }
}

int branchArrow(const CityLayout& city,unsigned node,unsigned approach,std::string_view outgoing,bool forwardOnly=false) {
    const auto& road=city.streets()[approach];
    const bool arriving=road.junctions[1]==node;
    const auto heading=road.heading(arriving?road.length:0.f,arriving);
    for (const unsigned index:city.junctions()[node].streets) {
        if (index==approach || city.streets()[index].name!=outgoing) continue;
        const auto& next=city.streets()[index];
        const bool departing=next.junctions[0]==node;
        if ((forwardOnly && !departing) || (next.travelDirection() && departing!=(next.travelDirection()>0))) continue;
        const auto direction=next.heading(departing?0.f:next.length,departing);
        const float turn=rf::dot(rf::cross(heading,up),direction);
        return std::abs(turn)<.31f?0:turn>0.f?1:-1;
    }
    return 0;
}

bool joins(const CityLayout& city,unsigned junction,std::string_view name) {
    return std::ranges::any_of(city.junctions()[junction].streets,[&](unsigned index) {
        return city.streets()[index].name==name;
    });
}

} // namespace

void airportWayfinding(Art& art,const CityLayout& city) {
    const auto roads=city.streets();
    const unsigned parkwayHub=roads[city.airportArrival().street].junctions[1];
    const auto terminal=city.junctions()[parkwayHub].position;
    const auto& metro=city.railway().stations()[unsigned(RailStop::Airport)];
    const auto metroRoad=city.nearestRoad(metro.approach,true);
    const Guide rail{"AIRPORT METRO","G1  /  CITY CENTRE"};
    const Guide ring{"M40  GLASSPORT BELTWAY","CITY  /  RING ROAD",0,true};
    for (unsigned index=0;index<roads.size();++index) {
        const auto& road=roads[index];
        if (!road.airportAccess && !road.northstarDirection) continue;
        const auto from=road.junctions[0],to=road.junctions[1];
        const auto name=road.name;
        if (index==metroRoad.street) for (bool forward:{false,true}) {
            const auto travel=road.heading(metroRoad.along,forward);
            auto board=rail;
            const auto toEntrance=metro.entrance-metro.approach;
            board.arrow=rf::dot(rf::cross(travel,up),toEntrance)>0.f?1:-1;
            for (float advance:{47.f,31.f,22.f,39.f,55.f,26.f}) {
                const float station=metroRoad.along-(forward?advance:-advance);
                if (station>8.f && station<road.length-8.f && groundBoard(art,city,road,forward,station,board)) break;
            }
        }
        if (name=="Airport Long Stay Parking" && road.length>45.f &&
            std::ranges::any_of(city.junctions()[from].streets,[&](unsigned outgoing) {
                const auto& turn=roads[outgoing];
                return turn.name==airport::raceCheckInRoad && turn.junctions[0]==from;
            })) {
            const Guide checkIn{"AVIATION GALLERY","RUNWAY EVENTS  /  CHECK-IN",
                branchArrow(city,from,index,airport::raceCheckInRoad)};
            for (float station:{29.f,38.f,22.f})
                if (groundBoard(art,city,road,false,station,checkIn)) break;
        }
        if (road.length<85.f) continue;
        if (road.airportExpress && city.junctions()[from].motorwayFork) {
            const std::array inbound{Guide{"GLASSPORT INTERNATIONAL","M3  AIRPORT PARKWAY",0,true}};
            const auto& fork=city.junctions()[from];
            const bool outer=std::ranges::count_if(fork.streets,[&](unsigned arm) {
                return roads[arm].airportExpress;
            })==1;
            const auto entryName=outer?"Beltway East Entry":"Beltway West Flyover";
            const std::array outbound{Guide{outer?"M40  BELTWAY EAST":"M40  BELTWAY WEST",
                outer?"CITY  /  EASTBOUND":"CITY  /  WESTBOUND",branchArrow(city,from,index,entryName),true}};
            if (outer) gantry(art,city,road,true,84.f,inbound);
            gantry(art,city,road,false,outer?147.f:109.f,outbound);
        } else if (name==airport::parkwayName && to==parkwayHub) {
            const std::array directions{
                Guide{"TERMINAL PARKING","P1  /  P2  /  P3",
                    branchArrow(city,to,index,"Terminal Parking Access")},
                Guide{"VISITOR PARKING","P3  /  AVIATION GALLERY",
                    branchArrow(city,to,index,"Airport Perimeter Road")}
            };
            const bool parkingRight=directions[0].arrow>=directions[1].arrow;
            const auto order=parkingRight?directions:std::array{directions[1],directions[0]};
            gantry(art,city,road,true,road.length-113.f,order);
        } else if (name==northstar::loop && (joins(city,to,northstar::gateName) ||
                                                 joins(city,from,northstar::gateName))) {
            const bool forward=joins(city,to,northstar::gateName);
            const auto turn=branchArrow(city,forward?to:from,index,northstar::gateName);
            const std::array entry{Guide{"NORTHSTAR MOTOR PARK","CIRCUIT ENTRANCE",turn}};
            gantry(art,city,road,forward,forward?road.length-88.f:88.f,entry);
        } else if (road.northstarDirection) {
            const bool forward=road.northstarDirection>0;
            const auto onward=[&](unsigned node,bool inbound) {
                for (auto id:city.junctions()[node].streets) {
                    const auto& arm=roads[id];
                    if (id!=index && arm.northstarDirection &&
                        ((arm.junctions[0]==node)==(arm.northstarDirection>0))==inbound)
                        return branchArrow(city,node,index,arm.name);
                }
                return 0;
            };
            const auto next=forward?to:from;
            const bool mainGate=joins(city,next,northstar::gateName);
            const int turn=mainGate?branchArrow(city,next,index,northstar::gateName):
                joins(city,next,northstar::loop)?branchArrow(city,next,index,northstar::loop):onward(next,true);
            roadside(art,city,road,forward,{"NORTHSTAR MOTOR PARK",
                mainGate?"MAIN GATE":"RACEWAY  /  WEST ACCESS",turn,true});
            if (road.start.z>2200.f)
                roadside(art,city,road,!forward,{"M40  /  BELTWAY","HIGHRIDGE",onward(forward?from:to,false),true});
        } else if (name=="Airport Boulevard" && joins(city,to,"Terminal Service Drive")) {
            roadside(art,city,road,true,{"VISITOR PARKING","HOTELS  /  CAR RENTAL",
                branchArrow(city,to,index,"Airport West Bypass")});
        } else if (name=="Terminal Parking Access") {
            roadside(art,city,road,false,ring);
            const int right=branchArrow(city,to,index,"Airport Long Stay Parking");
            roadside(art,city,road,true,{"P2  /  P3  LONG STAY","TERMINALS 1  /  2",right});
        } else if (name=="Airport Hotels Approach") {
            roadside(art,city,road,true,{"AIRPORT HOTELS","P1  /  RENTAL CARS"});
            roadside(art,city,road,false,{"AIRPORT BOULEVARD","M40  /  WEST BYPASS",0,true});
        } else if (name=="Airport Hotels and Parking" || name=="Airport Long Stay Parking") {
            const bool hotels=name=="Airport Hotels and Parking";
            roadside(art,city,road,hotels,{"M3  /  CITY","TERMINAL PARKING ACCESS",
                branchArrow(city,hotels?to:from,index,"Terminal Parking Access"),true});
            roadside(art,city,road,!hotels,hotels?Guide{"P1  /  TERMINAL 1","HOTELS  /  CAR RENTAL"}:
                Guide{"P2  /  P3","TERMINAL 2  /  LONG STAY"});
        } else if (name=="Airport Long Stay Access") {
            const bool towardParking=rf::flatDistance(road.at(road.length),metro.approach)<
                rf::flatDistance(road.start,metro.approach);
            roadside(art,city,road,towardParking,{"P3  /  AVIATION GALLERY","LONG STAY  /  RACE CHECK-IN"});
            roadside(art,city,road,!towardParking,{"AIRPORT PERIMETER","METRO  /  CITY"});
        } else if (name=="Airport Perimeter Road" && to==parkwayHub) {
            roadside(art,city,road,true,{"M3  /  BELTWAY","CITY  /  PARKWAY",
                branchArrow(city,to,index,airport::parkwayName),true});
        } else if (name=="Airport Perimeter Road" && road.length>250.f) {
            const bool towardParkway=rf::flatDistance(road.at(road.length),terminal)<
                rf::flatDistance(road.start,terminal) && airport::toLocal(road.start).x>airport::layoutOrigin.x;
            if (towardParkway) roadside(art,city,road,true,{"M3  /  TERMINAL PARKING","METRO  /  AIRPORT PERIMETER",0,true});
            else roadside(art,city,road,false,{"AIRPORT BOULEVARD","WEST BYPASS  /  P1"});
        } else if (name=="Airport South Bypass" && to==parkwayHub) {
            roadside(art,city,road,true,{"M3  /  GLASSPORT BELTWAY","P2  /  P3  LONG STAY",
                branchArrow(city,to,index,airport::parkwayName),true});
            roadside(art,city,road,false,{"WEST AIRPORT ACCESS","P1  /  HOTEL DROP-OFF"});
        } else if (name=="Terminal Drop-off" || name=="Cargo Loading Loop") {
            roadside(art,city,road,true,name=="Terminal Drop-off"?
                Guide{"TERMINALS 1  /  2","DROP-OFF  /  PEDESTRIANS"}:
                Guide{"AIR CARGO","DELIVERY AND LOADING"});
        }
    }
}

} // namespace relay::scenery
