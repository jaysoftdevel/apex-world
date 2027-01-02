#include "metro.hpp"
#include "sign_atlas.hpp"
#include "parcels.hpp"
#include "signs.hpp"

#include <algorithm>
#include <cmath>

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr float liftHalf=1.25f;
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

// Keep the posts outside both the train envelope and the narrow platform
// walkways. The roof trusses now span the two tracks in one low arch.
void canopy(Art& art,const StationFrame& frame,const RailStation& site,bool flagship,Color accent) {
    constexpr float end=Railway::platformHalfLength-1.f;
    const float roofWidth=flagship?8.65f:7.91f;
    const auto top=[&](float x,float z) {
        const float u=x/roofWidth;
        return frame.at(x,4.96f+(flagship?1.20f:.70f)*(1.f-u*u),z);
    };
    constexpr unsigned bays=12;
    for (unsigned i=0;i<=bays;++i) {
        const float first=rf::mix(-end,end,float(i)/float(bays));
        const float last=rf::mix(-end,end,float(std::min(i+1u,bays))/float(bays));
        for (float flank:{-1.f,1.f}) {
            const float edge=flank*7.26f;
            const auto toe=frame.at(edge,0,first),cap=top(edge,first)-up*.21f;
            art.beam(CoatedGirder,toe,cap,.24f,.27f,steel);
            art.cube(MetroConcrete,toe+up*.18f,{.52f,.36f,.56f},ivory,frame.yaw);
            if (i==bays) continue;
            const auto a=top(flank*roofWidth,first),b=top(flank*roofWidth,last);
            art.beam(AnodizedTrim,a-up*.13f,b-up*.13f,.26f,.26f,accent);
            art.beam(NeutralDiffuser,a-up*.27f,b-up*.27f,.046f,.046f,ivory);
        }
        for (int panel=-3;panel<3;++panel) {
            const float a=roofWidth*float(panel)/3.f,b=roofWidth*float(panel+1)/3.f;
            const auto v00=top(a,first),v10=top(b,first);
            art.beam(BridgeSteel,v00-up*.21f,v10-up*.21f,.18f,.18f,steel);
            if (i==bays) continue;
            const auto v01=top(a,last),v11=top(b,last);
            const auto normal=rf::normalized(rf::cross(v01-v00,v10-v00));
            art.art.rainCover.addQuad(v00,v01,v11,v10);
            art.bucket[StandingSeamRoof].quad(v00,v01,v11,v10,ivory,normal,3.f,1.f);
            art.bucket[AnodizedTrim].quad(v10-up*.14f,v11-up*.14f,v01-up*.14f,v00-up*.14f,steel,normal*-1.f);
            if (panel<2) art.beam(Galvanized,v10,v11,.071f,.086f,steel);
        }
        if (i<bays) {
            const auto light=top(0,(first+last)*.5f)-up*.31f;
            for (float x:{-.86f,.86f})
                art.cube(AnodizedTrim,light+frame.side*x+up*.095f,{.057f,.19f,.065f},steel,frame.yaw);
            art.cube(NeutralDiffuser,light,{2.75f,.07f,.13f},ivory,frame.yaw);
            lamp(art,light-up*.055f,830.f,11.f,flagship?3920.f:3580.f);
        }
        art.flush(SceneryLayer::Buildings);
    }
    for (float flank:{-1.f,1.f}) {
        // Readable from either street, kept outside the running clearance.
        const auto sign=frame.at(flank*(roofWidth+.14f),4.85f,0.f);
        nameplate(art,sign,frame.side*flank,site.name,flagship?15.f:12.f,.93f);
        for (float z:{-4.75f,4.75f})
            art.beam(Galvanized,top(flank*7.26f,z)-up*.29f,sign+frame.axis*z,.12f,.12f,steel);
    }
}

// Use the same horizontal axis as the tracks even on a steep stair.
// A generic beam can roll around the slope and twist the stair stringers.
void inclined(Art& art,Finish finish,V3 start,V3 end,V3 side,float width,float height,Color tint) {
    const auto x=side*width,z=end-start,y=rf::normalized(rf::cross(z,side))*height,p=(start+end)*.5f;
    Mat4 basis;
    basis.m={x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,p.x,p.y,p.z,1};
    art.bucket[finish].add(art.box,basis,tint);
}

void accessFlights(Art& art,const RailAccess& access,Color accent) {
    const auto axis=access.axis,side=rf::cross(up,axis);
    const float yaw=std::atan2(axis.x,axis.z);
    const StationFrame line{access.foot,axis,side,yaw};
    constexpr float half=RailAccess::halfWidth;
    constexpr float inner=.869f,outer=half-.056f;
    constexpr float stairWidth=1.70f;
    const auto stairs=unsigned(std::ceil(access.rise/.165f));
    const auto steps=unsigned(std::ceil(access.run/.35f));
    const float run=access.run/float(stairs),rise=access.rise/float(stairs);
    const float pitch=-std::atan2(access.rise,access.run);
    for (unsigned flight=0;flight<access.flights;++flight) {
        const float y=float(flight)*access.rise;
        const float z=float(flight)*(access.run+RailAccess::landing);
        const auto low=line.at(0,y,z),high=line.at(0,y+access.rise,z+access.run);
        inclined(art,HonedConcrete,low-up*.232f,high-up*.232f,side,half*2.f,.38f,ivory);
        art.obstacle((low+high)*.5f-up*.095f,{half*2.f,.56f,rf::length(high-low)},yaw,pitch);
        for (unsigned i=0;i<stairs;++i) {
            const auto lip=low+axis*(run*float(i))+up*(rise*float(i+1u));
            art.cube(MetroTile,lip+axis*(run*.5f)-up*.115f,{stairWidth,.23f,run},ivory,yaw);
            art.cube(i==0u || i+1u==stairs?SignYellow:AnodizedTrim,lip+axis*.028f+up*.006f,
                {stairWidth-.03f,.012f,.056f},tactile,yaw);
        }
        for (float flank:{-1.f,1.f}) {
            const auto belt=side*(flank*.5f*(inner+outer));
            art.art.escalators.push_back({low+belt,high+belt,steps,flank<0});
            for (float edge:{inner,outer}) {
                const auto a=low+side*(flank*edge),b=high+side*(flank*edge);
                art.bucket[DisplayGlass].quad(a,b,b+up,a+up,ivory,side*flank);
                inclined(art,SignHousing,a+up,b+up,side,.090f,.091f,steel);
                inclined(art,CoolDiffuser,a+up*.913f,b+up*.913f,side,.047f,.045f,ivory);
                inclined(art,AnodizedTrim,a+up*.085f,b+up*.085f,side,.079f,.22f,accent);
                for (float t:{0.f,.5f,1.f}) {
                    const auto p=rf::mix(a,b,t);
                    art.beam(MetroSteel,p,p+up,.046f,.05f,steel);
                }
            }
        }
        if (flight+1u<access.flights) {
            const float length=RailAccess::landing;
            const auto landing=high+axis*(length*.5f);
            art.cube(MetroTile,landing-up*.16f,{half*2.f,.32f,length},ivory,yaw);
            art.cube(TactilePaving,landing+up*.01f,{3.83f,.02f,.34f},tactile,yaw);
            art.obstacle(landing-up*.16f,{half*2.f,.32f,length},yaw);
            for (float flank:{-1.f,1.f}) {
                const auto edge=landing+side*(flank*outer);
                art.cube(DisplayGlass,edge+up*.5f,{.04f,1.f,length},ivory,yaw);
                art.cube(AnodizedTrim,edge+up,{.086f,.091f,length},steel,yaw);
                const auto below=edge-up*.25f;
                const auto above=below+up*(access.top.y-below.y);
                art.beam(CoatedGirder,below,above,.108f,.13f,accent);
            }
            art.cube(NeutralDiffuser,landing-up*.35f,{3.67f,.06f,.085f},ivory,yaw);
        }
    }
    art.art.metroAccess.push_back({access.foot,access.axis,access.top,access.flights,stairWidth,
        access.rise,access.run,access.lift,{access.lift.x,access.top.y,access.lift.z}});
}

void liftShaft(Art& art,const RailAccess& access,Color accent) {
    constexpr float half=liftHalf,ceiling=2.90f;
    const auto axis=access.axis,side=rf::cross(up,axis);
    const StationFrame lift{access.lift,axis,side,std::atan2(axis.x,axis.z)};
    const float rise=access.top.y-lift.origin.y;
    const float height=rise+ceiling;
    art.obstacle(lift.at(0,height*.5f,0),{half*2,height,half*2},lift.yaw);
    art.cube(AnodizedTrim,lift.at(0,height,0),{2.63f,.19f,2.63f},accent,lift.yaw);
    art.cube(NeutralDiffuser,lift.at(0,height-.12f,0),{2.44f,.07f,2.44f},ivory,lift.yaw);
    // The renderer moves the cabin and doors independently of this fixed shell.
    for (float flank:{-1.f,1.f}) {
        art.cube(DisplayGlass,lift.at(flank*half,.5f*height,0),{.026f,height,2.f*half},ivory,lift.yaw);
        art.cube(Galvanized,lift.at(flank*1.04f,.5f*height,0),{.098f,height,.16f},steel,lift.yaw);
        for (float end:{-half,half})
            art.cube(MetroSteel,lift.at(flank*half,.5f*height,end),{.106f,height,.106f},steel,lift.yaw);
        for (float y=1.90f;y<height;y+=2.24f)
            art.cube(ChampagneAlloy,lift.at(flank*half,y,0),{.071f,.081f,2.5f},ivory,lift.yaw);

        // A through-car layout. The lower doors face the clear landing at
        // the foot of the stairs. The upper doors face the open platform.
        const V3 normal=axis*flank;
        const float level=flank>0.f?0.f:rise;
        const auto door=lift.at(0,level,flank*half);
        const float glassLow=flank>0.f?ceiling:0.f;
        art.cube(DisplayGlass,lift.at(0,glassLow+rise*.5f,flank*half),{half*2.f,rise,.026f},ivory,lift.yaw);
        for (float edge:{-1.f,1.f}) {
            art.cube(AnodizedTrim,door+side*(edge*.972f)+up*1.16f,{.493f,2.32f,.11f},steel,lift.yaw);
            art.cube(NeutralDiffuser,door+side*(edge*.735f)+normal*.067f+up*1.12f,{.023f,2.24f,.027f},ivory,lift.yaw);
        }
        const auto call=door+side*(.985f*flank)+up*1.13f+normal*.072f;
        art.cube(SignHousing,call,{.178f,.32f,.037f},steel,lift.yaw);
        art.cube(CoolDiffuser,call+normal*.023f,{.075f,.075f,.018f},ivory,lift.yaw);
        art.cube(AnodizedTrim,door+up*2.57f,{2.5f,.66f,.11f},accent,lift.yaw);
        nameplate(art,door+up*2.56f+normal*.11f,normal,flank>0.f?"LIFT   /   PLATFORM":"LIFT   /   STREET",2.22f,.39f);
    }
    // A flush sill closes the gap between the lift doors and the floor cut.
    const float gap=RailAccess::rear-rf::flatDistance(access.lift,access.foot)-half;
    art.cube(MetroTile,lift.at(0,rise-.076f,-half-gap*.5f),{RailAccess::halfWidth*2,.15f,gap},ivory,lift.yaw);
    for (float flank:{-1.f,1.f}) {
        const float outer=RailAccess::halfWidth;
        const float x=flank*(half+outer)*.5f;
        art.cube(MetroTile,lift.at(x,rise-.076f,0),{outer-half,.15f,half*2},ivory,lift.yaw);
        art.cube(DisplayGlass,lift.at(x,rise+.55f,half),{outer-half,1.10f,.047f},ivory,lift.yaw);
        art.cube(AnodizedTrim,lift.at(x,rise+1.10f,half),{outer-half,.075f,.081f},accent,lift.yaw);
    }
}

void headhouse(Art& art,const CityLayout& city,const RailStation& station,bool flagship,Color accent) {
    const auto toRoad=rf::normalized(V3{station.approach.x-station.entrance.x,0.f,station.approach.z-station.entrance.z});
    const auto right=rf::cross(up,toRoad);
    constexpr float front=4.47f,half=4.90f,height=3.80f;
    auto door=station.entrance+toRoad*front;
    door.y=art.pavingGrid.elevation(city,door)+.08f;
    auto origin=station.entrance;
    origin.y=door.y;
    const StationFrame lobby{origin,toRoad,right,std::atan2(toRoad.x,toRoad.z)};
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
        .streetAccess=MapStreetAccess{door,curb},.roofHeight=height+.12f});

    // Keep the concourse at street level. The pedestrian route crosses
    // the plaza to a single entrance between the lift and the first flight.
    const auto& access=station.access;
    const auto landing=access.foot-access.axis*1.32f;
    const auto across=rf::cross(up,access.axis);
    const float toward=std::copysign(1.f,rf::dot(origin-landing,across));
    const auto threshold=landing+across*(toward*RailAccess::halfWidth);
    const float length=rf::flatDistance(origin,threshold);
    if (length>.1f) {
        const auto axis=rf::normalized(V3{threshold.x-origin.x,0,threshold.z-origin.z});
        const Parcel walk{(origin+threshold)*.5f,axis,rf::cross(up,axis),3.48f,length};
        paveStreetAccess(art,city,Frontage{{threshold,origin},walk},PlazaTerrazzo,true);
    }
    const float yaw=std::atan2(access.axis.x,access.axis.z);
    const auto slab=access.foot-access.axis*(RailAccess::rear*.5f);
    art.cube(MetroTile,slab-up*.28f,{RailAccess::halfWidth*2,.56f,RailAccess::rear},ivory,yaw);
    art.cube(TactilePaving,access.foot-access.axis*.40f+up*.012f,{3.77f,.024f,.32f},tactile,yaw);

    art.cube(PlazaTerrazzo,lobby.at(0,-.55f,0),{half*2,1.1f,front*2},ivory,lobby.yaw);
    art.cube(StandingSeamRoof,lobby.at(0,height,0),{half*2+.63f,.24f,front*2+.63f},ivory,lobby.yaw);
    art.art.rainCover.addRoof(lobby.at(0,height+.12f,0),toRoad*(front+.315f),right*(half+.315f));
    for (float flank:{-1.f,1.f}) {
        for (float z:{-front+.31f,front-.31f}) {
            const auto post=lobby.at(flank*(half-.21f),height*.5f,z);
            art.cube(MetroSteel,post,{.22f,height,.29f},steel,lobby.yaw);
            art.obstacle(post,{.22f,height,.29f},lobby.yaw);
            art.cube(ChampagneAlloy,post+toRoad*.159f,{.16f,height,.055f},ivory,lobby.yaw);
        }
        // Live panels and intercoms are fixed to the front columns, outside
        // the passage between the lift, steps and platform information board.
        const float edge=flank*(half-.21f);
        const auto help=lobby.at(edge,1.37f,front-.066f);
        art.cube(MetroSteel,help,{.32f,.92f,.165f},accent,lobby.yaw);
        art.cube(CoolDiffuser,help+up*.225f+toRoad*.099f,{.23f,.23f,.043f},ivory,lobby.yaw);
        art.cube(SignYellow,help-up*.24f+toRoad*.105f,{.13f,.13f,.055f},tactile,lobby.yaw);
        for (float y:{-.04f,.021f,.086f})
            art.cube(Charcoal,help+up*y+toRoad*.091f,{.198f,.023f,.031f},steel,lobby.yaw);
        art.cube(MetroSteel,lobby.at(edge,.285f,front-.31f),{.36f,.55f,.42f},accent,lobby.yaw);
        for (float y:{.25f,.40f})
            art.cube(ChampagneAlloy,lobby.at(edge,y,front-.089f),{.32f,.047f,.056f},ivory,lobby.yaw);
        art.beam(MetroSteel,lobby.at(edge,2.31f,front-.31f),
            lobby.at(edge,3.72f,front-1.75f),.137f,.15f,steel);
        art.cube(NeutralDiffuser,lobby.at(flank*2.35f,3.54f,0),{.082f,.082f,7.44f},ivory,lobby.yaw);
        lamp(art,lobby.at(flank*2.35f,3.44f,.33f),330.f,7.f,3920.f);
    }
    art.rounded(AnodizedTrim,lobby.at(0,3.34f,front+.10f),{half*2+.55f,.81f,.40f},accent,lobby.yaw);
    nameplate(art,lobby.at(0,3.34f,front+.38f),toRoad,station.name,half*2.f,.68f);
    art.cube(WarmDiffuser,lobby.at(0,2.91f,front+.22f),{half*2,.059f,.07f},ivory,lobby.yaw);
    for (float side:{-1.f,1.f}) {
        const auto hook=lobby.at(side*2.35f,3.62f,0);
        art.cube(MetroSteel,hook,{.14f,.155f,7.44f},steel,lobby.yaw);
    }

    // Keep the route map and poster against the side away from the access path.
    const float sign=rf::dot(landing-origin,right)<0.f?1.f:-1.f;
    const auto board=lobby.at(sign*2.63f,1.48f,1.22f);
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
    art.obstacle(board,{3.77f,2.82f,.42f},lobby.yaw);
    const auto ad=lobby.at(sign*2.63f,1.51f,-front+.32f);
    plazaDisplay(art,ad,toRoad,flagship?4.f:3.72f,approach.street,true);
    art.cube(MetroConcrete,ad-up*1.28f,{3.68f,.55f,.37f},ivory,lobby.yaw);
    art.obstacle(ad,{3.98f,2.92f,.37f},lobby.yaw);
    for (float edge:{-1.6f,1.6f})
        art.cube(AnodizedTrim,ad+right*edge+up*1.57f,{.086f,1.25f,.095f},steel,lobby.yaw);
    nameplate(art,ad+up*1.42f+toRoad*.10f,toRoad,"METRO  /  EVERY 5 MIN",4.10f,.50f);
}

void station(Art& art,const CityLayout& city,const RailStation& site,unsigned id) {
    const auto axis=site.forward;
    const auto side=rf::cross(up,axis);
    const StationFrame frame{site.center,axis,side,std::atan2(axis.x,axis.z)};
    constexpr float width=3.46f,halfLength=Railway::platformHalfLength;
    const bool flagship=id==unsigned(RailStop::Central) || id==unsigned(RailStop::Airport);
    const auto accent=stationColors[id];
    const auto& access=site.access;
    const auto rear=access.foot-access.axis*RailAccess::rear;
    const float from=rf::dot(rear-site.center,axis),to=rf::dot(access.top-site.center,axis);
    const float first=std::min(from,to),last=std::max(from,to);
    constexpr float floor=1.006f;
    const auto platform=[&](float x0,float x1,float z0,float z1) {
        art.cube(MetroConcrete,frame.at((x0+x1)*.5f,.47f,(z0+z1)*.5f),{x1-x0,1.03f,z1-z0},steel,frame.yaw);
        const auto vertex=[&](float x,float z) { return gfx::Vertex{frame.at(x,floor,z),up,ivory,x/2.5f,z/2.5f}; };
        art.bucket[MetroTile].smoothQuad(vertex(x0,z0),vertex(x0,z1),vertex(x1,z1),vertex(x1,z0));
    };
    // Match the opening through the running deck exactly. Keep the two
    // continuous 1.46 m edge walks and their full-length tactile strips.
    platform(-width,width,-halfLength,first);
    platform(-width,width,last,halfLength);
    platform(-width,-RailAccess::halfWidth,first,last);
    platform(RailAccess::halfWidth,width,first,last);
    const float length=rf::flatDistance(access.top,access.lift)-liftHalf;
    const auto edge=access.top-access.axis*(length*.5f);
    art.cube(TactilePaving,access.top+access.axis*.45f+up*.012f,{3.77f,.024f,.32f},tactile,frame.yaw);
    for (float flank:{-1.f,1.f}) {
        const auto barrier=edge+side*(flank*(RailAccess::halfWidth+.025f));
        art.cube(DisplayGlass,barrier+up*.56f,{.025f,1.12f,length},ivory,frame.yaw);
        art.cube(AnodizedTrim,barrier+up*1.12f,{.077f,.084f,length},accent,frame.yaw);
        const unsigned panels=unsigned(std::ceil(length/2.10f));
        for (unsigned i=0;i<=panels;++i) {
            const auto post=barrier+access.axis*((float(i)/float(panels)-.5f)*length);
            art.cube(MetroSteel,post+up*.55f,{.060f,1.1f,.062f},steel,frame.yaw);
        }
        art.cube(TactilePaving,frame.at(flank*3.13f,1.024f,0),{.46f,.028f,115.7f},tactile,frame.yaw);
        for (float z:{-44.f,-17.f,21.f,45.f}) {
            if (z>first-3.5f && z<last+3.5f) continue;
            const auto center=frame.at(flank*1.89f,1.56f,z);
            art.rounded(Boardwalk,center,{.51f,.135f,2.45f},ivory,frame.yaw);
            art.cube(AnodizedTrim,center-up*.27f,{.39f,.50f,1.91f},steel,frame.yaw);
            art.cube(Boardwalk,center+side*(flank*.24f)+up*.37f,{.062f,.43f,2.45f},ivory,frame.yaw);
        }
        for (float z:{-49.f,49.f}) {
            if (z>first-3.f && z<last+3.f) continue;
            const auto plate=frame.at(flank*2.65f,3.2f,z);
            nameplate(art,plate,side*flank,site.name,flagship?10.7f:7.80f,.80f);
            art.beam(BridgeSteel,plate-up*2.17f,plate-up*.35f,.13f,.20f,steel);
        }
    }
    canopy(art,frame,site,flagship,accent);
    accessFlights(art,access,accent);
    liftShaft(art,access,accent);
    headhouse(art,city,site,flagship,accent);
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
