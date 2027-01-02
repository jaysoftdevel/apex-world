#include "airport_art.hpp"
#include "entries.hpp"

#include <algorithm>

namespace relay::scenery {
namespace {

using namespace airfield;
using airport::Business;

struct FrontageStyle {
    Finish wall,trim;
    Color facade,canopy;
    float floorHeight,bayWidth,canopyWidth,lightTemperature;
};

FrontageStyle styleFor(const airport::BusinessSite& site) {
    switch (site.use) {
    case Business::Hotel:
        if (site.floors>6u) return {FoundryStone,CopperPanel,{.91f,.82f,.62f,1},{.51f,.68f,.57f,1},
            3.64f,4.7f,30.f,2950.f};
        return {RibbedConcrete,AnodizedTrim,{.67f,.77f,.81f,1},{.36f,.55f,.61f,1},
            3.40f,4.25f,22.f,3450.f};
    case Business::Motel: return {HonedConcrete,StandingSeamRoof,{.73f,.52f,.40f,1},{.39f,.50f,.51f,1},
        3.27f,5.15f,10.f,3350.f};
    case Business::Rental: return {PressedSteel,AnodizedTrim,{.63f,.73f,.75f,1},{.26f,.62f,.60f,1},
        5.35f,8.f,24.f,4200.f};
    case Business::Shops: return {ChampagneAlloy,MarineSteel,{.83f,.66f,.49f,1},{.40f,.54f,.56f,1},
        4.77f,8.5f,19.f,3650.f};
    }
    return {};
}

void airportBusiness(Art& a,const airport::BusinessSite& site,unsigned index) {
    const auto trim=styleFor(site);
    const auto& bounds=site.building;
    const auto middle=bounds.center();
    const float height=trim.floorHeight*float(site.floors);
    boxWithCollision(a,trim.wall,point(middle.x,middle.z,height*.5f),{bounds.width(),height,bounds.depth()},trim.facade);
    a.rounded(trim.trim,point(middle.x,middle.z,height+.14f),
        {bounds.width()+.9f,.38f,bounds.depth()+1.1f},trim.canopy);
    if (site.use==Business::Hotel) {
        a.rounded(RibbedConcrete,point(middle.x,middle.z-4.f,height+1.32f),
            {bounds.width()*.56f,2.4f,bounds.depth()*.54f},trim.facade);
        a.cube(SpandrelGlass,point(middle.x,middle.z-4.f,height+2.58f),
            {bounds.width()*.57f,.23f,bounds.depth()*.55f});
    }
    if (site.use==Business::Rental) {
        // The sealed rear workshop uses a concrete wall with a clerestory.
        constexpr auto finish=FacadeIndustrialB;
        const FacadeUV uv(finish,38151u);
        const auto left=point(bounds.east-.55f,bounds.south-.026f,.28f);
        const auto right=point(bounds.west+.55f,bounds.south-.026f,.28f);
        const auto rise=up*(height-.55f);
        const auto normal=north*-1.f;
        const float u=uv.u(std::round(bounds.width()/6.8f)),v=uv.v(1.f);
        a.bucket[finish].smoothQuad({left,normal,trim.facade,uv.u(),uv.v()},
            {right,normal,trim.facade,u,uv.v()},{right+rise,normal,trim.facade,u,v},
            {left+rise,normal,trim.facade,uv.u(),v});
    }

    const auto windows=[&](float width,V3 face,V3 along,float yaw,unsigned row) {
        const unsigned bays=std::max(1u,unsigned(width/trim.bayWidth));
        const float spacing=width/float(bays);
        for (unsigned bay=0;bay<bays;++bay) {
            const float dx=(float(bay)+.5f)*spacing-width*.5f;
            if (!row && yaw==0.f && std::abs(dx)<4.4f) continue;
            const auto glass=face+along*dx;
            const float w=spacing*(row?.68f:.82f),h=trim.floorHeight*(row?.62f:.67f);
            const auto outward=rf::rotate(north,yaw);
            a.cube(trim.trim,glass,{w+.15f,h+.16f,.18f},trim.canopy,yaw);
            const bool lit=(bay*37u+row*13u+index*17u+unsigned(yaw!=0.f)*3u)%11u<4u;
            a.cube(lit?WarmWindow:Glass,glass+outward*.101f,{w,h,.044f},
                lit?warm:Color{.55f,.68f,.72f,1.f},yaw);
            a.cube(AnodizedTrim,glass+outward*.134f,{.072f,h,.020f},trim.canopy,yaw);
        }
    };
    for (unsigned level=0;level<site.floors;++level) {
        const float y=(float(level)+.50f)*trim.floorHeight+.13f;
        windows(bounds.width()-2.f,point(middle.x,bounds.north+.04f,y),east,0.f,level);
        if (site.use!=Business::Rental)
            windows(bounds.width()-2.f,point(middle.x,bounds.south-.04f,y),east,rf::pi,level);
        windows(bounds.depth()-2.f,point(bounds.west-.04f,middle.z,y),north,-rf::pi*.5f,level);
        windows(bounds.depth()-2.f,point(bounds.east+.04f,middle.z,y),north,rf::pi*.5f,level);
    }

    const bool driveThrough=site.hasDriveThrough();
    const float canopyY=driveThrough?5.04f:trim.floorHeight+.33f;
    const float width=trim.canopyWidth,front=bounds.north;
    const float pavementEdge=driveThrough?airport::hotelDriveZ-airport::hotelDriveHalfWidth-1.f:
        airport::publicParkingZ-8.6f;
    surface(a,CityWalk,{bounds.west,front,bounds.east,pavementEdge},
        airport::grade+.078f,concrete);
    const float roofEdge=driveThrough?airport::hotelDriveZ+airport::hotelDriveHalfWidth+1.23f:front+6.53f;
    coverRoof(a,point(middle.x,(front+roofEdge)*.5f,canopyY+.275f),width,roofEdge-front);
    a.rounded(trim.trim,point(middle.x,(front+roofEdge)*.5f,canopyY),{width,.55f,roofEdge-front},trim.canopy);
    for (float side:{-1.f,1.f}) {
        const auto column=[&](float z) {
            boxWithCollision(a,FoundryStone,point(middle.x+side*(width*.5f-.65f),z,canopyY*.5f),
                {.50f,canopyY,.58f},trim.facade);
        };
        column(driveThrough?pavementEdge+.35f:front+5.23f);
        if (driveThrough) column(roofEdge-.27f);
        const auto glass=point(middle.x+side*1.04f,front+.16f,1.52f);
        a.rounded(AnodizedTrim,glass,{2.f,3.04f,.25f},trim.canopy);
        a.cube(DisplayGlass,glass+north*.139f,{1.84f,2.89f,.045f});
        a.cube(AnodizedTrim,glass+V3{0,-1.23f,.182f},{1.83f,.21f,.083f},steel);
        a.cube(White,glass+V3{0,-.045f,.177f},{1.79f,.077f,.033f},trim.canopy);
        const auto pull=glass+V3{-.71f*side,-.30f,.265f};
        a.cube(Galvanized,pull,{.056f,.74f,.063f},white);
        for (float dy:{-.29f,.29f})
            a.cube(AnodizedTrim,pull+V3{0,dy,-.062f},{.071f,.054f,.132f},dark);
        const auto sconce=point(middle.x+side*2.47f,front+.16f,2.02f);
        a.cube(AnodizedTrim,sconce,{.29f,1.4f,.334f},trim.canopy);
        a.cube(WarmDiffuser,sconce+north*.167f,{.16f,1.19f,.047f},warm);
        downlight(a,point(middle.x+side*width*.26f,driveThrough?airport::hotelDriveZ:front+4.62f,canopyY-.29f),
            3.7f,1500.f,16.f,trim.lightTemperature);
    }
    sign(a,site.name,point(middle.x,roofEdge+.022f,canopyY+.28f),width,.91f,.104f,false);
    if (driveThrough) {
        sign(a,"GUEST DROP-OFF",point(middle.x+width*.50f-.01f,front+3.05f,canopyY-.92f),
            2.92f,.62f,.063f,false);
        for (const float side:{-1.f,1.f}) {
            const auto base=point(middle.x+side*(width*.5f+3.0f),pavementEdge-.55f,.08f);
            boxWithCollision(a,AnodizedTrim,base+up*.61f,{.16f,1.23f,.16f},steel);
            sign(a,side>0.f?"ENTER":"EXIT",base+up*1.36f,1.70f,.47f,.048f,false);
        }
    }

    if (site.use==Business::Rental) {
        for (float x=bounds.west+3.6f;x<bounds.east-2.f;x+=3.13f) {
            if (std::abs(x-middle.x)<width*.5f+3.f) continue;
            const float z=airport::publicParkingZ-13.f;
            stripe(a,x-1.56f,z,.09f,5.4f,white,airport::grade+.106f);
            a.art.parkingBays.push_back({point(x,z,.079f),north,3.13f,5.3f,
                51079u+unsigned(x)*13u+index*177u,false});
        }
        parkingEntry(a,point(bounds.west-2.0f,airport::publicParkingZ-10.7f,.08f),north,"RENTALS");
    }
    if (site.use==Business::Shops) {
        constexpr std::array names{"TRAVEL GOODS","COFFEE AND BAKERY","GLASSPORT MARKET"};
        for (unsigned unit=0;unit<names.size();++unit) {
            const float x=bounds.west+(float(unit)+.5f)*bounds.width()/float(names.size());
            sign(a,names[unit],point(x,front+.34f,trim.floorHeight-.53f),17.f,.72f,.075f,false);
        }
    }
    a.art.mapBuildings.push_back({.center=point(middle.x,middle.z),.front=north,.right=east,
        .halfWidth=bounds.width()*.5f,.halfDepth=bounds.depth()*.5f,.landmark=true,.rearWing={},
        .streetAccess=MapStreetAccess{point(middle.x,front+.21f,.08f),{}}});
    a.flush(SceneryLayer::Buildings);
}

} // namespace

void airportBusinesses(Art& a) {
    for (unsigned i=0;i<airport::businesses.size();++i) airportBusiness(a,airport::businesses[i],i);
}

} // namespace relay::scenery
