#pragma once

#include "architecture.hpp"
#include "city_queue.hpp"
#include "harbor_parks.hpp"
#include "industrial.hpp"
#include "sign_atlas.hpp"
#include "skyline_windows.hpp"

namespace relay::scenery::southhaven {

inline constexpr std::string_view tenants[][6]{
    {"PELAGIC FOODS","TIDEWATER OILS","SEA SALT CO","HARBOR PAPER","KELP WORKS","NORTH REEF FOODS"},
    {"KITE MARINE","SEAMARK MOTORS","DELTA TURBINES","DRYDOCK 7","NAUTILUS FAB","SHIPYARD TOOLS"},
    {"BELL CASTING","CAPE ALLOYS","FOUR RIVERS","RIVET STEEL","ARGO METALS","WESTERN FORGE"},
    {"DEEPWATER CARGO","TRANSIT CO","SOUTHERN MAIL","PORT LOGISTICS","FATHOM FREIGHT","NIGHTHAUL"},
    {"POLAR STORAGE","QUAY SUPPLY","FROST LINE","BAY ICE","TIDAL COLD CHAIN","BLUE BOX"},
    {"BULK TERMINAL","STONE AND SONS","BAY GRAIN","NORTHERN MALT","MARINER FEED","SALT MILLS"},
    {"THE MARINER","JETTY HOTEL","TIDE HOUSE","ANCHOR INN","HOTEL VEGA","THE WAVE"}
};
static_assert(std::size(tenants)==unsigned(Use::Count));

inline void brand(Art& a,float width,float depth,float height,Color accent,std::string_view tenant,bool hotel) {
    const float span=std::min(width*.79f,hotel?23.f:19.f);
    const V3 c{0,height,depth*.5f+.31f};
    a.cube(SignHousing,c,{span,.107f*span+.42f,.37f},navy);
    a.cube(White,c+V3{0,-.0535f*span-.16f,.19f},{span,.119f,.08f},accent);
    for (float dx:{-.448f,-.413f})
        a.beam(White,c+V3{(dx-.011f)*span,-.036f*span,.23f},
            c+V3{(dx+.011f)*span,.036f*span,.23f},.018f*span,.091f,accent);
    const float size=std::min(.798f*span/relay::art::signWidth(tenant),span*.0115f);
    lettering(a,BacklitSign,tenant,c+V3{.046f*span,0,.202f},west,rise,size,chalk);
}

// The same cylinders and gallery span form the long-range silhouette.
// Small valves, walkways and pipes stream in separately.
inline void grainBattery(Art& a,const Parcel& lot,float roof,unsigned tile,bool detail) {
    const float pitch=std::min(6.6f,lot.width*.195f),z=-lot.depth*.14f;
    const float crown=roof+lot.width*.33f;
    if (detail) {
        for (float side:{-.51f,.51f}) {
            a.cube(White,{0,crown+2.63f,z+side*2.15f},{3.47f*pitch,.073f,.073f},ochre);
            for (int k=-5;k<=5;++k)
                a.cube(White,{k*.341f*pitch,crown+2.1f,z+side*2.15f},{.063f,1.04f,.063f},ochre);
        }
        for (float n:{-1.5f,-.5f,.5f,1.5f}) {
            const float x=n*pitch;
            for (float y:{1.23f,2.38f})
                a.cyl(WestAlloy,{x,crown-y,z},{pitch*.968f,.16f,pitch*.968f},teal);
            a.pipe(Galvanized,std::array{V3{x,crown+.3f,z},V3{x,crown+.3f,z+pitch*.54f},
                V3{x,roof+.1f,z+pitch*.54f}},.127f);
        }
        return;
    }
    MeshBuilder proxy;
    for (float n:{-1.5f,-.5f,.5f,1.5f}) {
        const V3 body{n*pitch,(crown+roof)*.5f,z},size{pitch*.94f,crown-roof,pitch*.94f};
        a.cyl(PressedSteel,body,size,chalk);
        a.cyl(Galvanized,{body.x,crown,z},{pitch*.963f,.25f,pitch*.963f});
        proxy.add(a.cylinder,rf::compose(body,{},size),{.56f,.59f,.61f,1});
    }
    const V3 bridge{0,crown+.85f,z},span{pitch*3.53f,1.5f,2.17f};
    a.cube(FreightRibs,bridge,span,teal);
    proxy.box(a.box,bridge,span,teal);
    const V3 lift{-2.19f*pitch,(roof+crown)*.5f+2.03f,z},box{pitch*.27f,crown-roof+4.06f,4.14f};
    a.cube(FreightRibs,lift,box,chalk);
    proxy.box(a.box,lift,box,chalk);
    a.cube(AmberLamp,lift+rise*(.5f*box.y+.13f),{.27f,.26f,.27f},enamel);
    a.cube(BridgeSteel,{lift.x+pitch*.28f,crown+1.16f,z},{.57f*pitch,.71f,1.69f});
    clearSkylineWindowUvs(proxy.vertices);
    a.buildingSilhouette(tile,false).add(proxy.vertices,objectBasis(lot.center,std::atan2(lot.front.x,lot.front.z)));
}

// A loading dock has a broad opaque wall, a narrow strip of daylight and
// separate doors. An office window atlas would light the entire shed at night.
inline void freightSilhouette(Art& a,const Site& site,const BuildingDesign& design,Color accent,unsigned tile) {
    const auto& p=site.lot;
    const float w=p.width,d=p.depth,h=design.height();
    MeshBuilder proxy;
    proxy.box(a.box,{0,(h-design.foundation)*.5f,0},{w,h+design.foundation,d},colored(design.color,.63f));
    proxy.box(a.box,{0,h+.075f,0},{w+.55f,.29f,d+.55f},{.26f,.31f,.34f,1});
    proxy.box(a.box,{0,h-2.02f,0},{w+.09f,1.26f,d+.09f},colored(accent,.72f));
    proxy.box(a.box,{0,h*.56f,0},{w+.07f,h*.126f,d*.86f},{.093f,.19f,.24f,1});
    const int doors=std::max(2,int(w/6.62f));
    for (int j=0;j<doors;++j) {
        const float x=(w-2.f)/doors*(float(j)-.5f*(doors-1));
        const V3 start{x-2.19f,.37f,.5f*d+.33f},across{4.38f,0,0},up{0,4.98f,0};
        proxy.quad(start,start+across,start+across+up,start+up,{.25f,.31f,.36f,1},north);
    }
    if (site.use==Use::ColdStore) for (float side:{-.22f,.22f})
        proxy.box(a.box,{side*w,h+.95f,-.2f*d},{4.24f,1.51f,3.8f},{.54f,.58f,.57f,1});
    clearSkylineWindowUvs(proxy.vertices);
    a.buildingSilhouette(tile,false).add(proxy.vertices,objectBasis(p.center,std::atan2(p.front.x,p.front.z)));
}

inline void freightHall(Art& a,const Site& site,const BuildingDesign& design,Color accent,bool detail) {
    const auto& plot=site.lot;
    const float w=plot.width,d=plot.depth,h=design.height(),face=d*.50f;
    const bool chilled=site.use==Use::ColdStore;
    if (!detail) {
        const V3 extent{w,h+design.foundation,d},center{0,.5f*(h-design.foundation),0};
        a.obstacle(center,extent);
        a.cube(BoardConcrete,{0,.5f*(2.2f-design.foundation),0},{w,2.2f+design.foundation,d},chalk);
        a.cube(chilled?NorthEnamel:FreightRibs,{0,.5f*h+1.10f,0},{w-.035f,h-2.2f,d-.035f},design.color);
        a.cube(White,{0,h-2.02f,0},{w+.09f,1.26f,d+.09f},accent);
        a.cube(StandingSeamRoof,{0,h+.075f,0},{w+.55f,.29f,d+.55f});
        if (chilled) for (float side:{-.22f,.22f}) {
            const V3 housing{side*w,h+.95f,-.2f*d};
            a.cube(PressedSteel,housing,{4.24f,1.51f,3.8f},chalk);
            for (float x:{-.98f,.98f}) {
                a.cyl(Charcoal,housing+V3{x,.76f,0},{1.68f,.12f,1.68f});
                a.cyl(Galvanized,housing+V3{x,.84f,0},{.52f,.14f,.52f});
            }
            a.cube(FreightRibs,housing+north*1.91f,{3.94f,1.25f,.045f},teal);
        }
        for (float s:{-1.f,1.f}) {
            a.cube(Glass,{s*w*.5f,h*.56f,0},{.071f,h*.126f,d*.86f},{.73f,.84f,.92f,1});
            a.art.opaqueFacades.push_back({{s*w*.50f,0,s*d*.5f},{0,0,-s*d},{0,h,0},{s,0,0}});
        }
        a.art.opaqueFacades.push_back({{-w*.5f,0,face},{w,0,0},{0,h,0},north});
        const int doors=std::max(2,int(w/6.62f));
        const float spacing=(w-2.f)/doors;
        for (int j=0;j<doors;++j) {
            const float x=spacing*(float(j)-.5f*(doors-1));
            const V3 p{x,2.86f,face};
            a.cube(Charcoal,p+north*.14f,{4.38f,4.98f,.38f});
            a.cube(PressedSteel,p+north*.348f,{3.89f,4.55f,.06f},chalk);
            a.cube(Glass,p+north*.394f,{3.45f,.69f,.04f},teal);
            a.cube(WestAlloy,p+V3{0,2.62f,.72f},{4.70f,.20f,1.58f});
            a.cube(WarmDiffuser,p+V3{0,2.48f,1.18f},{1.2f,.055f,.19f});
        }
        return;
    }
    const int doors=std::max(2,int(w/6.62f));
    const float spacing=(w-2.f)/doors;
    for (int j=0;j<doors;++j) {
        const float x=spacing*(float(j)-.5f*(doors-1));
        for (float side:{-1.f,1.f}) {
            for (int i=0;i<3;++i)
                a.cube(White,{x+side*2.18f,.39f+i*.41f,face+.3f},{.25f,.40f,.25f},i==1?ink:ochre);
            a.cube(Rubber,{x+side*1.76f,.28f,face+.19f},{.33f,.54f,.39f});
        }
        // Only the close building tier needs the shutter rails and hardware.
        for (float y:{1.18f,1.88f,3.76f})
            a.cube(AnodizedTrim,{x,y,face+.389f},{3.80f,.05f,.068f},ink);
        for (float t:{-1.f,1.f}) {
            a.cube(BridgeSteel,{x+t*.61f,2.86f,face+.42f},{.064f,.72f,.06f},navy);
            a.cube(Galvanized,{x+t*1.35f,1.024f,face+.445f},{.47f,.091f,.138f},ink);
        }
        a.cube(AnodizedTrim,{x+2.18f,1.73f,face+.245f},{.34f,.62f,.34f},ink);
        a.cube(chilled?CoolDiffuser:AmberLamp,{x+2.18f,1.79f,face+.435f},
            {.18f,.18f,.059f},chilled?teal:ochre);
        const auto label=std::to_string(j+1);
        a.cube(White,{x,4.47f,face+.397f},{1.08f,.75f,.05f},navy);
        nameplate(a,{x,4.47f,face+.436f},west,label,.81f,.54f);
    }
    if (chilled) for (float s:{-.24f,.24f}) {
        const V3 box{s*w,h+.98f,-d*.24f};
        a.cube(Galvanized,box,{4.31f,1.74f,2.38f});
        for (int k=-2;k<=2;++k) a.cube(Charcoal,box+V3{0,k*.24f,1.21f},{3.75f,.107f,.06f});
        a.pipe(MarineSteel,std::array{box,box+north*2.2f,box+north*2.2f-rise*1.4f},.13f);
    }
}

inline void waterfrontHotel(Art& a,const Parcel& lot,const BuildingDesign& design,unsigned seed,Color trim,bool detail) {
    const float w=lot.width,z=lot.depth*.5f;
    building(a,w,lot.depth,design,seed,true,detail);
    if (!detail) {
        a.cube(WestAlloy,{0,4.02f,z+1.9f},{w*.68f,.37f,3.98f},trim);
        a.cube(WarmDiffuser,{0,3.8f,z+3.68f},{w*.64f,.064f,.09f},chalk);
        for (float side:{-.28f,.28f}) {
            V3 pier{side*w,1.98f,z+3.45f};
            a.cyl(EastBasalt,pier,{.46f,3.9f,.46f});
            a.obstacle(pier,{.45f,3.9f,.45f});
            for (float y:{.25f,3.63f})
                a.cube(WestAlloy,{pier.x,y,pier.z},{.53f,.24f,.53f},trim);
            a.cube(Galvanized,pier+north*.227f,{.24f,1.74f,.103f},ink);
            a.cube(WarmDiffuser,pier+north*.293f,{.145f,1.56f,.051f},chalk);
        }
        yardLight(a,{0,3.73f,z+2.f},{0,-1,.28f},13.f);
    } else for (int k=2;k<design.floors;++k) {
        const float y=BuildingDesign::base+k*design.floorHeight;
        for (float s:{-.33f,.33f}) {
            a.cube(HonedConcrete,{s*w,y,z+.59f},{w*.29f,.22f,1.34f},chalk);
            a.cube(SatinGlass,{s*w,y+.64f,z+1.18f},{w*.28f,1.04f,.047f},teal);
            a.cube(WestAlloy,{s*w,y+1.18f,z+1.18f},{w*.287f,.073f,.069f});
        }
    }
}

inline void industry(Art& a,const CityLayout& city,Parcels& lots) {
    auto parks=reserveGardens(city,lots);
    const auto sites=portSites(city,lots);
    const auto& render=[&](Site site) {
        const auto& p=site.lot;
        const auto seed=site.seed;
        const bool hotel=site.use==Use::Hotel,grain=site.use==Use::Silo;
        const bool shed=site.use==Use::ColdStore || site.use==Use::Distribution || grain;
        const auto kind=site.use==Use::Foundry?0u:site.use==Use::Fabrication?1u:site.use==Use::Processing?2u:3u;
        auto spec=industrialPlants[kind];
        const auto company=unsigned(site.use);
        const auto number=a.art.portBuildings[company]++;
        const auto tenant=tenants[company][number%6u];
        spec.sign={};
        const auto accent=cargo[(seed/233u)%std::size(cargo)];
        const float pitch=hotel?3.54f:shed?9.8f+4.f*random01(seed):spec.height+3.8f*random01(seed);
        const auto paint=shed?Color{.85f,.88f,.89f,1}:spec.color;
        const float tone=rf::mix(.08f,.30f,random01(seed+738u));
        const auto wall=hotel?Color{.97f,.88f,.76f,1}:Color{rf::mix(paint.r,accent.r,tone),
            rf::mix(paint.g,accent.g,tone),rf::mix(paint.b,accent.b,tone),1};
        BuildingDesign design{hotel?BuildingKind::Apartments:BuildingKind::Workshop,wall,
            hotel?int(7+seed%9u):1,pitch,site.foundation,TowerStyle::Standard,hotel?RoofPlan{}:spec.roof};
        design.quarter=Quarter::West;
        design.facadeOrdinal=unsigned(a.art.mapBuildings.size())+1u;
        design.family=hotel?(seed%2u?FacadeFamily::Glass:FacadeFamily::Concrete):FacadeFamily::Industrial;
        const auto tile=a.buildingTile(p.center);
        const float h=design.height();
        const auto appearance=buildingFacadeAppearance(design,seed);
        if (shed) freightSilhouette(a,site,design,accent,tile);
        else addBuildingSilhouette(a,p,design,seed,tile);
        if (!hotel && !shed) addIndustrialSilhouette(a,p,design,spec,tile);
        const bool ad=shed && !grain && seed%3u!=0u;
        if (ad) ++a.art.portAds;
        placeParcel(a,p,SceneryLayer::Buildings,[&] {
            if (hotel) waterfrontHotel(a,p,design,seed,accent,false);
            else if (shed) freightHall(a,site,design,accent,false);
            else buildIndustrialPlant(a,p,design,spec,seed,false);
            if (grain) grainBattery(a,p,h,tile,false);
            brand(a,p.width,p.depth,h-(hotel?2.f:1.88f),accent,tenant,hotel);
            if (ad) rooftopAdvertisement(a,p.width,p.depth,h+.2f,(seed/137u)%adAtlas.size());
        },tile);
        if (!shed) placeParcel(a,p,SceneryLayer::ArchitectureDetail,[&] {
            if (hotel) waterfrontHotel(a,p,design,seed,accent,true);
            else buildIndustrialPlant(a,p,design,spec,seed,true);
        },tile);
        if (shed) {
            const auto trim=[&a,site,design,tile,accent,grain] {
                placeParcel(a,site.lot,SceneryLayer::ArchitectureDetail,[&] {
                    freightHall(a,site,design,accent,true);
                    if (grain) grainBattery(a,site.lot,design.height(),tile,true);
                },tile);
            };
            if (a.deferred) a.deferred->add(p.center,trim);
            else trim();
        }
        const auto door=site.entry.door,curb=site.entry.sidewalk;
        const Parcel walk{(door+curb)*.5f,p.front,p.right,hotel?6.4f:3.4f,rf::flatDistance(door,curb)};
        if (!port::paved(walk.center.x,walk.center.z) || std::abs(door.y-curb.y)>.3f)
            paveStreetAccess(a,city,{site.entry,walk},hotel?PlazaTerrazzo:CityWalk,true);
        a.art.mapBuildings.push_back({.center=p.center,.front=p.front,.right=p.right,
            .halfWidth=p.width*.5f,.halfDepth=p.depth*.5f,.landmark=true,.rearWing={},.sourceStreet=site.street,
            .streetAccess=site.entry,.industrial=!hotel,.facadeSeed=appearance.seed,
            .facadeFamily=design.family,.roofHeight=h,.facadeFinish=unsigned(appearance.atlas)});
        a.art.reflectionBoxes.push_back({p.center+rise*(h*.5f),{p.width*.5f,h*.5f,p.depth*.5f},
            std::atan2(p.front.x,p.front.z),colored(appearance.color,hotel?.53f:.41f),hotel?.43f:.17f});
        ++a.art.buildings;
        ++a.art.outerBuildings;
        ++a.art.buildingRoofForms[unsigned(design.roof.form)];
    };
    unsigned pending=0;
    for (const auto& site:sites) {
        render(site);
        if (++pending%20u==0 && a.deferred) a.finishClusters();
    }
    for (unsigned i=0;i<parks.size();++i) harborPark(a,parks[i],i);
}

} // namespace relay::scenery::southhaven
