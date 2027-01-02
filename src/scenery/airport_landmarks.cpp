#include "airport_art.hpp"

#include <cmath>

namespace relay::scenery {
namespace {
using namespace airfield;
constexpr Color bronze{.66f,.44f,.24f,1.f},silver{.65f,.73f,.78f,1.f},ivory{.90f,.83f,.69f,1.f};

void bench(Art& a,V3 foot,float yaw) {
    a.rounded(Boardwalk,foot+up*.53f,{2.22f,.13f,.61f},ivory,yaw);
    const auto right=rf::rotate(east,yaw),front=rf::rotate(north,yaw);
    a.rounded(Boardwalk,foot-front*.24f+up*.83f,{2.22f,.29f,.07f},ivory,yaw);
    for (float side:{-1.f,1.f}) {
        const auto post=foot+right*(side*.84f);
        a.beam(AnodizedTrim,post,post+up*.47f,.12f,.36f,dark);
        a.beam(AnodizedTrim,post-front*.25f+up*.52f,post-front*.25f+up*.96f,.065f,.071f,dark);
    }
    a.obstacle(foot+up*.36f,{2.23f,.71f,.64f},yaw);
}

void compass(Art& a) {
    constexpr auto center=airport::compassPlaza;
    const auto base=point(center.x,center.z,.09f);
    a.cyl(LimeRender,base-up*.035f,{34.f,.18f,34.f},ivory);
    a.cyl(FoundryStone,base+up*.26f,{9.2f,.56f,9.2f},concrete);
    a.cyl(OxidizedZinc,base+up*.56f,{7.55f,.14f,7.55f},silver);
    a.obstacle(base+up*.26f,{6.5f,.56f,6.5f});
    for (unsigned index=0;index<4;++index) {
        const float angle=float(index)*rf::pi*.5f;
        const auto direction=rf::rotate(north,angle),across=rf::rotate(east,angle);
        const auto tile=base+up*.69f;
        auto& mesh=a.bucket[CopperPanel];
        mesh.triangle(tile+direction*3.48f,tile+across*.42f+direction*.75f,tile-across*.42f+direction*.75f,bronze,up);
        lettering(a,SignBlack,std::array{"N","E","S","W"}[index],tile+direction*2.52f,
            across,direction,.12f,white);
        const auto seat=base+rf::rotate(north,angle+.7854f)*12.3f;
        bench(a,seat,-angle+.7854f);
        scenicSpot(a,base+direction*5.2f+up*.14f,base+up*7.9f,1580.f,24.f,index%2u?4400.f:3550.f);
    }
    const V3 hub=base+up*7.7f;
    a.beam(BridgeSteel,base+up*.61f,hub,.50f,.74f,silver);
    for (unsigned ring=0;ring<2;++ring) {
        std::array<V3,65> oval;
        const auto axis=rf::rotate(east,(float(ring)-.5f)*1.48f);
        for (unsigned vertex=0;vertex<oval.size();++vertex) {
            const float angle=2.f*rf::pi*float(vertex)/float(oval.size()-1u);
            oval[vertex]=hub+axis*(5.32f*std::cos(angle))+up*(4.4f*std::sin(angle))+
                north*(.61f*std::sin(angle));
        }
        a.pipe(ring?AnodizedTrim:CopperPanel,oval,.17f,ring?silver:bronze);
        for (auto& vertex:oval) vertex+=north*.158f;
        a.pipe(InteriorCool,oval,.034f,white);
    }
    sign(a,"COMPASS PLAZA",base+V3{0,1.12f,5.17f},5.12f,.71f,.074f,false);
    a.art.mapBuildings.push_back({.center=base,.front=north,.right=east,.halfWidth=3.7f,.halfDepth=3.7f,
        .landmark=true,.rearWing={},.streetAccess=MapStreetAccess{base+north*5.44f,{}}});
    a.flush(SceneryLayer::Buildings);
}

void galleryBeacon(Art& a,V3 foot) {
    a.cyl(LimeRender,foot+up*.21f,{6.30f,.44f,6.30f},ivory);
    a.obstacle(foot+up*.24f,{4.48f,.49f,4.48f});
    for (float side:{-1.f,1.f}) {
        const auto base=foot+V3{side*1.94f,.42f,0.f};
        const auto elbow=foot+V3{side*1.11f,14.f,.56f};
        const auto tip=foot+V3{side*4.22f,25.6f,-.79f};
        a.beam(AnodizedTrim,base,elbow,1.08f,1.0f,silver);
        a.beam(AnodizedTrim,elbow,tip,.72f,.89f,steel);
        a.beam(InteriorCool,elbow+north*.54f,tip+north*.47f,.12f,.09f,white);
        a.obstacle(base+up*3.0f,{1.14f,6.0f,1.10f});
        scenicSpot(a,foot+V3{side*3.55f,.34f,1.94f},elbow,2230.f,34.f,3780.f);
    }
    a.beam(BridgeSteel,foot+V3{-1.18f,13.7f,.56f},foot+V3{1.18f,13.7f,.56f},.39f,.48f,silver);
    sign(a,"AVIATION GALLERY",foot+V3{0,3.55f,.56f},4.06f,.87f,.089f,false);
    a.flush(SceneryLayer::Buildings);
}

void gallery(Art& a) {
    constexpr auto area=airport::aviationGallery;
    constexpr auto center=area.center();
    constexpr float front=area.north;
    const auto foot=point(center.x,center.z);
    surface(a,AirportTerrazzo,airport::galleryForecourt,airport::grade+.092f,ivory);
    boxWithCollision(a,FoundryStone,foot+up*2.54f-north*9.5f,{area.width(),5.08f,area.depth()-19.f},concrete);
    a.rounded(InteriorWarm,point(center.x,front-10.1f,2.52f),{area.width()-4.f,4.92f,.37f},warm);
    for (float x=area.west+2.55f;x<area.east;x+=4.2f) {
        a.cube(DisplayGlass,point(x,front-9.78f,2.54f),{4.f,4.88f,.12f},white);
        a.cube(AnodizedTrim,point(x-2.05f,front-9.68f,2.61f),{.10f,5.22f,.24f},dark);
        if (std::abs(x-center.x)>5.f && int(x)%3==0)
            a.cube(InteriorCool,point(x,front-9.57f,1.57f),{2.8f,1.45f,.13f},blue);
    }
    for (const float side:{-1.f,1.f}) {
        const float x=center.x+side*(area.width()*.5f-3.1f);
        for (float z:{front-5.f,front+7.f}) {
            const auto base=point(x,z,.1f);
            a.beam(BridgeSteel,base,base+V3{-side*1.6f,7.3f,1.1f},.41f,.59f,silver);
            a.obstacle(base+up*2.f,{.61f,4.f,.82f});
        }
        downlight(a,point(center.x+side*21.f,front+1.1f,7.55f),9.2f,2750.f,28.f,4050.f);
    }
    // Twin framed entrance portals under the aviation gallery wing.
    // The backs meet the existing glazed wall at the rear of the forecourt.
    for (float x:{center.x,center.x+32.f}) {
        const float z=front-9.49f;
        a.cube(AnodizedTrim,point(x,z,1.75f),{4.83f,3.48f,.278f},dark);
        for (float side:{-1.f,1.f}) {
            const auto leaf=point(x+side*1.14f,z+.163f,1.69f);
            a.cube(DisplayGlass,leaf,{2.17f,3.05f,.078f},blue);
            a.cube(White,leaf+north*.057f-up*.27f,{2.17f,.08f,.048f},silver);
            a.cube(Galvanized,leaf+V3{-.9f*side,-.44f,.14f},{.073f,.82f,.18f},silver);
            a.cube(WarmDiffuser,point(x+side*2.362f,z+.151f,1.83f),{.059f,3.12f,.064f},ivory);
        }
        sign(a,x==center.x?"GALLERY":"RACE DESK",point(x,z+.20f,3.68f),4.98f,.65f,.071f,false);
    }
    const auto roof=[&](float x,float z) {
        const float span=(x-center.x)/(area.width()*.5f);
        return point(x,z,7.65f+2.25f*span*span+(z-front)*.041f);
    };
    constexpr float eaveWest=area.west-3.f,eaveEast=area.east+3.f;
    constexpr unsigned roofPanels=44;
    for (unsigned panel=0;panel<roofPanels;++panel) {
        const float x=rf::mix(eaveWest,eaveEast,float(panel)/float(roofPanels));
        const float next=rf::mix(eaveWest,eaveEast,float(panel+1u)/float(roofPanels));
        const auto a0=roof(x,area.south),b0=roof(next,area.south);
        const auto b1=roof(next,front+12.f),a1=roof(x,front+12.f);
        const auto thickness=up*.44f;
        roofQuad(a,a0,a1,b1,b0);
        a.bucket[StandingSeamRoof].quad(a0,a1,b1,b0,silver,up);
        auto& eaves=a.bucket[AnodizedTrim];
        eaves.quad(a1,b1,b1-thickness,a1-thickness,silver,north);
        eaves.quad(b0,a0,a0-thickness,b0-thickness,silver,north*-1.f);
        eaves.quad(a0-thickness,b0-thickness,b1-thickness,a1-thickness,ivory,up*-1.f);
        if (panel==0u) eaves.quad(a0,a1,a1-thickness,a0-thickness,silver,east*-1.f);
        if (panel+1u==roofPanels) eaves.quad(b1,b0,b0-thickness,b1-thickness,silver,east);
        a.beam(Galvanized,a0+up*.05f,a1+up*.05f,.043f,.075f,silver);
    }
    sign(a,"GLASSPORT AVIATION GALLERY",point(center.x,front+12.1f,7.92f),23.6f,1.10f,.128f,false);
    sign(a,"CAFE  /  VIEWING TERRACE",point(center.x-33.f,front-9.54f,4.29f),13.f,.86f,.085f,false);
    sign(a,"RACE CHECK-IN",point(center.x+32.f,front+12.1f,8.48f),11.5f,.94f,.108f,false);
    for (float x:{center.x-40.f,center.x-33.f,center.x-26.f}) {
        const auto seat=point(x,front+3.1f,.12f);
        bench(a,seat,0.f);
        const auto table=seat+north*1.58f;
        a.cyl(AnodizedTrim,table+up*.39f,{.19f,.78f,.19f},dark);
        a.cyl(Boardwalk,table+up*.79f,{1.38f,.085f,1.38f},ivory);
        a.obstacle(table+up*.41f,{1.02f,.81f,1.02f});
    }
    for (float x:{area.west-4.f,area.east+4.f}) {
        bench(a,point(x,front+10.f,.12f),0.f);
        scenicSpot(a,point(x,front+16.9f,.22f),point(x,front+4.f,8.3f),2120.f,30.f,4100.f);
    }
    // A wing-shaped public sculpture stands between the cafe and event check-in.
    const auto plinth=point(center.x+16.f,front+11.7f,.24f);
    a.cyl(LimeRender,plinth,{5.2f,.40f,4.65f},concrete);
    a.obstacle(plinth,{3.8f,.42f,3.8f});
    const auto mount=plinth+up*3.84f;
    a.beam(OxidizedZinc,plinth,mount,.48f,.60f,silver);
    for (float side:{-1.f,1.f}) {
        const auto root=mount+east*(side*.42f);
        const auto tip=root+V3{side*7.5f,1.34f,-2.62f};
        const auto hinge=root-north*2.64f;
        const auto ridge=rf::mix(root,tip,.30f)+up*.25f-north*.66f;
        auto& wing=a.bucket[AnodizedTrim];
        wing.triangle(root,ridge,tip,silver);
        wing.triangle(ridge,hinge,tip,silver);
        wing.triangle(tip,hinge,root,steel);
        a.beam(NeutralDiffuser,root,tip,.045f,.055f,white);
        scenicSpot(a,plinth+east*(side*2.85f)+up*.16f,ridge,960.f,16.f,3700.f);
    }
    a.art.mapBuildings.push_back({.center=foot,.front=north,.right=east,.halfWidth=area.width()*.5f,
        .halfDepth=area.depth()*.5f,.landmark=true,.rearWing={},
        .streetAccess=MapStreetAccess{point(center.x,front+12.2f,.10f),{}}});
    a.flush(SceneryLayer::Buildings);
    galleryBeacon(a,point(area.east+7.0f,front-2.f,.10f));
}
}

void airportLandmarks(Art& a) {
    compass(a);
    gallery(a);
}
}
