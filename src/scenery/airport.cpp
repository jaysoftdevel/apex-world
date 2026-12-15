#include "airport_art.hpp"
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
    a.cube(InteriorCool,center+north*(side*.081f),{width-.16f,height-.16f,.028f},blue);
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
    for (const auto& gate:airport::entryBarriers()) {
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

} // namespace

void buildAirport(Art& a) {
    const auto interior=[&](Finish slot,Finish base,Color bounce) {
        a.finish[slot]=a.finish[base];
        a.finish[slot].emissive=bounce;
        a.finish[slot].castShadow=false;
    };
    interior(AirportTerrazzo,CityWalk,{.027f,.023f,.019f,1});
    interior(AirportWarmPanel,InteriorPlaster,{.18f,.128f,.075f,1});
    interior(AirportCoolPanel,InteriorAcoustic,{.085f,.126f,.151f,1});
    interior(AirportCeiling,InteriorAcoustic,{.084f,.064f,.045f,1});
    constexpr auto site=airport::boundary;
    constexpr float entry=airport::controlRoadZ;
    constexpr float airside=airport::airsideFenceZ;
    perimeter(a,point(site.west,site.south),point(site.east,site.south));
    perimeter(a,point(site.east,site.south),point(site.east,site.north));
    perimeter(a,point(site.east,site.north),point(site.west,site.north));
    perimeter(a,point(site.west,site.north),point(site.west,entry+9.2f));
    perimeter(a,point(site.west,entry-9.2f),point(site.west,site.south));
    float previous=site.west;
    for (const auto& pier:airport::piers) {
        perimeter(a,point(previous,airside),point(pier.west,airside),true);
        previous=pier.east;
    }
    perimeter(a,point(previous,airside),point(airport::cargoHall.west,airside),true);
    perimeter(a,point(airport::cargoHall.east,airside),point(site.east,airside),true);
    checkpoint(a);
    forecourt(a);
    airportRunways(a);
    airportTerminals(a);
    airportParking(a);
    a.finishClusters();
}

} // namespace relay::scenery
