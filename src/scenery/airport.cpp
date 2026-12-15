#include "airport_art.hpp"
#include "airport/air_traffic.hpp"
#include "highway_panel.hpp"
#include "roads.hpp"

namespace relay::scenery {
namespace airfield {

void surface(Art& a,Finish finish,airport::Rectangle area,float y,Color color) {
    auto corners=area.corners();
    for (auto& vertex:corners) vertex.y=y;
    a.bucket[finish].smoothQuad(surfaceVertex(corners[0],color),surfaceVertex(corners[1],color),
        surfaceVertex(corners[2],color),surfaceVertex(corners[3],color));
}

void stripe(Art& a,float x,float z,float w,float d,Color color,float y) {
    surface(a,RoadPaint,{x-w*.5f,z-d*.5f,x+w*.5f,z+d*.5f},y,color);
}

void boxWithCollision(Art& a,Finish finish,V3 center,V3 size,Color color) {
    a.cube(finish,center,size,color);
    a.obstacle(center,size);
}

void sign(Art& a,std::string_view text,V3 center,float width,float height,float textSize,bool facingSouth) {
    const float side=facingSouth?-1.f:1.f;
    a.rounded(AnodizedTrim,center,{width,height,.16f},blue);
    a.cube(RouteBlue,center+north*(side*.081f),{width-.16f,height-.16f,.028f});
    lettering(a,NeutralDiffuser,text,center+north*(side*.103f),east*side,up,textSize,white);
}

void downlight(Art& a,V3 position,float span,float lumens,float reach,float kelvin) {
    a.cube(AnodizedTrim,position+up*.06f,{span+.10f,.12f,.29f},dark);
    a.cube(NeutralDiffuser,position,{span,.032f,.18f},white);
    auto light=stripLight(position-up*.032f,up*-1.f,east*std::min(4.f,span*.45f),.14f,
        lumens,reach,.43f,1.08f,gfx::lightColorTemperature(kelvin));
    light.stableDirectLighting=true;
    a.art.lights.push_back(light);
    a.art.airportFixtureLights.push_back(static_cast<unsigned>(a.art.lights.size()-1));
}

} // namespace airfield
namespace {

using namespace airfield;

void perimeter(Art& a,V3 start,V3 end,bool interior=false) {
    constexpr float height=3.12f;
    const auto along=rf::normalized(end-start);
    const auto across=rf::cross(up,along);
    const float length=rf::flatDistance(start,end);
    const unsigned panels=std::max(1u,static_cast<unsigned>(std::ceil(length/7.7f)));
    const float span=length/float(panels);
    const float yaw=std::atan2(along.x,along.z);
    const auto sheet=[&](V3 p,V3 q,float bottom,float top,V3 lean={}) {
        const float u=span/.26f,v=(top-bottom)/.26f;
        const auto vertex=[](V3 pos,float s,float t) { return gfx::Vertex{pos,{},steel,s,t}; };
        a.bucket[Fence].smoothQuad(vertex(p+up*bottom,0,0),vertex(q+up*bottom,u,0),
            vertex(q+up*top+lean,u,v),vertex(p+up*top+lean,0,v));
    };
    for (unsigned i=0;i<panels;++i) {
        const auto p=start+along*(float(i)*span),q=i+1u==panels?end:start+along*(float(i+1u)*span);
        a.cube(BoardConcrete,(p+q)*.5f+up*.175f,{.43f,.35f,span},concrete,yaw);
        a.beam(Galvanized,p,p+up*height,.11f,.11f,steel);
        a.beam(Galvanized,p+up*height,p+up*(height+.46f)+across*.42f,.072f,.072f,steel);
        sheet(p,q,.31f,height);
        a.beam(Galvanized,p+up*height,q+up*height,.055f,.057f,steel);
        a.beam(Galvanized,p+up*.34f,q+up*.34f,.048f,.051f,steel);
        for (const float angle:{.36f,.69f,1.f}) {
            const auto offset=up*(height+.46f*angle)+across*(.42f*angle);
            a.beam(Galvanized,p+offset,q+offset,.025f,.025f,steel);
        }
        if (i%12u==5u) {
            const auto signCenter=p+up*1.93f+along*.48f-across*.045f;
            a.cube(SignYellow,signCenter,{.08f,.48f,.82f},yellow,yaw);
            lettering(a,SignBlack,interior?"RESTRICTED":"AIRFIELD",signCenter-across*.049f,along,up,.035f);
        }
        if ((i+1u)%7u==0u || i+1u==panels) {
            const unsigned last=i-(i%7u);
            const auto from=start+along*(float(last)*span);
            a.obstacle((from+q)*.5f+up*1.55f,{.38f,3.10f,rf::flatDistance(from,q)},yaw);
            a.flush();
        }
    }
    a.beam(Galvanized,end,end+up*height,.11f,.11f,steel);
    a.flush();
}

void checkpointBooth(Art& a,float x,float z,bool reception) {
    const auto foot=point(x,z);
    boxWithCollision(a,BoardConcrete,foot+up*.54f,{3.4f,1.08f,5.2f},concrete);
    a.cube(InteriorWarm,foot+up*1.88f,{1.9f,1.36f,3.6f},warm);
    a.cube(DisplayGlass,foot+up*1.94f,{3.20f,1.47f,4.95f});
    for (float dx:{-1.6f,1.6f}) for (float dz:{-2.45f,2.45f})
        a.cube(AnodizedTrim,foot+V3{dx,1.9f,dz},{.12f,1.79f,.12f},dark);
    boxWithCollision(a,StandingSeamRoof,foot+up*2.88f,{3.76f,.27f,5.57f},steel);
    sign(a,reception?"SECURITY":"CHECKPOINT",foot+V3{0,2.55f,-2.62f},3.30f,.50f,.054f);
    downlight(a,foot+V3{0,2.72f,-2.72f},2.1f,620.f,8.f,3450.f);
}

void checkpoint(Art& a) {
    const auto control=airport::controlRoadZ;
    const float x=1170.5f;
    checkpointBooth(a,x,control-10.4f,true);
    checkpointBooth(a,x,control+10.4f,false);
    boxWithCollision(a,BoardConcrete,point(x,control,.21f),{19.f,.42f,1.15f});
    for (const float side:{-1.f,1.f}) {
        const auto foot=point(x,control+12.3f*side);
        boxWithCollision(a,BoardConcrete,foot+up*.5f,{1.35f,1.0f,1.6f},concrete);
        a.cube(BridgeSteel,foot+up*3.13f,{.59f,5.9f,.62f},steel);
        a.beam(Galvanized,foot+V3{-2.8f,5.38f,0},foot+V3{2.8f,5.38f,0},.20f,.22f,steel);
    }
    a.cube(StandingSeamRoof,point(x,control,5.82f),{8.8f,.42f,26.8f},steel);
    a.cube(AnodizedTrim,point(x-4.48f,control,5.38f),{.21f,1.02f,26.8f},dark);
    a.cube(InteriorCool,point(x-4.60f,control,5.38f),{.045f,.81f,26.45f},blue);
    lettering(a,NeutralDiffuser,"GLASSPORT INTERNATIONAL",point(x-4.65f,control,5.36f),north,up,.103f,white);
    for (float side:{-1.f,1.f}) {
        a.cube(NeutralDiffuser,point(x-4.63f,control+12.96f*side,5.37f),{.052f,.68f,.13f},white);
        downlight(a,point(x-3.85f,control+side*4.32f,5.45f),3.7f,1490.f,20.f,3890.f);
    }
    for (const float side:{-1.f,1.f}) {
        downlight(a,point(x,control+side*4.25f,5.53f),5.7f,1380.f,16.f,3950.f);
        lettering(a,SignWhite,"15",point(x-21.f*side,control+side*3.24f,.105f),
            north*side,east*side,.36f);
    }
    const auto barriers=airport::localEntryBarriers();
    for (const auto& gate:std::span(barriers).first(2)) {
        a.rounded(Vermilion,gate.hinge-up*.41f,{.52f,1.30f,.59f},yellow);
        a.cube(AnodizedTrim,gate.hinge-up*.10f-gate.approach*.24f,{.11f,.30f,.29f},dark);
        a.obstacle(gate.hinge-up*.42f,{.53f,1.25f,.59f});
        stripe(a,gate.hinge.x-gate.approach.x*2.f,control+gate.arm.z*3.95f,.38f,5.65f,white,airport::grade+.095f);
    }

    MeshBuilder boom;
    for (unsigned section=0;section<9;++section)
        boom.box(a.box,{0,0,(float(section)+.5f)/9.f-.5f},{1,1,1.f/9.f},
            section%2u?Color{.81f,.075f,.036f,1}:white);
    a.art.airportBoom=a.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(boom.vertices); });
    a.art.preparedMeshes.push_back(a.art.airportBoom);
    a.flush(SceneryLayer::Buildings);
}

void southCheckpoint(Art& a) {
    constexpr float x=airport::southGateX,z=2283.5f;
    checkpointBooth(a,x-10.7f,z,false);
    checkpointBooth(a,x+10.7f,z,true);
    boxWithCollision(a,BoardConcrete,point(x,z,.24f),{1.15f,.48f,20.2f},concrete);
    for (const float side:{-1.f,1.f}) {
        const auto foot=point(x+side*12.5f,z);
        boxWithCollision(a,BoardConcrete,foot+up*.5f,{1.50f,1.0f,1.60f},concrete);
        a.cube(BridgeSteel,foot+up*2.9f,{.59f,5.75f,.63f},steel);
        downlight(a,point(x+side*4.3f,z-2.0f,5.48f),3.7f,1490.f,20.f,3890.f);
    }
    a.cube(StandingSeamRoof,point(x,z,5.81f),{27.3f,.42f,8.75f},steel);
    sign(a,"AIRPORT  /  FREIGHT CLEARANCE ONLY",point(x,z-4.45f,5.32f),26.4f,1.01f,.103f);
    sign(a,"M40 RING ROAD  /  M3 PARKWAY",point(x,z+4.45f,5.32f),25.1f,1.01f,.111f,false);
    const auto barriers=airport::localEntryBarriers();
    for (const auto& gate:std::span(barriers).last(2)) {
        a.rounded(Vermilion,gate.hinge-up*.41f,{.53f,1.31f,.59f},yellow);
        a.obstacle(gate.hinge-up*.40f,{.54f,1.30f,.59f});
        stripe(a,x+gate.arm.x*3.93f,gate.hinge.z-gate.approach.z*2.5f,5.64f,.35f,white,airport::grade+.098f);
    }
    a.flush(SceneryLayer::Buildings);
}

void parkwayFurniture(Art& a,const CityLayout& city) {
    for (const auto& road:city.streets()) {
        if (!road.airportExpress) continue;
        const auto at=[&](float station,float offset,float lift) {
            auto p=road.at(station,offset);
            p.y=city.streetElevation(road,station,offset)+lift;
            return p;
        };
        const auto merges=[&](unsigned end) {
            const auto& roads=city.junctions()[road.junctions[end]].streets;
            return roads.size()==2u && std::ranges::all_of(roads,[&](unsigned street) {
                return city.streets()[street].airportExpress;
            });
        };
        const float start=merges(0u)?0.f:25.f,finish=road.length-(merges(1u)?0.f:25.f);
        for (float station=start;station<finish;station+=12.f) {
            const float last=std::min(station+12.f,finish);
            const auto p=at(station,0,.40f),q=at(last,0,.40f);
            const auto delta=q-p;
            const float yaw=std::atan2(delta.x,delta.z),length=rf::length(delta);
            a.beam(BoardConcrete,p,q,.33f,.80f,concrete);
            a.obstacle((p+q)*.5f,{.33f,.80f,length},yaw,-std::asin(delta.y/length));
            if (static_cast<unsigned>((station-start)/12.f)%7u==0u) a.flush();
        }
        if (road.start.x<1400.f) {
            const float station=road.length*.45f;
            const auto left=at(station,-road.halfWidth-1.6f,0),right=at(station,road.halfWidth+1.6f,0);
            for (const auto p:{left,right}) {
                boxWithCollision(a,BoardConcrete,p+up*.38f,{.78f,.76f,.85f},concrete);
                a.cube(BridgeSteel,p+up*3.15f,{.41f,6.3f,.48f},steel);
            }
            const auto p=left+up*6.28f,q=right+up*6.28f,middle=(p+q)*.5f;
            a.beam(Galvanized,p,q,.37f,.55f,steel);
            const auto lateral=road.lateral(station),normal=road.heading(station,true)*-1.f;
            const auto display=middle+lateral*6.05f+up*.033f+normal*.42f;
            HighwayPanel panel(a,display,normal,11.1f,1.25f);
            panel.motorway(-4.52f,0.f,.67f);
            panel.text("M3  AIRPORT PARKWAY",-.52f,.22f,.33f);
            panel.text("PUBLIC PERIMETER ROAD",-.49f,-.27f,.26f);
            panel.arrow(4.21f,-.02f,up,.79f);
            panel.publish();
            lightHighwaySign(a,panel.face(),true,~0u,.76f);
        }
        a.flush();
    }
}

void esplanade(Art& a) {
    constexpr airport::Rectangle plaza{1880,2575,2108,2641};
    surface(a,CityWalk,plaza,airport::grade+.103f,concrete);
    for (float z:{2580.f,2637.f})
        surface(a,PromenadeSetts,{1881,z-1.35f,2107,z+1.35f},airport::grade+.111f,steel);
    for (float x=1894.f;x<2107.f;x+=28.f) {
        for (float z:{2587.f,2629.f}) {
            a.rounded(BoardConcrete,point(x,z,.46f),{7.3f,.81f,2.4f},concrete);
            a.cube(MeadowGrass,point(x,z,.876f),{7.06f,.08f,2.21f});
            a.rounded(HedgeLeaves,point(x,z,1.05f),{6.55f,.52f,1.81f});
            a.rounded(Timber,point(x,z+3.1f,.53f),{4.6f,.13f,.61f},steel);
            a.beam(AnodizedTrim,point(x-1.89f,z+3.1f),point(x-1.89f,z+3.1f,.54f),.14f,.15f);
            a.beam(AnodizedTrim,point(x+1.89f,z+3.1f),point(x+1.89f,z+3.1f,.54f),.14f,.15f);
        }
        a.cube(BridgeSteel,point(x,2609.f,2.6f),{.13f,5.2f,.19f},steel);
        downlight(a,point(x,2609.f,5.2f),2.65f,1050.f,14.f,3730.f);
    }
    a.cube(StandingSeamRoof,point(1994.f,2609.f,5.62f),{224.f,.26f,6.7f},steel);
    sign(a,"GLASSPORT  /  CENTRAL WALK",point(1994.f,2605.51f,5.44f),18.6f,.69f,.124f);
    a.flush(SceneryLayer::Buildings);
}

void forecourt(Art& a) {
    for (const auto& hall:{airport::terminalA,airport::terminalB}) {
        const float z0=airport::arrival.z+8.9f;
        surface(a,CityWalk,{hall.west,z0,hall.east,hall.south},airport::grade+.122f,concrete);
        const float center=hall.center().x;
        for (int i=-4;i<=4;++i) {
            const float x=center+float(i)*hall.width()/10.f;
            const auto p=point(x,z0+4.f,.13f);
            a.cube(GuideBoard,p+up*.45f,{1.32f,.9f,.85f},steel);
            a.cube(MeadowGrass,p+up*.92f,{1.23f,.13f,.80f});
            a.rounded(AnodizedTrim,p+up*.46f-north*1.7f,{.40f,.92f,.40f},dark);
            a.obstacle(p+up*.46f,{.40f,.92f,.40f});
        }
        a.flush(SceneryLayer::Buildings);
    }
}

void airportWayfinding(Art& a,const CityLayout& city) {
    using Access=CityStreet::AirportAccess;
    for (const auto& road:city.streets()) {
        if (!road.airportAccess || road.rampDirection || road.length<90.f) continue;
        const bool restricted=road.access==Access::Freight &&
            airport::contains(road.at(road.length),-2.f) && !airport::contains(road.start);
        const bool around=road.access==Access::Public && !road.airportExpress;
        if (!restricted && !around) continue;
        for (const bool forward:{true,false}) {
            if (restricted && !forward) continue;
            const float distance=std::min(restricted?17.f:44.f,road.length*.24f);
            const float station=forward?distance:road.length-distance;
            const auto travel=road.heading(station,forward);
            auto foot=road.at(station,(forward?1.f:-1.f)*(road.halfWidth+2.25f));
            foot.y=city.elevation(foot.x,foot.z);
            if (city.roadClearance(foot)<1.1f || !clearAboveRoad(city.highway(),foot,3.8f)) continue;
            const auto normal=travel*-1.f;
            const auto owner=a.roadsideProp(foot+up*1.52f,{.23f,3.04f,.23f},
                std::atan2(normal.x,normal.z),RoadsideKind::Sign);
            signPost(a,foot,2.77f,false);
            HighwayPanel panel(a,foot+up*2.83f,normal,restricted?2.45f:2.86f,.91f,
                restricted?SignWhite:RouteBlue,restricted?Vermilion:SignWhite);
            if (restricted) {
                panel.text("DELIVERIES ONLY",0.f,.19f,.17f,SignBlack);
                panel.text("NO PUBLIC VEHICLE ACCESS",0.f,-.164f,.115f,SignBlack);
            } else {
                panel.text("AIRPORT PERIMETER",-.07f,.17f,.19f);
                panel.text("M3   /   CITY",-.27f,-.18f,.15f);
                panel.arrow(.94f,-.14f,up,.32f);
            }
            panel.publish(owner);
            lightHighwaySign(a,panel.face(),false,owner,.78f);
        }
    }
}

void landscapeAirportVerge(Art& a,const CityLayout& city) {
    const auto local=airport::boundary;
    const std::array edges{
        std::pair{V3{local.west,0,local.south},V3{local.east,0,local.south}},
        std::pair{V3{local.east,0,local.south},V3{local.east,0,local.north}},
        std::pair{V3{local.east,0,local.north},V3{local.west,0,local.north}},
        std::pair{V3{local.west,0,local.north},V3{local.west,0,local.south}}
    };
    for (const auto& [start,end]:edges) {
        const auto axis=rf::normalized(end-start);
        const auto outward=rf::cross(up,axis);
        for (float distance=25.f;distance<rf::flatDistance(start,end)-22.f;distance+=24.f) {
            const float offset=23.f+6.f*std::sin(distance*.043f);
            auto point=airport::toWorld(start+axis*distance+outward*offset);
            if (airport::contains(point,8.f) || city.roadClearance(point)<6.5f ||
                city.occupiesService(point,2.5f) || city.waterAt(point.x,point.z)) continue;
            point.y=city.elevation(point.x,point.z);
            const float scale=.82f+.24f*std::cos(distance*.072f);
            a.rounded(HedgeLeaves,point+up*(.53f*scale),{3.6f*scale,1.34f*scale,5.8f*scale},
                {.62f,.72f,.53f,1},std::atan2(axis.x,axis.z)+airport::orientation);
        }
    }
    a.flush();
}

} // namespace

void buildAirport(Art& a,const CityLayout& city) {
    const auto interior=[&](Finish slot,Finish base,Color bounce) {
        a.finish[slot]=a.finish[base];
        a.finish[slot].emissive=bounce;
        a.finish[slot].castShadow=false;
    };
    interior(AirportTerrazzo,CityWalk,{.027f,.023f,.019f,1});
    interior(AirportWarmPanel,InteriorPlaster,{.18f,.128f,.075f,1});
    interior(AirportCoolPanel,InteriorAcoustic,{.085f,.126f,.151f,1});
    interior(AirportCeiling,InteriorAcoustic,{.084f,.064f,.045f,1});
    a.flush();
    a.finishClusters();
    const auto firstBatch=a.art.batches.size(),firstObstacle=a.art.obstacles.size();
    const auto firstLight=a.art.lights.size(),firstBay=a.art.parkingBays.size();
    const auto firstRunwayLight=a.art.airportLamps.size();
    const auto firstBuilding=a.art.mapBuildings.size();
    constexpr auto site=airport::boundary;
    constexpr float entry=airport::controlRoadZ;
    constexpr float airside=airport::airsideFenceZ;
    perimeter(a,point(site.west,site.south),point(airport::southGateX-9.2f,site.south));
    perimeter(a,point(airport::southGateX+9.2f,site.south),point(site.east,site.south));
    perimeter(a,point(site.east,site.south),point(site.east,site.north));
    perimeter(a,point(site.east,site.north),point(site.west,site.north));
    perimeter(a,point(site.west,site.north),point(site.west,entry+9.2f));
    perimeter(a,point(site.west,entry-9.2f),point(site.west,site.south));
    float previous=site.west;
    for (const auto& stand:airport::stands) {
        const auto& pier=stand.pier;
        perimeter(a,point(previous,airside),point(pier.west,airside),true);
        previous=pier.east;
    }
    perimeter(a,point(previous,airside),point(airport::cargoHall.west,airside),true);
    perimeter(a,point(airport::cargoHall.east,airside),point(site.east,airside),true);
    checkpoint(a);
    southCheckpoint(a);
    forecourt(a);
    esplanade(a);
    airportRunways(a);
    airportTerminals(a);
    airportAircraft(a);
    airportParking(a);
    a.flush();
    a.finishClusters();
    const auto frame=airport::worldFrame();
    for (auto& batch:std::span(a.art.batches).subspan(firstBatch)) {
        batch.model=frame*batch.model.value_or(Mat4::identity());
        batch.center=airport::toWorld(batch.center);
        const auto size=batch.halfExtent;
        batch.halfExtent={.8660254f*size.x+.50f*size.z,size.y,.50f*size.x+.8660254f*size.z};
    }
    for (auto& obstacle:std::span(a.art.obstacles).subspan(firstObstacle)) {
        obstacle.position=airport::toWorld(obstacle.position);
        obstacle.yaw+=airport::orientation;
    }
    for (auto& lamp:std::span(a.art.lights).subspan(firstLight)) {
        lamp.position=airport::toWorld(lamp.position);
        lamp.direction=airport::worldDirection(lamp.direction);
        lamp.sourceSpan=airport::worldDirection(lamp.sourceSpan);
        lamp.sourceCrossSpan=airport::worldDirection(lamp.sourceCrossSpan);
    }
    for (auto& lamp:std::span(a.art.airportLamps).subspan(firstRunwayLight))
        lamp.position=airport::toWorld(lamp.position);
    for (auto& bay:std::span(a.art.parkingBays).subspan(firstBay)) {
        bay.position=airport::toWorld(bay.position);
        bay.forward=airport::worldDirection(bay.forward);
    }
    for (auto& building:std::span(a.art.mapBuildings).subspan(firstBuilding)) {
        building.center=airport::toWorld(building.center);
        building.front=airport::worldDirection(building.front);
        building.right=airport::worldDirection(building.right);
        if (auto& access=building.streetAccess) {
            access->door=airport::toWorld(access->door);
            const auto entrance=city.nearestRoad(access->door);
            const auto& road=city.streets()[entrance.street];
            const auto approach=road.project(access->door);
            const float verge=std::max(0.f,road.vergeWidth(entrance.along,approach.offset)-.22f);
            access->sidewalk=road.at(entrance.along,std::copysign(road.halfWidth+verge,approach.offset));
            access->sidewalk.y=a.pavingGrid.elevation(city,access->sidewalk)+.022f;
            building.sourceStreet=entrance.street;
        }
    }
    parkwayFurniture(a,city);
    airportWayfinding(a,city);
    landscapeAirportVerge(a,city);
    a.finishClusters();
}

} // namespace relay::scenery
