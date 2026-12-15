#include "airport_art.hpp"

namespace relay::scenery {
namespace {

using namespace airfield;

constexpr auto footprint=airport::parking;
constexpr float halfWidth=footprint.width()*.5f,halfDepth=footprint.depth()*.5f;
constexpr float rampEdge=58.6f,rampEnd=24.f,deckSpacing=3.85f,foot=.048f,slabThickness=.32f;
constexpr unsigned decks=6;

V3 place(float x,float y,float z) {
    return point(footprint.center().x+x,footprint.center().z+z,y);
}

void drivingSlab(Art& a,float west,float east,float south,float north,float y0,float y1,bool raised,bool covered) {
    const auto p=place(west,y0,south),q=place(west,y1,north),r=place(east,y1,north),s=place(east,y0,south);
    const auto normal=rf::normalized(rf::cross(q-p,s-p));
    const auto vertex=[](V3 pos,V3 n) { return gfx::Vertex{pos,n,concrete,pos.x*.23f,pos.z*.23f}; };
    auto& batch=a.bucket[BoardConcrete];
    batch.smoothQuad(vertex(p,normal),vertex(q,normal),vertex(r,normal),vertex(s,normal));
    a.art.promenade.addStackedQuad(p,q,r,s,covered,raised?slabThickness:0.f);
    if (!raised) return;
    const auto down=up*slabThickness;
    batch.smoothQuad(vertex(s-down,normal*-1.f),vertex(r-down,normal*-1.f),
        vertex(q-down,normal*-1.f),vertex(p-down,normal*-1.f));
    batch.quad(p,p-down,q-down,q,concrete,{-1,0,0});
    batch.quad(r,r-down,s-down,s,concrete,{1,0,0});
    batch.quad(s,s-down,p-down,p,concrete,{0,0,-1});
    batch.quad(q,q-down,r-down,r,concrete,{0,0,1});
}

void rail(Art& a,V3 from,V3 to,Color tint,bool sideWall=false) {
    const float h=sideWall?.82f:.59f;
    const auto delta=to-from;
    const auto center=(from+to)*.5f;
    const auto length=rf::length(delta);
    const auto yaw=std::atan2(delta.x,delta.z);
    const auto pitch=-std::asin(delta.y/length);
    a.beam(BoardConcrete,from+up*h*.50f,to+up*h*.50f,.226f,h,tint);
    a.beam(Galvanized,from+up*(h+.16f),to+up*(h+.16f),.087f,.090f,steel);
    a.obstacle(center+up*h*.47f,{.25f,h,length},yaw,pitch);
}

void paint(Art& a,float x,float y,float z,float w,float d,Color tint=white) {
    const auto p=place(x,y,z);
    stripe(a,p.x,p.z,w,d,tint,p.y+.029f);
}

void arrow(Art& a,float x,float y,float z,float direction) {
    a.bucket[RoadPaint].triangle(place(x,y+.031f,z+direction*.9f),
        place(x-.46f,y+.031f,z+direction*.10f),place(x+.46f,y+.031f,z+direction*.10f),yellow,up);
    paint(a,x,y,z-direction*.48f,.17f,1.20f,yellow);
}

float gradeAt(float t) {
    constexpr float ease=.064f;
    const float remaining=1.f-t;
    const float distance=t<ease?.5f*t*t/ease:remaining<ease?1.f-ease-.5f*remaining*remaining/ease:t-.5f*ease;
    return deckSpacing*distance/(1.f-ease);
}

void ramp(Art& a,unsigned lower) {
    const bool west=lower%2u==0;
    const float heading=west?1.f:-1.f;
    const float x0=west?-halfWidth:rampEdge,x1=west?-rampEdge:halfWidth;
    const float y=foot+float(lower)*deckSpacing;
    constexpr unsigned pieces=12;
    for (unsigned i=0;i<pieces;++i) {
        const float u=float(i)/float(pieces),v=float(i+1u)/float(pieces);
        const float aZ=heading*rf::mix(-rampEnd,rampEnd,u),bZ=heading*rf::mix(-rampEnd,rampEnd,v);
        const float aY=y+gradeAt(u),bY=y+gradeAt(v);
        if (west) drivingSlab(a,x0,x1,aZ,bZ,aY,bY,true,lower+2u<decks);
        else drivingSlab(a,x0,x1,bZ,aZ,bY,aY,true,lower+2u<decks);
        for (const float x:{x0+.18f,x1-.18f}) rail(a,place(x,aY,aZ),place(x,bY,bZ),steel);
        const float center=(x0+x1)*.5f;
        const auto p=place(center-.073f,aY+.028f,aZ),q=place(center-.073f,bY+.028f,bZ);
        a.bucket[RoadPaint].quad(p,q,q+east*.146f,p+east*.146f,yellow,up);
    }
    const float x=(x0+x1)*.5f;
    arrow(a,x+heading*2.6f,y,-heading*27.f,heading);
    arrow(a,x-heading*2.6f,y+deckSpacing,heading*27.f,-heading);
    a.flush(SceneryLayer::Buildings);
}

void stalls(Art& a,unsigned level,float y,bool covered) {
    constexpr float width=3.13f;
    for (float row:{-19.5f,-3.45f,3.45f,19.5f}) {
        for (int bay=-17;bay<=17;++bay) {
            paint(a,float(bay)*width,y,row,.085f,5.62f);
            if (bay==17 || (bay+17)%3==1) continue;
            const auto center=place((float(bay)+.5f)*width,y,row);
            const auto seed=0x6dc8041u+level*503u+unsigned(bay+17)*29u+unsigned((row+20.f)*17.f);
            a.art.parkingBays.push_back({center,north*(row>0.f?1.f:-1.f),width,5.58f,seed,covered});
        }
        paint(a,0,y,row+std::copysign(2.81f,row),34.f*width,.099f);
    }
    for (const float z:{-11.2f,11.2f}) {
        for (int i=-11;i<=11;++i) paint(a,float(i)*4.70f,y,z,1.61f,.090f,yellow);
        arrow(a,-54.4f,y,z,1.f);
        arrow(a,54.4f,y,z,-1.f);
    }
}

void deck(Art& a,unsigned level) {
    const float y=foot+float(level)*deckSpacing;
    const bool covered=level+1u<decks,raised=level>0u;
    const auto slab=[&](float x0,float x1,float z0,float z1) {
        drivingSlab(a,x0,x1,z0,z1,y,y,raised,covered);
    };
    slab(-rampEdge,rampEdge,-rampEnd,rampEnd);
    slab(-halfWidth,halfWidth,-halfDepth,-rampEnd);
    slab(-halfWidth,halfWidth,rampEnd,halfDepth);
    // Construction voids give each ramp full headroom to its upper landing.
    const bool eastRamp=raised && covered;
    if (!eastRamp) slab(rampEdge,halfWidth,-rampEnd,rampEnd);
    rail(a,place(-halfWidth+.14f,y,-halfDepth+.14f),place(halfWidth-.14f,y,-halfDepth+.14f),concrete,true);
    if (raised) rail(a,place(-halfWidth+.14f,y,halfDepth-.14f),place(halfWidth-.14f,y,halfDepth-.14f),concrete,true);
    else for (float side:{-1.f,1.f})
        rail(a,place(side*(halfWidth-.14f),y,halfDepth-.14f),place(side*8.15f,y,halfDepth-.14f),concrete,true);
    for (float side:{-1.f,1.f}) {
        for (float end:{-1.f,1.f})
            rail(a,place(side*(halfWidth-.14f),y,end*halfDepth),place(side*(halfWidth-.14f),y,end*rampEnd),concrete,true);
        const bool closedRamp=side<0.f || eastRamp;
        if (closedRamp) rail(a,place(side*(rampEdge-.15f),y,-rampEnd),place(side*(rampEdge-.15f),y,rampEnd),concrete);
        else rail(a,place(side*(halfWidth-.14f),y,-rampEnd),place(side*(halfWidth-.14f),y,rampEnd),concrete,true);
    }
    stalls(a,level,y,covered);
    if (covered) {
        for (float x:{-50.f,-32.f,-15.f,0.f,15.f,32.f,50.f}) {
            for (float z:{-23.7f,0.f,23.7f}) {
                const auto base=place(x,y,z);
                boxWithCollision(a,BoardConcrete,base+up*1.77f,{.60f,3.54f,.64f},concrete);
                a.cube(AnodizedTrim,base+up*.48f,{.621f,.94f,.66f},level%2u?blue:yellow);
            }
            for (float z:{-10.7f,10.7f})
                downlight(a,place(x,y+3.46f,z),5.6f,950.f,10.f,4200.f+float(level)*150.f);
        }
    }
    constexpr std::array names{"P1  /  ARRIVALS","P2  /  TERMINALS","P3  /  TERMINALS",
        "P4  /  LONG STAY","P5  /  LONG STAY","P6  /  ROOF"};
    sign(a,names[level],place(-18.5f,y+1.52f,halfDepth+.145f),13.3f,.93f,.139f,false);
    a.flush(SceneryLayer::Buildings);
}

void facade(Art& a) {
    const float top=foot+float(decks-1u)*deckSpacing;
    for (float x=-halfWidth+3.f;x<halfWidth;x+=12.f) {
        for (float side:{-1.f,1.f}) {
            const float edge=side*(halfDepth+.13f);
            if (std::abs(x)>8.9f || side<0.f) {
                a.cube(PressedSteel,place(x,top*.5f,edge),{.52f,top,.43f},steel);
                a.obstacle(place(x,top*.5f,edge),{.52f,top,.43f});
            }
            for (unsigned level=1;level<decks;++level) {
                const float y=float(level)*deckSpacing;
                a.beam(AnodizedTrim,place(x-3.f,y-.38f,edge),place(x+6.f,y-.38f,edge),.24f,.44f,
                    level%2u?blue:steel);
            }
        }
        a.flush(SceneryLayer::Buildings);
    }
    for (float side:{-1.f,1.f}) {
        const float x=side*(halfWidth-3.1f),z=side*(halfDepth-4.1f);
        boxWithCollision(a,BoardConcrete,place(x,top*.5f,z),{4.2f,top,5.8f});
        for (unsigned i=0;i<decks-1u;++i)
            a.cube(InteriorCool,place(x,1.84f+float(i)*deckSpacing,z+side*2.93f),{2.1f,1.7f,.092f},blue);
    }
    a.cube(StandingSeamRoof,place(0,4.14f,halfDepth+3.6f),{21.f,.43f,9.3f},steel);
    sign(a,"AIRPORT PARKING",place(0,4.11f,halfDepth+8.28f),16.7f,1.03f,.177f,false);
    sign(a,"ENTRY   /   P1--P6",place(3.55f,3.24f,halfDepth+6.06f),5.9f,.62f,.089f,false);
    sign(a,"EXIT",place(-3.55f,3.24f,halfDepth+6.06f),4.4f,.62f,.114f,false);
    downlight(a,place(0,3.89f,halfDepth+4.3f),14.2f,1950.f,11.f,3950.f);
    a.flush(SceneryLayer::Buildings);
}

} // namespace

void airportParking(Art& a) {
    surface(a,CityWalk,airport::parkingThroat,airport::grade+foot,concrete);
    for (unsigned level=0;level<decks;++level) {
        deck(a,level);
        if (level+1u<decks) ramp(a,level);
    }
    facade(a);
    a.art.mapBuildings.push_back({.center=place(0,0,0),.front=north,.right=east,
        .halfWidth=halfWidth,.halfDepth=halfDepth,.landmark=true,.rearWing={}});
}

} // namespace relay::scenery
