#include "signs.hpp"
#include "city_survey.hpp"
#include "furniture.hpp"
#include "roads.hpp"

#include <cstdio>
#include <queue>
#include <map>
#include <limits>

namespace relay::scenery {

void roadGuideGantry(Art& a,const CityLayout& city,unsigned from,unsigned junction,unsigned toward) {
    const auto& approach=city.streetBetween(from,junction);
    const auto& branch=city.streetBetween(junction,toward);
    const bool forward=approach.junctions[0]==from,branchForward=branch.junctions[0]==junction;
    const V3 up{0,1,0};
    const float shoulder=approach.halfWidth+std::min(1.94f,approach.sidewalk*.69f);
    std::array<V3,2> feet{};
    float station=0.f,highest=0.f;
    for (float t:{.53f,.61f,.44f,.68f}) {
        const float at=approach.length*(forward?t:1.f-t);
        const auto left=approach.at(at,-shoulder),right=approach.at(at,shoulder);
        if (city.sidewalkClearance(left)>-.21f || city.sidewalkClearance(right)>-.21f ||
            !streetFixtureFits(a,city,left,.49f) || !streetFixtureFits(a,city,right,.49f)) continue;
        if (at<city.junctions()[approach.junctions[0]].radius+12.f ||
            at>approach.length-city.junctions()[approach.junctions[1]].radius-12.f) continue;
        bool clear=true;
        for (float lateral=-shoulder;lateral<=shoulder+.25f;lateral+=1.35f) {
            auto base=approach.at(at,std::min(lateral,shoulder));
            base.y=city.streetElevation(approach,at,lateral);
            if (!clearAboveRoad(city.highway(),base,8.35f)) {
                clear=false;
                break;
            }
        }
        if (!clear || !clearAboveRoad(city.highway(),{right.x,city.elevation(right.x,right.z),right.z},8.35f)) continue;
        // The beam and hanging panel can intersect a crossing or another arm
        // even when both footings are completely clear.
        highest=-1.e9f;
        for (float offset:{-1.f,-.5f,0.f,.5f,1.f})
            highest=std::max(highest,city.streetElevation(approach,at,approach.halfWidth*offset));
        const auto barA=V3{left.x,highest+6.70f,left.z};
        const auto barB=V3{right.x,highest+6.70f,right.z};
        if (!a.spanFits(barA,barB,1.04f)) continue;
        for (auto foot:{left,right}) {
            foot.y=city.elevation(foot.x,foot.z);
            clear&=a.fixtureFits(foot,.45f,highest+7.61f-foot.y);
        }
        if (!clear) continue;
        a.reserveSpan(barA,barB,1.04f);
        feet={left,right};
        station=at;
        break;
    }
    if (station==0.f) return;
    const auto heading=approach.heading(station,forward);
    const auto normal=heading*-1.f;
    const auto right=rf::cross(up,normal);
    const float yaw=std::atan2(normal.x,normal.z);
    const float span=rf::flatDistance(feet[0],feet[1]);
    const float beamHeight=highest+7.14f;
    constexpr Color zinc{.76f,.82f,.82f,1},brace{.56f,.65f,.68f,1};
    std::array<V3,2> heads{};
    for (unsigned side=0;side<feet.size();++side) {
        auto foot=feet[side];
        foot.y=city.elevation(foot.x,foot.z);
        heads[side]={foot.x,beamHeight,foot.z};
        a.reserveFixture(foot,.45f,beamHeight+.47f-foot.y);
        a.cube(FoundryStone,foot+up*.13f,{.61f,.42f,.62f},zinc,yaw);
        a.cube(WeatheredMetal,foot+up*.365f,{.53f,.075f,.54f},zinc,yaw);
        a.beam(WeatheredMetal,foot+up*.34f,heads[side]+up*.37f,.268f,.282f,zinc);
        for (float x:{-.195f,.195f}) for (float z:{-.185f,.185f})
            a.cyl(CastIron,foot+right*x+normal*z+up*.420f,{.067f,.064f,.067f},zinc);
        a.cube(WeatheredMetal,heads[side]+up*.349f,{.34f,.098f,.37f},zinc,yaw);
        a.obstacle(foot+up*((beamHeight-foot.y+.39f)*.5f),
            {.45f,beamHeight-foot.y+.39f,.47f},yaw);
    }
    a.beam(Steel,heads[0]-up*.31f,heads[1]-up*.31f,.282f,.23f,zinc);
    a.beam(Steel,heads[0]+up*.32f,heads[1]+up*.32f,.274f,.24f,zinc);
    constexpr unsigned triangles=14;
    for (unsigned i=0;i<triangles;++i) {
        const float rise=i%2u?-.29f:.30f;
        const auto start=rf::mix(heads[0],heads[1],float(i)/triangles)+up*rise;
        const auto end=rf::mix(heads[0],heads[1],float(i+1u)/triangles)-up*rise;
        a.beam(WeatheredMetal,start,end,.095f,.109f,brace);
    }
    auto mid=approach.at(station,(forward?1.f:-1.f)*approach.laneWidth()*float(approach.lanesPerDirection())*.55f);
    mid.y=highest+6.48f;
    mid+=normal*.235f;
    const float width=std::clamp(float(branch.name.size())*.407f+.73f,3.9f,7.4f);
    signTray(a,mid+normal*.026f,normal,width,1.27f);
    a.cube(SignWhite,mid+normal*.082f,{width,1.27f,.028f},{},yaw);
    for (float edge:{-.572f,.572f})
        a.cube(SignBlack,mid+normal*.103f+up*edge,{width-.115f,.026f,.014f},{},yaw);
    for (float side:{-1.f,1.f}) {
        a.cube(SignBlack,mid+normal*.103f+right*(side*(width*.5f-.075f)),{.026f,1.16f,.014f},{},yaw);
        a.beam(WeatheredMetal,mid+right*(side*width*.383f)-normal*.135f-up*.53f,
            mid+right*(side*width*.383f)-normal*.135f+up*.89f,.084f,.092f,zinc);
    }
    lettering(a,SignBlack,branch.name,mid+normal*.118f-right*(width*.091f),right,up,
        std::min(.109f,width*.69f/(6.f*float(branch.name.size()))));
    const auto branchHeading=branch.heading(branchForward?0.f:branch.length,branchForward);
    const float turn=rf::dot(branchHeading,right);
    const auto direction=std::abs(turn)>.29f?right*std::copysign(1.f,turn):up;
    const auto lateral=rf::cross(normal,direction);
    const auto arrow=mid+normal*.118f+right*(width*.365f);
    auto& ink=a.bucket[SignBlack];
    ink.quad(arrow-direction*.283f-lateral*.077f,arrow+direction*.026f-lateral*.077f,
        arrow+direction*.026f+lateral*.077f,arrow-direction*.283f+lateral*.077f,{},normal);
    ink.triangle(arrow+direction*.314f,arrow+direction*.02f+lateral*.226f,
        arrow+direction*.02f-lateral*.226f,{},normal);
    a.obstacle((heads[0]+heads[1])*.5f,{span,.78f,.29f},yaw);
    a.obstacle(mid,{width,1.38f,.20f},yaw);
    a.flush();
}

float guideSpeed(StreetKind kind) {
    return kind==StreetKind::Avenue || kind==StreetKind::Bridge?15.65f:11.18f;
}

std::vector<float> guideTravelTimes(const CityLayout& city,RoadPoint destination) {
    const auto& roads=city.streets();
    const auto& junctions=city.junctions();
    const auto& target=roads[destination.street];
    std::vector<float> times(junctions.size(),std::numeric_limits<float>::infinity());
    using Arrival=std::pair<float,unsigned>;
    std::priority_queue<Arrival,std::vector<Arrival>,std::greater<>> queue;
    for (unsigned end=0;end<2;++end) {
        const auto junction=target.junctions[end];
        times[junction]=(end?target.length-destination.along:destination.along)/guideSpeed(target.kind);
        queue.emplace(times[junction],junction);
    }
    while (!queue.empty()) {
        const auto [time,junction]=queue.top();
        queue.pop();
        if (time>times[junction]) continue;
        for (const auto street:junctions[junction].streets) {
            const auto& road=roads[street];
            if (road.rampDirection || road.kind==StreetKind::Drag) continue;
            const auto other=road.junctions[road.junctions[0]==junction?1u:0u];
            const float arrival=time+road.length/guideSpeed(road.kind);
            if (arrival>=times[other]) continue;
            times[other]=arrival;
            queue.emplace(arrival,other);
        }
    }
    return times;
}

void advanceDirectionSigns(Art& art,const CityLayout& city) {
    const auto& roads=city.streets();
    const auto& junctions=city.junctions();
    const auto& highways=city.highway().sections();
    std::vector<std::string> entranceLabels(roads.size());
    for (const auto& ramp:highways)
        if (!ramp.mainline() && !ramp.connector() && ramp.entrance)
            entranceLabels[ramp.street]=highwayDestination(highways[ramp.mergeHighway],ramp.mergeDistance,ramp.mergeSide);
    const auto entranceDirections=highwayEntranceDirections(city);
    struct Destination {
        std::string_view name;
        RoadPoint road;
        std::vector<float> travel;
        bool service,tourist;
    };
    std::vector<Destination> destinations;
    const auto add=[&](std::string_view name,RoadPoint road,bool service=false,bool tourist=false) {
        destinations.push_back({name,road,guideTravelTimes(city,road),service,tourist});
    };
    add("WESTBANK",city.nearestRoad({-875.f,0,265.f}));
    add("FOUNDRY",city.nearestRoad({-540.f,0,-165.f}));
    add("CIVIC CENTER",city.nearestRoad({8.f,0,185.f}));
    add("EASTBANK",city.nearestRoad({715.f,0,90.f}));
    add("ORCHARD",city.nearestRoad({115.f,0,-965.f}));
    const auto suburb=[&](std::string_view name,unsigned junction) {
        add(name,city.nearestRoad(junctions.at(junction).position));
    };
    suburb("HIGHRIDGE",survey::Highridge);
    suburb("EAST MILL",survey::EastMill);
    suburb("SOUTH PASTURE",survey::SouthPasture);
    suburb("BEACON HILL",survey::BeaconHill);
    for (const auto& site:city.garages()) {
        if (site.dealer()) continue;
        const auto name=site.kind==Facility::Tuning?"PERFORMANCE":site.kind==Facility::BodyWorks?"BODY WORKS":
            site.kind==Facility::Safehouse?"SAFEHOUSE":"REPAIR";
        add(name,site.approach,true);
    }
    for (const auto& station:city.fuelSites()) add("FUEL",station.approach,true);
    for (const auto& landmark:city.destinationSites())
        if (outerLandmark(landmark.kind)) add(landmark.name,landmark.approach,false,true);
    constexpr float width=3.12f;
    // Index tall roadside objects just once. A vacant spot for the feet of
    // a board can still put a palm trunk in front of its lettering.
    constexpr float cellSize=32.f;
    struct Screen { V3 position; float radius,halfHeight; };
    std::map<std::pair<int,int>,std::vector<Screen>> screens;
    const auto cell=[](float x){ return int(std::floor(x/cellSize)); };
    for (const auto& item:art.art.obstacles) {
        const auto half=item.halfExtent;
        if (half.y<.71f || std::max(half.x,half.z)>2.6f) continue;
        screens[{cell(item.position.x),cell(item.position.z)}].push_back(
            {item.position,std::hypot(half.x,half.z),half.y});
    }
    const auto visible=[&](V3 foot,V3 normal,V3 right,V3 driver) {
        const auto d=driver-foot;
        const float reach=rf::dot(d,normal);
        if (reach<5.f) return false;
        const float side=rf::dot(d,right);
        for (int x=cell(foot.x)-1;x<=cell(foot.x)+1;++x)
            for (int z=cell(foot.z)-1;z<=cell(foot.z)+1;++z) {
                const auto group=screens.find({x,z});
                if (group==screens.end()) continue;
                for (const auto& hazard:group->second) {
                    const auto delta=hazard.position-foot;
                    const float t=rf::dot(delta,normal)/reach;
                    if (t<=0.f || t>=1.f) continue;
                    if (std::abs(rf::dot(delta,right)-t*side)>hazard.radius+width*.50f*(1.f-t)+.18f) continue;
                    if (delta.y+hazard.halfHeight<rf::mix(2.40f,d.y+1.23f,t) ||
                        delta.y-hazard.halfHeight>rf::mix(4.20f,d.y+2.10f,t)) continue;
                    return false;
                }
            }
        return true;
    };
    struct Direction {
        float rank;
        unsigned branch;
        std::string_view name;
        bool service{};
        unsigned entrance=~0u;
        bool tourist{};
    };
    for (unsigned junction=0;junction<junctions.size();++junction) {
        const auto& node=junctions[junction];
        const bool interchange=std::ranges::any_of(node.streets,[&](unsigned street) {
            return !entranceLabels[street].empty() && roads[street].junctions[0]==junction;
        });
        if (node.streets.size()<(interchange?2u:3u)) continue;
        const bool suburban=std::ranges::any_of(node.streets,[&](unsigned street) { return roads[street].outskirts; });
        const bool nearbyService=std::ranges::any_of(destinations,[&](const Destination& place) {
            return place.service && place.travel[junction]<=26.f;
        });
        for (const auto street:node.streets) {
            const auto& approach=roads[street];
            const bool avenue=approach.kind==StreetKind::Avenue;
            const bool forward=approach.junctions[1]==junction;
            const auto& entrance=entranceDirections[street][forward];
            const float guideRange=avenue || approach.kind==StreetKind::Bridge?1600.f:1000.f;
            const bool nearbyEntrance=entrance && entrance->distance<=guideRange;
            if ((approach.travelDirection() && forward!=(approach.travelDirection()>0)) ||
                approach.rampDirection || approach.kind==StreetKind::Drag ||
                (!avenue && !interchange && !suburban && !nearbyService && !(nearbyEntrance && approach.length>=90.f))) continue;
            const auto from=approach.junctions[forward?0u:1u];
            const float available=approach.length-junctions[from].radius-13.f;
            if (available-node.radius<(nearbyEntrance?26.f:33.f)) continue;
            std::vector<Direction> options;
            if (nearbyEntrance)
                options.push_back({-1.f,entrance->branch,entranceLabels[entrance->entrance],false,entrance->entrance});
            if (interchange) for (const auto branch:node.streets) {
                if (!entranceLabels[branch].empty() && roads[branch].junctions[0]==junction)
                    options.push_back({0.f,branch,entranceLabels[branch],false,branch});
            }
            for (const auto& place:destinations) {
                const float journey=place.travel[junction];
                if (journey<1.6f || journey>(place.service?32.f:suburban?142.f:105.f)) continue;
                for (const auto branch:node.streets) {
                    const auto& road=roads[branch];
                    if (branch==street || road.rampDirection || road.kind==StreetKind::Drag ||
                        (road.travelDirection() && (road.junctions[0]==junction)!=(road.travelDirection()>0))) continue;
                    const bool departs=road.junctions[0]==junction;
                    const auto other=road.junctions[departs?1u:0u];
                    float travel=road.length/guideSpeed(road.kind)+place.travel[other];
                    if (branch==place.road.street)
                        travel=(departs?place.road.along:road.length-place.road.along)/guideSpeed(road.kind);
                    if (travel>journey+.015f) continue;
                    options.push_back({journey,branch,place.name,place.service,~0u,place.tourist});
                }
            }
            if (suburban || nearbyService) for (const auto branch:node.streets) {
                const auto& road=roads[branch];
                if (branch==street || road.rampDirection || road.kind==StreetKind::Drag || road.name.empty() ||
                    (road.travelDirection() && (road.junctions[0]==junction)!=(road.travelDirection()>0))) continue;
                if (road.name==approach.name && road.kind!=StreetKind::Avenue) continue;
                options.push_back({200.f-road.length*.035f,branch,road.name});
            }
            if (options.empty()) continue;
            std::ranges::stable_sort(options,{},&Direction::rank);
            const auto other=std::find_if(options.begin()+1,options.end(),[&](const Direction& direction) {
                return direction.branch!=options.front().branch && direction.name!=options.front().name;
            });
            if (other==options.end() && !interchange && !suburban && !options.front().service && !nearbyEntrance) continue;
            const std::array selected{options.front(),other==options.end()?options.front():*other};
            const unsigned directions=other==options.end()?1u:2u;
            const float preferred=node.radius+guideSpeed(approach.kind)*4.7f;
            const float lead=std::clamp(preferred,node.radius+26.f,available);
            const float side=forward?1.f:-1.f;
            const auto entering=approach.heading(forward?approach.length:0.f,forward);
            for (const float adjustment:{0.f,-9.f,9.f,-19.f,19.f,-28.f,-37.f}) {
                const float advance=lead+adjustment;
                if (advance<node.radius+24.f || advance>available) continue;
                const float station=forward?approach.length-advance:advance;
                const auto normal=approach.heading(station,forward)*-1.f;
                const auto right=rf::cross(V3{0,1,0},normal);
                const float verge=approach.vergeWidth(station,side);
                const auto eye=[&](float range) {
                    const auto s=std::clamp(station-side*range,0.f,approach.length);
                    return approach.at(s,approach.laneCenter(forward,approach.lanesPerDirection()-1u));
                };
                bool installed=false;
                for (const float setback:{.45f,1.30f,2.50f,3.65f}) {
                    auto foot=approach.at(station,side*(approach.halfWidth+std::max(3.1f,verge+setback)));
                    if (std::ranges::any_of(art.art.advanceSigns,[&](const AdvanceDirectionSign& sign) {
                        return rf::flatDistance(sign.position,foot)<
                            (interchange?25.f:nearbyEntrance?46.f:suburban||nearbyService?44.f:58.f);
                    })) continue;
                    const auto clear=[&](float x) {
                        const auto point=foot+right*x;
                        return !city.highway().reserves(point,.65f) && streetFixtureFits(art,city,point,.38f);
                    };
                    if (nearbyEntrance && (!visible(foot,normal,right,eye(14.f)) ||
                        !visible(foot,normal,right,eye(26.f)))) continue;
                    if (!clear(-width*.54f) || !clear(0.f) || !clear(width*.54f)) continue;
                    foot.y=city.elevation(foot.x,foot.z);
                    const V3 up{0,1,0};
                    const float height=(directions==2u?1.40f:1.04f)+(nearbyEntrance?.36f:0.f);
                    const auto center=foot+up*(2.45f+height*.50f);
                    const auto edge=right*(width*.50f);
                    const auto support=[&](float x) {
                        auto p=foot+right*x-normal*.13f;
                        p.y=city.elevation(p.x,p.z);
                        return p;
                    };
                    const auto leftPost=support(-.94f),rightPost=support(.94f);
                    const float top=center.y+height*.33f;
                    if (!art.spanFits(center-edge,center+edge,height*.52f) ||
                        !art.fixtureFits(leftPost,.15f,top-leftPost.y) ||
                        !art.fixtureFits(rightPost,.15f,top-rightPost.y)) continue;
                    art.reserveSpan(center-edge,center+edge,height*.52f);
                    for (auto p:{leftPost,rightPost}) art.reserveFixture(p,.15f,top-p.y);
                    art.flush();
                    float bottom=foot.y;
                    for (const auto post:{leftPost,rightPost}) {
                        bottom=std::min(bottom,post.y);
                        signPost(art,post,top-post.y,false);
                    }
                    const auto panel=roadPanel(art,center,normal,width,height,SignWhite,SignBlack);
                    const auto driverRight=rf::cross(V3{0,1,0},entering*-1.f);
                    bool advertisesService=false;
                    for (unsigned i=0;i<directions;++i) {
                        const auto& [rank,branch,name,service,entry,tourist]=selected[i];
                        const auto& route=roads[branch];
                        const bool leavesForward=route.junctions[0]==junction;
                        const auto leaving=route.heading(leavesForward?0.f:route.length,leavesForward);
                        const float turn=rf::dot(leaving,driverRight);
                        const float alignment=rf::dot(leaving,entering);
                        const bool bends=std::abs(turn)>.29f || alignment<-.4f;
                        const auto arrow=bends?rf::normalized(right*std::copysign(1.f,turn)+up*(alignment>.60f?.82f:0.f)):up;
                        const float y=(directions==2u?.36f:.19f)-float(i)*.45f;
                        const bool colored=entry!=~0u || service || tourist;
                        const Finish ink=colored?SignWhite:SignBlack;
                        if (colored) signRectangle(art,panel,tourist?TouristBrown:RouteBlue,0.f,y,width-.26f,.39f);
                        signText(art,panel,name,-.30f,y,
                            std::min(.225f,7.f*2.08f/(6.f*float(name.size()))),ink);
                        signArrow(art,panel,1.14f,y,arrow,.30f,ink);
                        advertisesService|=service;
                    }
                    const auto distance=metricSignDistance(advance);
                    if (nearbyEntrance) {
                        const auto remaining=metricSignDistance(advance+entrance->distance);
                        signRectangle(art,panel,RouteBlue,0.f,-height*.343f,width-.25f,.365f);
                        signText(art,panel,"MOTORWAY  "+remaining,0.f,-height*.343f,.185f,SignWhite);
                    } else signText(art,panel,distance,0.f,-height*.35f,.129f,SignBlack);
                    art.art.advanceSigns.push_back({foot,normal,advance,street,junction,
                        {selected[0].branch,selected[1].branch},directions,advertisesService,selected[0].entrance});
                    ++art.art.streetSigns;
                    const float supportHeight=center.y+height*.50f-bottom;
                    const float yaw=std::atan2(normal.x,normal.z);
                    art.flushRoadside(art.roadsideProp(V3{foot.x,bottom+supportHeight*.50f,foot.z}-normal*.13f,
                        {2.01f,supportHeight,.18f},yaw,RoadsideKind::Sign));
                    installed=true;
                    break;
                }
                if (installed) break;
            }
        }
    }
}

} // namespace relay::scenery
