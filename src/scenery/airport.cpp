#include "city/parkway.hpp"
#include "airport_art.hpp"
#include "airport/air_traffic.hpp"
#include "mesh_lettering.hpp"
#include "roads.hpp"
#include "signs.hpp"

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
    signTray(a,center+north*(side*.025f),north*side,width-.04f,height-.04f);
    a.cube(RouteBlue,center+north*(side*.081f),{width-.16f,height-.16f,.028f});
    // Lit returns along the upper edge stay outside the lettering.
    if (width>2.f && height>.50f) {
        const auto cap=center+north*(side*.103f)+up*(height*.5f-.063f);
        a.cube(width>8.f?NeonMint:NeonHoney,cap,{width-.19f,.043f,.041f},white);
    }
    const float labelWidth=relay::art::signWidth(text);
    if (labelWidth>0.f) {
        const float size=std::min({textSize,(width-.20f)/labelWidth,(height-.18f)/8.6f});
        if (size>0.f) lettering(a,NeutralDiffuser,text,center+north*(side*.103f),east*side,up,size,white);
    }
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

void scenicSpot(Art& a,V3 position,V3 target,float lumens,float reach,float kelvin) {
    const auto direction=rf::normalized(target-position);
    const auto lens=position+direction*.24f;
    a.beam(AnodizedTrim,position,lens,.36f,.25f,dark);
    a.beam(NeutralDiffuser,lens,lens+direction*.022f,.26f,.17f,white);
    auto light=gfx::spotLightLumens(lens+direction*.038f,direction,lumens,reach,.28f,.61f,
        gfx::lightColorTemperature(kelvin));
    light.sourceRadiusMetres=.14f;
    light.contactShadowReach=0.f;
    light.fogScattering=0.f;
    light.stableDirectLighting=true;
    a.art.airportSpots.push_back(light);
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
            const std::string_view label=interior?"RESTRICTED":"AIRFIELD";
            lettering(a,SignBlack,label,signCenter-across*.049f,along,up,.70f/relay::art::signWidth(label));
        }
        if ((i+1u)%7u==0u || i+1u==panels) {
            const unsigned last=i-(i%7u);
            const auto from=start+along*(float(last)*span);
            a.obstacle((from+q)*.5f+up*1.55f,{.38f,3.10f,rf::flatDistance(from,q)},yaw);
            a.flush(SceneryLayer::Infrastructure);
        }
    }
    a.beam(Galvanized,end,end+up*height,.11f,.11f,steel);
    boxWithCollision(a,BoardConcrete,end+up*.175f,{.48f,.35f,.48f},concrete);
    a.flush(SceneryLayer::Infrastructure);
}

void checkpointBooth(Art& a,float x,float z,bool reception) {
    const auto foot=point(x,z);
    boxWithCollision(a,BoardConcrete,foot+up*.54f,{3.4f,1.08f,5.2f},concrete);
    a.cube(InteriorWarm,foot+up*1.88f,{1.9f,1.36f,3.6f},warm);
    a.cube(DisplayGlass,foot+up*1.94f,{3.20f,1.47f,4.95f});
    for (float dx:{-1.6f,1.6f}) for (float dz:{-2.45f,2.45f})
        a.cube(AnodizedTrim,foot+V3{dx,1.9f,dz},{.12f,1.79f,.12f},dark);
    // Service hatches on both long sides. The mullions and transfer trays
    // are tucked under the existing roof and clear the traffic lanes.
    for (float side:{-1.f,1.f}) {
        const auto sideAt=[&](float dx,float y,float dz) { return foot+V3{dx*side,y,dz}; };
        a.cube(PressedSteel,sideAt(1.619f,1.08f,0),{.17f,.15f,4.91f},steel);
        for (float dz:{-1.42f,0.f,1.42f})
            a.cube(AnodizedTrim,sideAt(1.624f,1.91f,dz),{.11f,1.62f,.078f},dark);
        a.cube(Galvanized,sideAt(1.706f,1.13f,-.71f),{.33f,.081f,1.43f},steel);
        a.cube(Rubber,sideAt(1.71f,1.182f,-.71f),{.23f,.043f,.62f},dark);
        a.cube(AnodizedTrim,sideAt(1.736f,1.58f,.92f),{.12f,.58f,.29f},dark);
        a.cube(InteriorCool,sideAt(1.814f,1.68f,.92f),{.055f,.17f,.22f},blue);
        a.cube(White,sideAt(1.715f,.78f,0),{.07f,.18f,5.02f},blue);
        a.cube(AnodizedTrim,foot+V3{side*.67f,1.88f,2.483f},{.085f,1.59f,.091f},dark);
        a.cube(AnodizedTrim,foot+V3{side*.67f,1.71f,-2.483f},{.085f,1.22f,.091f},dark);
    }
    a.cube(AnodizedTrim,foot+up*2.69f,{3.46f,.16f,5.15f},dark);
    a.cube(White,foot+up*3.025f,{3.79f,.075f,5.60f},reception?blue:yellow);
    a.cube(PressedSteel,foot+V3{.32f,3.32f,1.06f},{1.37f,.55f,1.39f},steel);
    for (int i=0;i<5;++i)
        a.cube(Charcoal,foot+V3{.32f,3.15f+float(i)*.08f,1.762f},{1.13f,.043f,.044f},dark);
    sign(a,reception?"SECURITY":"CHECKPOINT",foot+V3{0,2.55f,2.62f},3.30f,.50f,.054f,false);
    boxWithCollision(a,StandingSeamRoof,foot+up*2.88f,{3.76f,.27f,5.57f},steel);
    sign(a,reception?"SECURITY":"CHECKPOINT",foot+V3{0,2.55f,-2.62f},3.30f,.50f,.054f);
    downlight(a,foot+V3{0,2.72f,-2.72f},2.1f,620.f,8.f,3450.f);
}

// Housings and optics rotate with the approach, including the south pair.
// Keep the moving arm and hinge path independent of these static fittings.
void checkpointReader(Art& a,const airport::Barrier& gate) {
    const auto face=gate.approach*-1.f;
    const auto yaw=std::atan2(face.x,face.z);
    const auto front=gate.hinge+face*(std::abs(face.z)>.5f?.31f:.28f);
    a.cube(AnodizedTrim,front-up*.12f,{.38f,.76f,.092f},dark,yaw);
    a.cube(InteriorCool,front+face*.058f+up*.102f,{.28f,.142f,.047f},blue,yaw);
    for (float y:{-.09f,-.22f,-.35f})
        a.cube(Galvanized,front+face*.061f+up*y,{.28f,.045f,.055f},steel,yaw);
    a.cube(White,front-up*.66f,{.42f,.115f,.067f},white,yaw);
    a.cube(AnodizedTrim,front-up*.80f,{.42f,.154f,.067f},dark,yaw);
    // Camera looks back along the lane, outside the raised arm's sweep.
    const auto joint=gate.hinge+face*1.41f-gate.arm*.33f;
    a.cube(BridgeSteel,joint+up*.072f,{.139f,1.37f,.139f},steel,yaw);
    a.cube(AnodizedTrim,joint+up*.82f,{.34f,.31f,.53f},dark,yaw);
    a.cube(Glass,joint+up*.82f+face*.276f,{.21f,.18f,.053f},blue,yaw);
    a.cube(PressedSteel,joint+up*.99f+face*.079f,{.387f,.071f,.71f},white,yaw);
}

void checkpoint(Art& a) {
    const auto control=airport::controlRoadZ;
    const float x=airport::westGateX;
    constexpr float clear=airport::checkpointClearance;
    checkpointBooth(a,x,control-10.4f,true);
    checkpointBooth(a,x,control+10.4f,false);
    boxWithCollision(a,BoardConcrete,point(x,control,.21f),{19.f,.42f,1.15f});
    for (const float side:{-1.f,1.f}) {
        const auto foot=point(x,control+12.3f*side);
        boxWithCollision(a,BoardConcrete,foot+up*.5f,{1.35f,1.0f,1.6f},concrete);
        boxWithCollision(a,BridgeSteel,foot+up*((clear+.5f)*.5f),{.59f,clear-.5f,.62f},steel);
        a.beam(Galvanized,foot+V3{-2.8f,clear+.13f,0},foot+V3{2.8f,clear+.13f,0},.20f,.22f,steel);
    }
    coverRoof(a,point(x,control,clear+.72f),9.3f,26.8f);
    a.cube(StandingSeamRoof,point(x,control,clear+.49f),{9.3f,.46f,26.8f},steel);
    a.cube(AnodizedTrim,point(x-4.66f,control,clear+.53f),{.21f,1.04f,26.8f},dark);
    a.cube(InteriorCool,point(x-4.78f,control,clear+.53f),{.045f,.84f,26.45f},blue);
    lettering(a,NeutralDiffuser,"GLASSPORT INTERNATIONAL",point(x-4.82f,control,clear+.49f),north,up,.142f,white);
    for (float side:{-1.f,1.f}) {
        a.beam(BridgeSteel,point(x-4.42f,control+side*12.3f,clear+.07f),
            point(x+4.42f,control+side*12.3f,clear+.07f),.34f,.27f,steel);
        a.cube(NeutralDiffuser,point(x-4.82f,control+12.96f*side,clear+.53f),{.052f,.68f,.13f},white);
        downlight(a,point(x-3.85f,control+side*4.32f,clear+.03f),3.7f,1700.f,23.f,3890.f);
    }
    for (const float side:{-1.f,1.f}) {
        downlight(a,point(x,control+side*4.25f,clear+.05f),5.7f,1900.f,21.f,3950.f);
        lettering(a,SignWhite,"15",point(x-21.f*side,control+side*3.24f,.105f),
            north*side,east*side,.36f);
    }
    const auto barriers=airport::localEntryBarriers();
    for (const auto& gate:std::span(barriers).first(2)) {
        checkpointReader(a,gate);
        a.rounded(Vermilion,gate.hinge-up*.41f,{.52f,1.30f,.59f},yellow);
        a.cube(AnodizedTrim,gate.hinge-up*.10f-gate.approach*.24f,{.11f,.30f,.29f},dark);
        a.obstacle(gate.hinge-up*.42f,{.53f,1.25f,.59f});
        stripe(a,gate.hinge.x-gate.approach.x*2.f,control+gate.arm.z*3.95f,.38f,5.65f,white,airport::grade+.095f);
    }

    a.cube(AnodizedTrim,point(x+4.66f,control,clear+.53f),{.21f,1.04f,26.8f},dark);
    lettering(a,NeutralDiffuser,"PARKWAY   /   CITY",point(x+4.8f,control,clear+.53f),north*-1.f,up,.108f,white);
    MeshBuilder boom;
    for (unsigned section=0;section<9;++section)
        boom.box(a.box,{0,0,(float(section)+.5f)/9.f-.5f},{1,1,1.f/9.f},
            section%2u?Color{.81f,.075f,.036f,1}:white);
    a.art.airportBoom=a.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(boom.vertices); });
    a.art.preparedMeshes.push_back(a.art.airportBoom);
    a.flush(SceneryLayer::Buildings);
}

void southCheckpoint(Art& a) {
    constexpr float x=airport::southGateX,z=airport::southGateZ;
    constexpr float clear=airport::checkpointClearance;
    checkpointBooth(a,x-10.7f,z,false);
    checkpointBooth(a,x+10.7f,z,true);
    boxWithCollision(a,BoardConcrete,point(x,z,.24f),{1.15f,.48f,20.2f},concrete);
    for (const float side:{-1.f,1.f}) {
        const auto foot=point(x+side*12.5f,z);
        boxWithCollision(a,BoardConcrete,foot+up*.5f,{1.50f,1.0f,1.60f},concrete);
        boxWithCollision(a,BridgeSteel,foot+up*((clear+.5f)*.5f),{.59f,clear-.5f,.63f},steel);
        a.beam(BridgeSteel,foot+V3{0,clear+.13f,-4.45f},foot+V3{0,clear+.13f,4.45f},.33f,.27f,steel);
        downlight(a,point(x+side*4.3f,z-2.0f,clear+.04f),3.7f,1900.f,22.f,3890.f);
    }
    coverRoof(a,point(x,z,clear+.68f),27.3f,9.3f);
    a.cube(StandingSeamRoof,point(x,z,clear+.46f),{27.3f,.44f,9.3f},steel);
    sign(a,"SERVICE ACCESS  /  TERMINAL WALK",point(x,z-4.70f,clear+.56f),26.4f,1.01f,.121f);
    sign(a,"M40 RING ROAD  /  M3 PARKWAY",point(x,z+4.70f,clear+.56f),25.1f,1.01f,.121f,false);
    const auto barriers=airport::localEntryBarriers();
    for (const auto& gate:std::span(barriers).last(2)) {
        checkpointReader(a,gate);
        a.rounded(Vermilion,gate.hinge-up*.41f,{.53f,1.31f,.59f},yellow);
        a.obstacle(gate.hinge-up*.40f,{.54f,1.30f,.59f});
        stripe(a,x+gate.arm.x*3.93f,gate.hinge.z-gate.approach.z*2.5f,5.64f,.35f,white,airport::grade+.098f);
    }
    a.flush(SceneryLayer::Buildings);
}

void parkwayFurniture(Art& a,const CityLayout& city) {
    const auto& gap=city.airportMedianOpening();
    for (unsigned index=0;index<city.streets().size();++index) {
        const auto& road=city.streets()[index];
        if (!road.dividedParkway()) continue;
        const auto at=[&](float station,float offset,float lift) {
            auto p=road.at(station,offset);
            p.y=a.pavingGrid.elevation(city,p)+lift;
            return p;
        };
        const auto& from=city.junctions()[road.junctions[0]];
        const auto& to=city.junctions()[road.junctions[1]];
        const float start=airport::medianSetback(city,from);
        const float finish=road.length-airport::medianSetback(city,to);
        const auto section=[&](float station) {
            float taper=10.f;
            if (from.motorwayFork) taper=std::min(taper,station-start);
            if (to.motorwayFork) taper=std::min(taper,finish-station);
            const float width=rf::mix(.07f,.165f,smooth(taper/7.5f));
            const float height=rf::mix(.12f,.80f,smooth(taper/9.f));
            return std::array{at(station,-width,-.04f),at(station,-width,height),
                at(station,width,height),at(station,width,-.04f)};
        };
        const auto wall=[&](float begin,float end,bool firstCap,bool lastCap) {
            auto previous=section(begin);
            unsigned span=0;
            for (float station=begin;station<end;) {
                const float last=std::min(station+(road.curved()?2.45f:6.f),end);
                const auto next=section(last);
                const auto across=road.lateral((station+last)*.5f);
                const std::array normals{across*-1.f,up,across};
                for (unsigned side=0;side<3u;++side)
                    a.bucket[BoardConcrete].quad(previous[side],next[side],next[side+1u],previous[side+1u],
                        concrete,normals[side],(last-station)*.44f);
                if (station==begin && firstCap)
                    a.bucket[BoardConcrete].quad(previous[0],previous[1],previous[2],previous[3],
                        concrete,road.heading(begin,false));
                if (last==end && lastCap)
                    a.bucket[BoardConcrete].quad(next[3],next[2],next[1],next[0],concrete,road.heading(end,true));
                const float height=std::max(previous[1].y-previous[0].y,next[1].y-next[0].y);
                const auto p=at(station,0,height*.50f),q=at(last,0,height*.50f);
                const auto delta=q-p;
                const float yaw=std::atan2(delta.x,delta.z),length=rf::length(delta);
                a.obstacle((p+q)*.5f,{.33f,height,length+.041f},yaw,-std::asin(delta.y/length));
                previous=next;
                station=last;
                if (++span%13u==0u) a.flush(SceneryLayer::Infrastructure);
            }
        };
        if (index==gap.section) {
            wall(start,gap.start,start>0.f,true);
            wall(gap.end,finish,true,finish<road.length);
            for (float station:{gap.start-.30f,gap.end+.30f}) {
                const auto forward=road.heading(station,true);
                const float yaw=std::atan2(forward.x,forward.z);
                a.cube(SignYellow,at(station,0.f,.85f),{.27f,.10f,.45f},yellow,yaw);
            }
        } else {
            wall(start,finish,start>0.f,finish<road.length);
        }
        a.flush(SceneryLayer::Infrastructure);
    }
}

void esplanade(Art& a) {
    constexpr float z=2634.f;
    constexpr float from=airport::terminalA.east-5.f,to=airport::terminalB.west+6.f;
    const auto support=[&](float x,float offset) {
        const auto foot=point(x,z+offset,.12f);
        boxWithCollision(a,BoardConcrete,foot+up*.20f,{.68f,.40f,.68f},concrete);
        a.beam(BridgeSteel,foot+up*.27f,foot+up*5.10f,.22f,.26f,steel);
        a.obstacle(foot+up*2.6f,{.27f,5.20f,.30f});
    };
    for (float x=from;x<to;x+=22.f) {
        const float end=std::min(to,x+22.f);
        const float center=(x+end)*.5f;
        coverRoof(a,point(center,z,5.58f),end-x,7.44f);
        a.cube(StandingSeamRoof,point(center,z,5.42f),{end-x,.32f,7.44f},steel);
        a.beam(Galvanized,point(x,z-3.57f,5.21f),point(end,z-3.57f,5.21f),.19f,.29f,steel);
        a.beam(Galvanized,point(x,z+3.57f,5.21f),point(end,z+3.57f,5.21f),.19f,.29f,steel);
        support(x+1.2f,-2.62f);
        support(x+1.2f,2.62f);
        a.beam(BridgeSteel,point(x+1.2f,z-3.57f,5.13f),point(x+1.2f,z+3.57f,5.13f),.46f,.23f,steel);
        downlight(a,point(center,z,5.16f),3.12f,1170.f,15.f,3720.f);
        scenicSpot(a,point(x+1.1f,z-3.6f,5.12f),point(center,z-8.6f),1060.f,17.f,3450.f);
        a.flush(SceneryLayer::Buildings);
    }
    support(to-1.2f,-2.62f);
    support(to-1.2f,2.62f);
    sign(a,"ARRIVALS   /   TERMINAL WALK   /   DEPARTURES",point((from+to)*.5f,z-3.81f,5.32f),
        32.f,1.10f,.109f);
    a.flush(SceneryLayer::Buildings);
}

void forecourt(Art& a) {
    constexpr auto plaza=airport::passengerPrecinct;
    constexpr float paving=.112f;
    constexpr float back=airport::terminalA.south;
    const auto bollard=[&](V3 p) {
        a.cyl(BoardConcrete,p+up*.082f,{.43f,.16f,.43f},concrete);
        a.cyl(AnodizedTrim,p+up*.51f,{.25f,1.02f,.25f},dark);
        a.cyl(Galvanized,p+up*.84f,{.259f,.09f,.259f},steel);
        a.obstacle(p+up*.52f,{.28f,1.04f,.28f});
    };
    const auto planter=[&](V3 p,float yaw) {
        a.rounded(BoardConcrete,p+up*.44f,{8.54f,.80f,2.35f},concrete,yaw);
        a.rounded(HedgeLeaves,p+up*.94f,{8.21f,.54f,2.02f},{.79f,.84f,.67f,1},yaw);
        a.obstacle(p+up*.51f,{8.50f,.99f,2.28f},yaw);
    };
    constexpr unsigned bays=68u;
    const float bayWidth=plaza.width()/float(bays);
    for (unsigned index=0;index<bays;++index) {
        const float west=plaza.west+float(index)*bayWidth,eastEdge=west+bayWidth;
        const float x=(west+eastEdge)*.5f;
        surface(a,CityWalk,{west,plaza.south,eastEdge,back},airport::grade+paving,concrete);
        const float bWest=std::max(west,airport::terminalB.west),bEast=std::min(eastEdge,airport::terminalB.east);
        if (bWest<bEast) surface(a,CityWalk,{bWest,back,bEast,airport::terminalB.south},
            airport::grade+paving,concrete);
        const float dropWest=std::max(west,1552.f),dropEast=std::min(eastEdge,2190.f);
        if (dropWest<dropEast)
            surface(a,PromenadeSetts,{dropWest,airport::terminalDropoffZ+8.1f,dropEast,plaza.south},
                airport::grade+paving-.025f,concrete);
        surface(a,PromenadeSetts,{west,plaza.south+.85f,eastEdge,plaza.south+2.55f},
            airport::grade+paving+.004f,steel);
        surface(a,CastIron,{west,plaza.south+.32f,eastEdge,plaza.south+.45f},
            airport::grade+paving+.008f,dark);
        const bool footAccess=index%5u==2u;
        if (footAccess) {
            for (float dx:{-2.36f,-1.18f,0.f,1.18f,2.36f}) bollard(point(x+dx,plaza.south+.55f,paving));
            for (float side:{-1.f,1.f})
                boxWithCollision(a,BoardConcrete,point(x+side*4.68f,plaza.south+.55f,.32f),
                    {3.94f,.44f,.56f},concrete);
            surface(a,TactilePaving,{x-2.8f,plaza.south+.46f,x+2.8f,plaza.south+3.25f},
                airport::grade+paving+.009f,yellow);
        } else {
            boxWithCollision(a,BoardConcrete,point(x,plaza.south+.55f,.32f),{bayWidth,.44f,.56f},concrete);
            if (index%2u==0u) planter(point(x,plaza.south+3.7f,paving),0.f);
        }
        if (index%4u==1u) {
            const auto seat=point(x,plaza.south+10.42f,paving);
            a.cube(AnodizedTrim,seat+up*.24f,{3.25f,.48f,.44f},dark);
            a.rounded(Timber,seat+up*.51f,{3.65f,.14f,.63f},steel);
            a.rounded(AnodizedTrim,seat+V3{2.72f,.52f,0},{.53f,1.04f,.52f},dark);
            const auto mast=point(x,plaza.south+7.82f,paving);
            boxWithCollision(a,BoardConcrete,mast+up*.24f,{.70f,.48f,.78f},concrete);
            a.beam(Galvanized,mast+up*.31f,mast+up*7.54f,.29f,.30f,steel);
            a.beam(BridgeSteel,mast+up*7.44f-east*.55f,mast+up*7.44f+east*.55f,.19f,.24f,steel);
            scenicSpot(a,mast+up*7.37f-east*.51f,mast+V3{-7.f,0,9.f},1910.f,26.f,3660.f);
            scenicSpot(a,mast+up*7.37f+east*.51f,mast+V3{8.f,0,10.f},1910.f,26.f,3660.f);
        }
        if (index%4u==3u || index+1u==bays) a.flush(SceneryLayer::Infrastructure);
    }
    for (const float x:{plaza.west+.25f,plaza.east-.25f}) {
        const float length=plaza.depth();
        const unsigned segments=unsigned(std::ceil(length/23.f));
        for (unsigned i=0;i<segments;++i) {
            const float z=plaza.south+(float(i)+.5f)*length/float(segments);
            boxWithCollision(a,BoardConcrete,point(x,z,.37f),{.49f,.65f,length/float(segments)},concrete);
            a.beam(Galvanized,point(x,z-length/(2.f*float(segments)),.98f),
                point(x,z+length/(2.f*float(segments)),.98f),.10f,.08f,steel);
        }
        a.flush(SceneryLayer::Buildings);
    }
}

void landscapeAirportVerge(Art& a,const CityLayout& city) {
    for (std::size_t i=0,j=airport::outline.size()-1u;i<airport::outline.size();j=i++) {
        const auto start=airport::outline[j],end=airport::outline[i];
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
    a.finishRoadMeshes();
    const auto firstBatch=a.art.batches.size(),firstObstacle=a.art.obstacles.size();
    const auto firstLight=a.art.lights.size(),firstBay=a.art.parkingBays.size();
    const auto firstRunwayLight=a.art.airportLamps.size(),firstSpot=a.art.airportSpots.size();
    const auto firstBuilding=a.art.mapBuildings.size();
    constexpr float entry=airport::controlRoadZ;
    constexpr float airside=airport::airsideFenceZ;
    constexpr auto secure=airport::accessZone;
    constexpr float gate=airport::southGateX;
    for (std::size_t i=1;i<airport::outline.size();++i) {
        const auto from=airport::outline[i-1u],to=airport::outline[i];
        if (from.z>=airside && to.z>=airside) perimeter(a,point(from.x,from.z),point(to.x,to.z));
    }
    perimeter(a,point(secure.west,secure.south),point(gate-9.2f,secure.south),true);
    perimeter(a,point(gate+9.2f,secure.south),point(secure.east,secure.south),true);
    perimeter(a,point(secure.east,secure.south),point(secure.east,airside),true);
    perimeter(a,point(secure.west,airside),point(secure.west,entry+9.2f),true);
    perimeter(a,point(secure.west,entry-9.2f),point(secure.west,secure.south),true);
    float previous=airport::airsideWest;
    for (const auto& stand:airport::stands) {
        const auto& pier=stand.pier;
        perimeter(a,point(previous,airside),point(pier.west,airside),true);
        previous=pier.east;
    }
    perimeter(a,point(previous,airside),point(airport::cargoHall.west,airside),true);
    perimeter(a,point(airport::cargoHall.east,airside),point(airport::airsideEast,airside),true);
    checkpoint(a);
    southCheckpoint(a);
    forecourt(a);
    esplanade(a);
    airportRunways(a);
    airportTerminals(a);
    airportAircraft(a);
    airportParking(a);
    airportBusinesses(a);
    airportLandmarks(a);
    a.flush();
    a.finishClusters();
    a.finishRoadMeshes();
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
    for (auto& spot:std::span(a.art.airportSpots).subspan(firstSpot)) {
        spot.position=airport::toWorld(spot.position);
        spot.direction=airport::worldDirection(spot.direction);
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
