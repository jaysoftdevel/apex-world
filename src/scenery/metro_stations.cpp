#include "metro.hpp"
#include "sign_atlas.hpp"
#include "parcels.hpp"
#include "signs.hpp"

#include <cmath>

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr Color ivory{.92f,.90f,.83f,1},steel{.63f,.73f,.78f,1},tactile{.98f,.77f,.19f,1};
constexpr std::array stationColors{Color{.25f,.53f,.69f,1},Color{.33f,.58f,.44f,1},Color{.31f,.62f,.72f,1},
    Color{.30f,.51f,.69f,1},Color{.71f,.41f,.29f,1},Color{.61f,.48f,.65f,1}};

struct StationFrame {
    V3 origin,axis,side;
    float yaw;
    V3 at(float x,float y,float z) const { return origin+side*x+up*y+axis*z; }
};

void nameplate(Art& art,V3 center,V3 normal,std::string_view text,float width,float height) {
    auto panel=roadPanel(art,center,normal,width,height,RouteBlue,SignWhite);
    // Keep raised characters clear of the face at the distant airport too.
    panel.face+=normal*.055f;
    signText(art,panel,text,0,0,height*.53f,BacklitSign);
}

void lamp(Art& art,V3 center,float lumens,float reach,float kelvin) {
    auto light=gfx::spotLightLumens(center,up*-1.f,lumens,reach,.56f,1.08f,
        gfx::lightColorTemperature(kelvin));
    light.sourceRadiusMetres=.12f;
    light.stableDirectLighting=true;
    art.art.plazaLights.push_back(unsigned(art.art.lights.size()));
    art.art.lights.push_back(light);
}

void canopy(Art& art,const StationFrame& frame,float height,bool flagship,Color accent) {
    const float roofWidth=flagship?10.3f:6.35f;
    const auto top=[&](float x,float z) {
        const float u=x/roofWidth;
        return frame.at(x,height+(flagship?1.90f:.48f)*(1.f-u*u),z);
    };
    constexpr float end=Railway::platformHalfLength-1.f;
    float first=-end;
    while (first<end) {
        const float last=std::min(first+7.5f,end);
        for (int panel=-3;panel<3;++panel) {
            const float a=roofWidth*float(panel)/3.f,b=roofWidth*float(panel+1)/3.f;
            const auto v00=top(a,first),v10=top(b,first),v01=top(a,last),v11=top(b,last);
            art.bucket[StandingSeamRoof].quad(v00,v01,v11,v10,ivory,up);
            art.bucket[AnodizedTrim].quad(v10-up*.19f,v11-up*.19f,v01-up*.19f,v00-up*.19f,steel,up*-1.f);
            if (panel<2) art.beam(Galvanized,v10,v11,.071f,.086f,steel);
            art.beam(BridgeSteel,v00-up*.16f,v10-up*.16f,.19f,.20f,steel);
        }
        for (float side:{-1.f,1.f}) {
            art.beam(BridgeSteel,top(side*roofWidth,first)-up*.093f,top(side*roofWidth,last)-up*.093f,
                .25f,.35f,accent);
            const auto p=frame.at(side*2.88f,1.05f,first+.34f);
            const auto beam=top(side*2.88f,first+.34f)-up*.20f;
            art.beam(BridgeSteel,p,beam,flagship?.29f:.22f,.26f,steel);
            art.beam(AnodizedTrim,beam-up*1.1f,top(side*roofWidth,first+.34f)-up*.21f,.077f,.09f,steel);
        }
        const float mid=(first+last)*.5f;
        const auto light=frame.at(0,height-.15f,mid);
        art.cube(NeutralDiffuser,light,{2.75f,.07f,.13f},ivory,frame.yaw);
        lamp(art,light-up*.055f,1120.f,14.f,flagship?3920.f:3580.f);
        first=last;
        art.flush(SceneryLayer::Buildings);
    }
}

void stair(Art& art,V3 low,V3 high,float width,Color accent) {
    const auto delta=high-low;
    const auto along=rf::normalized(V3{delta.x,0.f,delta.z});
    const auto across=rf::cross(up,along);
    const float yaw=std::atan2(along.x,along.z);
    const unsigned count=unsigned(std::ceil(delta.y/.17f));
    const float run=rf::flatDistance(low,high)/float(count);
    const float rise=delta.y/float(count);
    art.beam(HonedConcrete,low-up*.15f,high-up*.15f,width,.32f,ivory);
    for (unsigned i=0;i<count;++i) {
        const auto lip=low+along*(run*float(i))+up*(rise*float(i+1u));
        art.cube(MetroTile,lip+along*(run*.5f)-up*.115f,{width,.23f,run+.004f},ivory,yaw);
        art.cube(i==0u || i+1u==count?SignYellow:AnodizedTrim,lip+along*.028f+up*.004f,
            {width-.03f,.012f,.056f},tactile,yaw);
    }
    for (float flank:{-1.f,1.f}) {
        const auto side=across*(flank*(width*.50f-.045f));
        const auto a=low+side,b=high+side;
        art.beam(MetroSteel,a+up*1.02f,b+up*1.02f,.066f,.077f,accent);
        art.beam(NeutralDiffuser,a+up*.956f,b+up*.956f,.04f,.035f,ivory);
        for (float t:{0.f,.25f,.50f,.75f,1.f}) {
            const auto p=rf::mix(a,b,t);
            art.beam(Galvanized,p,p+up*1.02f,.042f,.053f,steel);
        }
    }
}

void headhouse(Art& art,const CityLayout& city,const RailStation& station,const StationFrame& platform,
               bool flagship,Color accent) {
    const auto toRoad=rf::normalized(V3{station.approach.x-station.entrance.x,0.f,station.approach.z-station.entrance.z});
    const auto right=rf::cross(up,toRoad);
    constexpr float bridgeY=5.44f,front=4.47f,half=4.90f,stairs=2.50f;
    const float bridgeFloor=platform.origin.y+bridgeY;
    auto door=station.entrance+toRoad*front;
    door.y=art.pavingGrid.elevation(city,door)+.08f;
    auto origin=station.entrance;
    origin.y=door.y;
    const StationFrame lobby{origin,toRoad,right,std::atan2(toRoad.x,toRoad.z)};
    const float height=bridgeFloor-origin.y;
    // End the last flight toward the street. The free bay next to the top
    // flight carries the bridge deck without sealing the top stairwell.
    const unsigned flights=2u*unsigned(std::ceil(height/6.62f));
    const float rise=height/float(flights),run=rise*1.733f,turn=run*.5f;
    const float sign=rf::dot(platform.origin-origin,right)<0.f?-1.f:1.f;
    const auto approach=city.nearestRoad(station.approach,true);
    const auto& road=city.streets()[approach.street];
    const auto projection=road.project(door);
    const float bank=std::copysign(1.f,projection.offset);
    auto curb=road.at(projection.along,bank*(road.halfWidth+road.vergeWidth(projection.along,bank)-.24f));
    curb.y=art.pavingGrid.elevation(city,curb)+.021f;
    const Parcel path{(door+curb)*.5f,toRoad,right,8.90f,rf::flatDistance(door,curb)};
    if (path.depth>.08f) paveStreetAccess(art,city,Frontage{{door,curb},path},PlazaTerrazzo,true);
    art.art.mapBuildings.push_back({.center=station.entrance,.front=toRoad,.right=right,.halfWidth=half,
        .halfDepth=front,.landmark=true,.rearWing={},.sourceStreet=approach.street,
        .streetAccess=MapStreetAccess{door,curb},.roofHeight=height+3.f});
    art.cube(MetroConcrete,lobby.at(0,-1.05f,0),{half*2,2.1f,front*2},ivory,lobby.yaw);
    art.obstacle(lobby.at(0,1.08f,-.89f),{half*2,2.25f,front*2-1.78f},lobby.yaw);
    for (float side:{-1.f,1.f}) {
        for (float z:{-front+.17f,0.f,front-.17f}) {
            const auto post=lobby.at(side*(half-.09f),height*.5f+1.24f,z);
            art.cube(MetroSteel,post,{.21f,height+2.63f,.29f},steel,lobby.yaw);
            if (z>0.f) art.cube(ChampagneAlloy,post+toRoad*.159f,{.16f,height+2.63f,.055f},ivory,lobby.yaw);
        }
        art.cube(NeutralDiffuser,lobby.at(side*2.35f,3.04f,front+.26f),{3.9f,.082f,.16f},ivory,lobby.yaw);
        // Recess the light behind the timetable to keep its lettering readable.
        lamp(art,lobby.at(side*2.35f,2.91f,front-.44f),242.f,7.f,3920.f);
    }
    for (unsigned i=0;i<flights;++i) {
        const float side=i%2u?-sign:sign,y=rise*float(i),z=i%2u?-turn:turn;
        const float top=y+rise;
        stair(art,lobby.at(side*1.31f,y,z),lobby.at(side*1.31f,top,-z),stairs,accent);
        // Two opposed belts alongside a physically continuous staircase.
        const unsigned steps=unsigned(std::ceil(run/.35f));
        for (unsigned belt=0;belt<2u;++belt) {
            const float x=side*(3.125f+float(belt)*1.055f);
            const auto a=lobby.at(x,y,z),b=lobby.at(x,top,-z);
            art.beam(MetroSteel,a-up*.115f,b-up*.115f,1.06f,.34f,steel);
            art.art.escalators.push_back({a,b,steps,belt==0u});
        }
        for (float x:{2.60f,3.65f,4.71f}) {
            const auto a=lobby.at(side*x,y,z),b=lobby.at(side*x,top,-z);
            art.beam(DisplayGlass,a+up*.48f,b+up*.48f,.068f,.86f,ivory);
            art.beam(SignHousing,a+up*.98f,b+up*.98f,.117f,.10f);
            art.beam(CoolDiffuser,a+up*.893f,b+up*.893f,.052f,.042f,ivory);
            art.beam(AnodizedTrim,a+up*.095f,b+up*.095f,.082f,.22f,steel);
        }
        const float end=z<0.f?front:-front;
        const float deck=(end-z)*.5f;
        art.cube(HonedConcrete,lobby.at(0,top-.125f,deck),{half*2,.25f,front-turn+.012f},ivory,lobby.yaw);
        art.cube(TactilePaving,lobby.at(0,top+.011f,-z+(end<0.f?-.19f:.19f)),{9.3f,.022f,.33f},tactile,lobby.yaw);
        art.cube(DisplayGlass,lobby.at(0,top+.56f,end),{half*2,1.1f,.067f},ivory,lobby.yaw);
        art.cube(AnodizedTrim,lobby.at(0,top+1.13f,end),{half*2,.074f,.089f},accent,lobby.yaw);
        art.cube(NeutralDiffuser,lobby.at(0,top-.285f,deck),{7.52f,.063f,.15f},ivory,lobby.yaw);
        lamp(art,lobby.at(0,top-.38f,deck),610.f,9.f,4070.f);
        for (float flank:{-1.f,1.f}) {
            art.cube(AnodizedTrim,lobby.at(flank*half,top-.14f,0),{.17f,.26f,front*2},accent,lobby.yaw);
            art.cube(DisplayGlass,lobby.at(flank*half,y+rise*.5f,0),{.05f,rise-.29f,front*2-.32f},ivory,lobby.yaw);
        }
        art.flush(SceneryLayer::Buildings);
    }
    art.rounded(MetroSteel,lobby.at(0,3.22f,front+.13f),{half*2+.34f,.29f,1.13f},accent,lobby.yaw);
    nameplate(art,lobby.at(0,3.68f,front+.72f),toRoad,station.name,half*2.f,.88f);
    nameplate(art,lobby.at(-sign*2.39f,2.53f,front-.07f),toRoad,"METRO  /  EVERY 5 MIN",4.34f,.54f);
    // The city loop is in timetable order. The marker follows the station
    // instance, so the six boards always agree with the railway's stop list.
    const auto board=lobby.at(-sign*2.41f,1.48f,.76f);
    auto guide=roadPanel(art,board,toRoad,3.74f,1.89f,RouteBlue,AnodizedTrim);
    guide.face+=toRoad*.049f;
    signText(art,guide,"GLASSPORT  /  LOOP",0,.58f,.226f,SignWhite);
    constexpr std::array names{"CENTRAL","NORTH","AIRPORT","EAST","SOUTH","WEST"};
    static_assert(names.size()==railStopCount);
    for (unsigned i=0;i<railStopCount;++i) {
        const auto& stop=city.railway().stations()[i];
        const float x=-1.45f+float(i)*.58f;
        const bool here=station.distance==stop.distance;
        const Finish color=here?SignYellow:SignWhite;
        const float size=here?.156f:.10f;
        signRectangle(art,guide,color,x,.04f,size,size);
        if (i+1u<railStopCount) signRectangle(art,guide,CoolDiffuser,x+.29f,.04f,.424f,.029f);
        signText(art,guide,names[i],x,i%2u?-.33f:-.19f,.085f,color);
        if (here) signText(art,guide,"YOU ARE HERE",x,.26f,.071f,SignYellow);
    }
    art.cube(NeutralDiffuser,board+up*.993f,{3.70f,.057f,.16f},ivory,lobby.yaw);
    for (float x:{-1.58f,1.58f})
        art.cube(AnodizedTrim,board+right*x-up*.79f,{.11f,1.56f,.17f},steel,lobby.yaw);
    art.cube(HonedConcrete,board-up*1.34f,{3.54f,.30f,.59f},ivory,lobby.yaw);
    plazaDisplay(art,lobby.at(sign*2.49f,rise*2.f+1.33f,front+.20f),toRoad,
                 flagship?4.25f:3.85f,approach.street,true);
    art.cube(StandingSeamRoof,lobby.at(0,height+2.72f,0),{half*2+.53f,.36f,front*2+.52f},ivory,lobby.yaw);
    art.cube(WarmDiffuser,lobby.at(0,height+2.49f,front),{half*2,.09f,.09f},ivory,lobby.yaw);
    art.cube(MetroConcrete,lobby.at(sign*2.42f,height-.125f,-(front-turn)*.5f),
        {4.85f,.25f,front+turn},ivory,lobby.yaw);
    art.beam(AnodizedTrim,lobby.at(0,height+1.05f,-front),lobby.at(0,height+1.05f,turn),.08f,.1f,steel);

    // Keep the entire turn and the descending flight inside the platform.
    const float along=std::clamp(rf::dot(station.entrance-platform.origin,platform.axis),-39.f,39.f);
    const auto landing=platform.at(0,bridgeY,along);
    const auto threshold=lobby.at(sign*2.46f,height,0);
    const auto passage=landing-threshold;
    const auto edge=rf::normalized(rf::cross(up,passage))*1.65f;
    const float direction=along>0.f?-1.f:1.f;
    art.beam(BridgeSteel,threshold-up*.185f,landing-up*.185f,3.80f,.37f,accent);
    art.beam(StandingSeamRoof,threshold+up*2.54f,landing+up*2.54f,3.91f,.28f,ivory);
    art.cube(MetroTile,landing-up*.16f,{3.68f,.32f,4.20f},ivory,platform.yaw);
    for (float flank:{-1.f,1.f}) {
        // Stop the glazing short of both landings so the exit remains open.
        auto a=rf::mix(threshold,landing,.19f)+edge*flank;
        auto b=landing-rf::normalized(passage)*1.76f+edge*flank;
        art.bucket[DisplayGlass].quad(a,b,b+up*2.36f,a+up*2.36f,ivory,edge*flank);
        art.beam(Galvanized,a+up*1.08f,b+up*1.08f,.13f,.14f,steel);
        art.beam(NeutralDiffuser,a+up*2.36f,b+up*2.36f,.08f,.066f,ivory);
        for (float t:{0.f,.25f,.5f,.75f,1.f}) {
            const auto rib=rf::mix(a,b,t);
            art.beam(BridgeSteel,rib,rib+up*2.48f,.13f,.15f,steel);
        }
    }
    art.obstacle((landing+threshold)*.5f-up*.185f,{3.8f,.34f,rf::flatDistance(threshold,landing)},
        std::atan2(passage.x,passage.z));
    const auto platformFoot=platform.at(0,1.006f,along+direction*9.85f);
    stair(art,platformFoot,platform.at(0,bridgeY,along+direction*2.10f),2.7f,accent);
    art.art.metroAccess.push_back({door,threshold,platformFoot,flights,stairs,rise,run});
}

void station(Art& art,const CityLayout& city,const RailStation& site,unsigned id) {
    const auto axis=site.forward;
    const auto side=rf::cross(up,axis);
    const StationFrame frame{site.center,axis,side,std::atan2(axis.x,axis.z)};
    constexpr float width=3.46f,halfLength=Railway::platformHalfLength;
    const bool flagship=id==unsigned(RailStop::Central) || id==unsigned(RailStop::Airport);
    const auto accent=stationColors[id];
    art.cube(MetroConcrete,frame.at(0,.47f,0),{width*2.f,1.03f,halfLength*2.f},steel,frame.yaw);
    constexpr float floor=1.006f;
    auto& tile=art.bucket[MetroTile];
    const auto vertex=[&](float x,float z) { return gfx::Vertex{frame.at(x,floor,z),up,ivory,x/2.5f,z/2.5f}; };
    tile.smoothQuad(vertex(-width,-halfLength),vertex(-width,halfLength),vertex(width,halfLength),vertex(width,-halfLength));
    for (float flank:{-1.f,1.f}) {
        art.cube(TactilePaving,frame.at(flank*3.13f,1.024f,0),{.46f,.028f,115.7f},tactile,frame.yaw);
        for (float z:{-44.f,-17.f,21.f,45.f}) {
            const auto center=frame.at(flank*1.89f,1.56f,z);
            art.rounded(Boardwalk,center,{.51f,.135f,2.45f},ivory,frame.yaw);
            art.cube(AnodizedTrim,center-up*.27f,{.39f,.50f,1.91f},steel,frame.yaw);
            art.cube(Boardwalk,center+side*(flank*.24f)+up*.37f,{.062f,.43f,2.45f},ivory,frame.yaw);
        }
        for (float z:{-49.f,49.f}) {
            const auto plate=frame.at(flank*2.65f,3.2f,z);
            nameplate(art,plate,side*flank,site.name,flagship?10.7f:7.80f,.80f);
            art.beam(BridgeSteel,plate-up*2.17f,plate-up*.35f,.13f,.20f,steel);
        }
    }
    if (flagship) {
        const auto ending=frame.at(0,6.54f,-halfLength-1.6f);
        nameplate(art,ending,axis*-1.f,site.name,16.3f,1.36f);
        art.beam(BridgeSteel,frame.at(-8.f,5.92f,-halfLength-1.25f),frame.at(8.f,5.92f,-halfLength-1.25f),
            .28f,.28f,accent);
    }
    // Leave the pedestrian overbridge above the train envelope and below the concourse canopy.
    canopy(art,frame,flagship?8.7f:8.30f,flagship,accent);
    headhouse(art,city,site,frame,flagship,accent);
    art.flush(SceneryLayer::Buildings);
    ++art.art.metroStations;
}
}

void metroStations(Art& art,const CityLayout& city) {
    MeshBuilder step;
    step.box(art.box,{0,-.50f,0},{1.f,1.f,1.f},{.29f,.33f,.34f,1},0.f);
    step.box(art.box,{0,.008f,-.447f},{.98f,.025f,.093f},tactile,0.f);
    for (float x:{-.45f,.45f}) step.box(art.box,{x,.008f,0},{.017f,.025f,.90f},tactile,0.f);
    art.art.escalatorStep=art.uploadToRenderer([&](auto& renderer){return renderer.createMesh(step.vertices);});
    const auto& stations=city.railway().stations();
    for (unsigned i=0;i<stations.size();++i) station(art,city,stations[i],i);
}
}
