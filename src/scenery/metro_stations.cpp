#include "metro.hpp"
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
    const auto panel=roadPanel(art,center,normal,width,height,RouteBlue,SignWhite);
    signText(art,panel,text,0,0,height*.53f);
}

void lamp(Art& art,V3 center,float lumens,float reach,float kelvin) {
    auto light=gfx::spotLightLumens(center,up*-1.f,lumens,reach,.56f,1.08f,
        gfx::lightColorTemperature(kelvin));
    light.sourceRadiusMetres=.12f;
    light.stableDirectLighting=true;
    art.art.walkwayLights.push_back(unsigned(art.art.lights.size()));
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

void headhouse(Art& art,const CityLayout& city,const RailStation& station,const StationFrame& platform,
               bool flagship,Color accent) {
    const auto toRoad=rf::normalized(V3{station.approach.x-station.entrance.x,0.f,station.approach.z-station.entrance.z});
    const auto right=rf::cross(up,toRoad);
    const StationFrame lobby{station.entrance,toRoad,right,std::atan2(toRoad.x,toRoad.z)};
    const float half=flagship?5.15f:4.25f;
    constexpr float front=3.45f;
    const float bridgeY=5.44f;
    const float bridgeFloor=platform.origin.y+bridgeY;
    const float height=bridgeFloor-station.entrance.y+2.55f;
    const auto base=lobby.at(0,.15f,0);
    art.cube(MetroConcrete,base,{2.f*half,.33f,7.17f},ivory,lobby.yaw);
    art.cube(MetroTile,lobby.at(0,height*.50f,-3.45f),{2.f*half,.99f*height,.43f},ivory,lobby.yaw);
    art.obstacle(lobby.at(0,height*.50f,-3.45f),{2.f*half,.99f*height,.43f},lobby.yaw);
    for (float flank:{-1.f,1.f}) {
        art.cube(MetroConcrete,lobby.at(flank*(half-.29f),height*.5f,0),{.57f,height,7.f},steel,lobby.yaw);
        art.obstacle(lobby.at(flank*(half-.29f),height*.50f,0),{.57f,height,7.f},lobby.yaw);
        const auto door=lobby.at(flank*(half*.59f),1.53f,front-.04f);
        art.cube(MetroGlass,door,{half*.63f,2.52f,.14f},accent,lobby.yaw);
        art.cube(NeutralDiffuser,lobby.at(flank*1.86f,3.33f,4.44f),{1.37f,.063f,.16f},ivory,lobby.yaw);
        lamp(art,lobby.at(flank*1.86f,3.28f,4.39f),785.f,12.f,3920.f);
    }
    for (float level=3.15f;level+1.25f<height;level+=2.58f) {
        art.cube(MetroGlass,lobby.at(0,level+1.02f,front-.10f),{2.f*half-.70f,2.13f,.106f},accent,lobby.yaw);
        art.cube(AnodizedTrim,lobby.at(0,level+2.06f,front+.038f),{2.f*half,.18f,.15f},steel,lobby.yaw);
        art.cube(AnodizedTrim,lobby.at(0,level+1.06f,front+.041f),{.12f,2.26f,.22f},steel,lobby.yaw);
    }
    art.rounded(AnodizedTrim,lobby.at(0,3.49f,front+.72f),{2.f*half+.37f,.32f,2.84f},accent,lobby.yaw);
    art.rounded(MetroSteel,lobby.at(0,height+.17f,0),{2.f*half+.42f,.44f,7.50f},steel,lobby.yaw);
    nameplate(art,lobby.at(0,4.03f,front+2.1f),toRoad,station.name,2.f*half,.85f);
    nameplate(art,lobby.at(0,2.60f,front+.15f),toRoad,"METRO  /  EVERY 5 MIN",2.f*half*.54f,.56f);

    const float along=rf::dot(station.entrance-platform.origin,platform.axis);
    const auto landing=platform.at(0,bridgeY,along);
    auto threshold=station.entrance;
    threshold.y=bridgeFloor;
    const auto passage=landing-threshold;
    const auto edge=rf::normalized(rf::cross(up,passage))*1.65f;
    art.beam(BridgeSteel,threshold,landing,3.80f,.37f,accent);
    art.beam(StandingSeamRoof,threshold+up*2.54f,landing+up*2.54f,3.91f,.28f,ivory);
    for (float side:{-1.f,1.f}) {
        auto a=threshold+edge*side,b=landing+edge*side;
        art.bucket[MetroGlass].quad(a+up*.35f,b+up*.35f,b+up*2.33f,a+up*2.33f,accent,edge*side);
        art.beam(Galvanized,a+up*.28f,b+up*.28f,.13f,.14f,steel);
        for (float t:{0.f,.25f,.50f,.75f,1.f}) {
            const auto rib=rf::mix(a,b,t);
            art.beam(BridgeSteel,rib,rib+up*2.48f,.13f,.15f,steel);
        }
    }
    const float bridgeLength=rf::flatDistance(threshold,landing);
    art.obstacle((landing+threshold)*.5f,{3.8f,.34f,bridgeLength},
        std::atan2(passage.x,passage.z));
    const auto ground=station.entrance+toRoad*4.85f;
    const auto approach=city.nearestRoad(station.approach,true);
    const auto& road=city.streets()[approach.street];
    const auto projection=road.project(ground);
    const float side=std::copysign(1.f,projection.offset);
    auto curb=road.at(projection.along,side*(road.halfWidth+road.vergeWidth(projection.along,side)-.24f));
    curb.y=art.pavingGrid.elevation(city,curb)+.021f;
    auto door=ground;
    door.y=std::max(art.pavingGrid.elevation(city,door)+.036f,station.entrance.y+.15f);
    const Parcel path{(door+curb)*.5f,toRoad,right,2.36f,rf::flatDistance(door,curb)};
    if (path.depth>.65f) paveStreetAccess(art,city,Frontage{{door,curb},path},MetroTile,true);
    art.art.mapBuildings.push_back({.center=station.entrance,.front=toRoad,.right=right,.halfWidth=half,
        .halfDepth=3.6f,.landmark=true,.rearWing={},.sourceStreet=approach.street,
        .streetAccess=MapStreetAccess{door,curb}});
    art.flush(SceneryLayer::Buildings);

    // Stairs descend inside the island, clear of the swept outline of either train.
    const float direction=along>0.f?-1.f:1.f;
    constexpr unsigned steps=26;
    for (unsigned step=0;step<steps;++step) {
        const float t=float(step+1u)/float(steps);
        const auto tread=platform.at(0,rf::mix(bridgeY,1.10f,t)-.09f,along+direction*(float(step)*.285f+.49f));
        art.cube(MetroConcrete,tread,{2.7f,.28f,.31f},ivory,platform.yaw);
        if (step%5u==0u) art.cube(SignYellow,tread+up*.145f,{2.59f,.015f,.075f},tactile,platform.yaw);
    }
    for (float side:{-1.f,1.f}) {
        const auto a=platform.at(side*1.36f,bridgeY+1.f,along+.33f*direction);
        const auto b=platform.at(side*1.36f,2.05f,along+7.88f*direction);
        art.beam(Galvanized,a,b,.071f,.078f,steel);
        for (float t:{0.f,.25f,.50f,.75f,1.f}) {
            const auto p=rf::mix(a,b,t);
            art.beam(Galvanized,p,p-up*.98f,.063f,.065f,steel);
        }
    }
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
    const auto& stations=city.railway().stations();
    for (unsigned i=0;i<stations.size();++i) station(art,city,stations[i],i);
}
}
