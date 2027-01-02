#include "city_destinations.hpp"
#include "entries.hpp"
#include "parcels.hpp"
#include "parking_design.hpp"

namespace relay::scenery {
namespace {

constexpr float parkingX=26.5f,parkingZ=-33.f,deckSpacing=3.35f;
constexpr float wall=25.f,lane=16.f,rampEnd=15.f,thickness=.27f,floorLift=.024f;
constexpr unsigned floorCount=4;
constexpr float coreX=12.7f,coreZ=wall-1.8f;
constexpr float coreStart=coreX-2.8f,coreEnd=coreX+2.8f;
constexpr Color concrete{.72f,.73f,.70f,1}, steel{.67f,.73f,.75f,1};
constexpr Color stripe{.89f,.90f,.83f,1}, amber{.94f,.66f,.28f,1};

V3 worldPoint(const CityDestination& site,V3 point) {
    return site.at(parkingX+point.x,parkingZ+point.z)+V3{0,point.y,0};
}

void drivingSlab(Art& a,const CityDestination& site,float x0,float x1,float z0,float z1,float y0,float y1,
                 bool sheltered,bool render,bool raised) {
    const V3 p{x0,y0,z0},q{x0,y1,z1},r{x1,y1,z1},s{x1,y0,z0};
    if (raised) a.art.rainCover.addQuad(worldPoint(site,p),worldPoint(site,q),worldPoint(site,r),worldPoint(site,s));
    a.art.promenade.addStackedQuad(worldPoint(site,p),worldPoint(site,q),worldPoint(site,r),worldPoint(site,s),
        sheltered,raised?thickness:0.f);
    if (!render) return;
    auto& batch=a.bucket[BoardConcrete];
    const auto normal=rf::normalized(rf::cross(q-p,s-p));
    const auto vertex=[&](V3 point,V3 n) { return gfx::Vertex{point,n,concrete,point.x*.24f,point.z*.24f}; };
    batch.smoothQuad(vertex(p,normal),vertex(q,normal),vertex(r,normal),vertex(s,normal));
    const V3 below{0,thickness,0};
    const auto undersideNormal=normal*-1.f;
    batch.smoothQuad(vertex(s-below,undersideNormal),vertex(r-below,undersideNormal),
        vertex(q-below,undersideNormal),vertex(p-below,undersideNormal));
    batch.quad(p,p-below,q-below,q,concrete,{-1,0,0});
    batch.quad(r,r-below,s-below,s,concrete,{1,0,0});
    batch.quad(s,s-below,p-below,p,concrete,{0,0,-1});
    batch.quad(q,q-below,r-below,r,concrete,{0,0,1});
}

void lanePaint(Art& a,float x,float y,float z,float width,float depth,Color paint=stripe) {
    const V3 p{x,y+.021f,z},u{width*.5f,0,0},v{0,0,depth*.5f};
    a.bucket[RoadPaint].quad(p-u-v,p-u+v,p+u+v,p+u-v,paint,{0,1,0});
}

void guard(Art& a,V3 from,V3 to,Color color) {
    const auto p=(from+to)*.5f;
    const float span=rf::flatDistance(from,to);
    const float yaw=std::atan2(to.x-from.x,to.z-from.z);
    a.beam(WeatheredMetal,from+V3{0,.50f,0},to+V3{0,.50f,0},.20f,.74f,color);
    a.beam(BridgeSteel,from+V3{0,.96f,0},to+V3{0,.96f,0},.10f,.13f,steel);
    a.obstacle(p+V3{0,.46f,0},{.21f,.90f+std::abs(to.y-from.y),span},yaw);
}

void parkingDirection(Art& a,float x,float y,float z,float direction) {
    const V3 tip{x,y+.025f,z+direction*.81f},left{x+.42f*direction,y+.025f,z+direction*.20f};
    const V3 right{x-.42f*direction,y+.025f,z+direction*.20f};
    a.bucket[RoadPaint].triangle(tip,left,right,amber,{0,1,0});
    lanePaint(a,x,y,z-direction*.21f,.16f,.92f,amber);
}

float rampHeight(float t) {
    const float distance=t*(2.f*rampEnd);
    constexpr float ease=2.6f,length=2.f*rampEnd;
    const float rest=length-distance;
    const float run=distance<ease?.5f*distance*distance/ease:
        rest<ease?length-ease-.5f*rest*rest/ease:distance-.5f*ease;
    return deckSpacing*run/(length-ease);
}

void parkingRamp(Art& a,const CityDestination& site,unsigned lower) {
    const float west=lower%2u==0u?-1.f:1.f,y=floorLift+float(lower)*deckSpacing;
    const float x0=west<0.f?-wall:lane,x1=west<0.f?-lane:wall;
    const float direction=-west;
    const bool covered=lower+2u<floorCount;
    constexpr unsigned spans=15;
    for (unsigned i=0;i<spans;++i) {
        const float u=float(i)/float(spans),v=float(i+1u)/float(spans);
        const float h0=y+rampHeight(u),h1=y+rampHeight(v);
        const float z0=-direction*rf::mix(-rampEnd,rampEnd,u),z1=-direction*rf::mix(-rampEnd,rampEnd,v);
        if (z0<z1) drivingSlab(a,site,x0,x1,z0,z1,h0,h1,covered,true,true);
        else drivingSlab(a,site,x0,x1,z1,z0,h1,h0,covered,true,true);
        for (const float x:{x0+.11f,x1-.11f}) guard(a,{x,h0,z0},{x,h1,z1},steel);
        const auto mark=[&](float x,float z,float h) { return V3{x,h+.025f,z}; };
        const float middle=(x0+x1)*.5f;
        a.bucket[RoadPaint].quad(mark(middle-.059f,z0,h0),mark(middle-.059f,z1,h1),
            mark(middle+.059f,z1,h1),mark(middle+.059f,z0,h0),amber,{0,1,0});
    }
    const float center=(x0+x1)*.5f;
    parkingDirection(a,center+direction*2.08f,y,direction*18.2f,-direction);
    parkingDirection(a,center-direction*2.08f,y+deckSpacing,-direction*18.2f,direction);
}

void parkingDeck(Art& a,const CityDestination& site,unsigned level) {
    const float y=floorLift+float(level)*deckSpacing;
    const bool ground=level==0u,covered=level+1u<floorCount;
    const auto slab=[&](float x0,float x1,float z0,float z1) {
        drivingSlab(a,site,x0,x1,z0,z1,y,y,covered,!ground,!ground);
    };
    slab(-lane,lane,-rampEnd,rampEnd);
    // A diagonal pair of real stair wells leaves 6.4 m of turning
    // space between the landings and the ends of the vehicle ramps.
    for (float end:{-1.f,1.f}) {
        const auto half=[&](float x0,float x1,float z0,float z1) {
            if (end>0) slab(x0,x1,z0,z1);
            else slab(-x1,-x0,-z1,-z0);
        };
        if (ground) half(-wall,wall,rampEnd,wall);
        else {
            half(-wall,wall,rampEnd,coreZ-1.8f);
            half(-wall,coreStart,coreZ-1.8f,wall);
            half(coreEnd,wall,coreZ-1.8f,wall);
        }
        const auto edge=[&](float x0,float x1) {
            guard(a,{end*x0,y,end*24.87f},{end*x1,y,end*24.87f},concrete);
        };
        if (ground && end>0.f) { edge(-24.9f,-8.2f); edge(8.2f,coreStart); }
        else edge(-24.9f,coreStart);
        edge(coreEnd,24.9f);
    }
    // Intermediate decks bridge only the unused ramp corridor. The hole on each active side reaches both landings.
    if (level==0u || level+1u==floorCount) slab(lane,wall,-rampEnd,rampEnd);
    for (float side:{-1.f,1.f}) for (float end:{-1.f,1.f})
        guard(a,{side*24.87f,y,15.f*end},{side*24.87f,y,24.9f*end},concrete);
    if (ground || level+1u==floorCount) guard(a,{24.87f,y,-15.f},{24.87f,y,15.f},concrete);
    guard(a,{-15.88f,y,-rampEnd},{-15.88f,y,rampEnd},steel);
    if (level>0u && level+1u<floorCount) guard(a,{15.88f,y,-rampEnd},{15.88f,y,rampEnd},steel);
    // Two banks per row, divided at the columns by a pedestrian aisle.
    constexpr float pitch=2.58f,walk=1.f;
    for (float side:{-1.f,1.f}) for (float end:{-1.f,1.f}) {
        const float x=side*12.98f;
        for (unsigned bay=0;bay<=5;++bay) {
            const float z=end*(walk+float(bay)*pitch);
            lanePaint(a,x,y,z,5.08f,.106f);
            if (bay==5) continue;
            const V3 position{x,y,z+end*.5f*pitch};
            const unsigned seed=0x4654f12bu+site.design*257u+level*37u+bay+unsigned(end>0.f)*5u+unsigned(side>0.f)*11u;
            a.art.parkingBays.push_back({worldPoint(site,position),site.right*side,pitch-.106f,5.08f,seed,covered});
        }
        lanePaint(a,side*10.51f,y,end*(walk+2.5f*pitch),.104f,5.f*pitch);
    }
    for (int i=-11;i<=11;++i) lanePaint(a,.9f*float(i),y,0,.45f,1.72f);
    for (int dash=-3;dash<=3;++dash) if (dash) lanePaint(a,0,y,4.62f*float(dash),.087f,1.67f,amber);
    for (float end:{-1.f,1.f}) {
        const float z=end*18.12f;
        parkingDirection(a,end*3.65f,y,z,-end);
        if (level==0u) lanePaint(a,0,y,z+end*4.f,7.85f,.12f);
    }
    if (!covered) return;
    for (float x:{-13.32f,13.32f}) for (float z:{-23.6f,-14.5f,0.f,14.5f,23.6f}) {
        if (std::abs(z)>21.f && x*z>0.f) continue; // stair tower
        a.rounded(BoardConcrete,{x,y+1.55f,z},{.57f,3.10f,.57f},concrete);
        a.cube(BridgeSteel,{x,y+.42f,z},{.60f,.84f,.60f},level==0u?amber:steel);
        a.obstacle({x,y+1.55f,z},{.57f,3.10f,.57f});
    }
    for (float z:{-17.f,-5.7f,5.7f,17.f}) {
        a.cube(NeutralDiffuser,{0,y+3.035f,z},{7.83f,.058f,.138f});
        a.art.lights.push_back(stripLight({0,y+2.98f,z},{0,-1,0},{2.5f,0,0},.059f,
            1150.f,12.f,.39f,1.09f,gfx::lightColorTemperature(4060.f)));
    }
}

void garageEnvelope(Art& a,const CityDestination& site) {
    const Color tone=site.design==0u?Color{.11f,.56f,.58f,1}:Color{.87f,.39f,.17f,1};
    constexpr float top=floorLift+float(floorCount-1u)*deckSpacing;
    for (float side:{-1.f,1.f}) {
        const V3 face{0,0,side};
        const V3 core{side*coreX,floorLift,side*coreZ};
        parking_design::stairTower(a,core,face,floorCount,deckSpacing,tone);
        const auto cap=worldPoint(site,core+V3{0,top-floorLift+3.05f,0});
        a.art.rainCover.addRoof(cap,site.right*3.f,site.outward*2.09f);
        for (float z:{-24.65f,-15.f,-5.f,5.f,15.f,24.65f}) {
            a.cube(BoardConcrete,{side*24.76f,top*.5f,z},{.46f,top,.64f},concrete);
            a.obstacle({side*24.76f,top*.5f,z},{.46f,top,.64f});
        }
        parking_design::screen(a,{side*25.39f,.16f,0},{side,0,0},49.95f,top+.95f,tone,side);
        const auto elevation=[&](float from,float to,float bottom) {
            parking_design::screen(a,{side*(from+to)*.5f,bottom,side*25.39f},face,
                to-from,top+1.11f-bottom,tone,side);
        };
        elevation(-wall,-8.5f,.16f);
        elevation(coreEnd,wall,.16f);
        elevation(-8.5f,coreStart,side>0.f?4.1f:.16f);
        for (unsigned level=1u;level<floorCount;++level) {
            const float y=floorLift+float(level)*deckSpacing-.13f;
            for (float x:{-.5f*(wall-coreStart),.5f*(wall+coreEnd)}) {
                const float width=x<0.f?wall+coreStart:wall-coreEnd;
                a.cube(TowerBand,{side*x,y,side*25.02f},{width,.44f,.14f},steel);
            }
        }
    }
    // Projected canopy, suspended lane blades and recessed light strips.
    a.rounded(BridgeSteel,{0,3.55f,26.17f},{17.f,.75f,2.52f},parking_design::graphite);
    lettering(a,SignWhite,"PARKING  /  4 LEVELS",{0,3.55f,27.45f},{1,0,0},{0,1,0},.089f);
    a.cube(NeutralDiffuser,{0,3.16f,27.19f},{16.5f,.042f,.16f});
    for (float side:{-1.f,1.f}) {
        const float x=side*3.3f;
        a.rounded(GuideBoard,{x,2.79f,26.1f},{3.68f,.49f,.16f},tone);
        for (float dx:{-1.3f,1.3f}) a.cube(BridgeSteel,{x+dx,3.11f,26.1f},{.058f,.23f,.058f},steel);
        lettering(a,SignWhite,side>0.f?"ENTRY":"EXIT",{x,2.79f,26.195f},{1,0,0},{0,1,0},.059f);
        a.cube(AnodizedTrim,{side*8.34f,1.6f,25.08f},{.26f,3.2f,.37f},tone);
        a.obstacle({side*8.34f,1.6f,25.08f},{.26f,3.2f,.37f});
        // The reader and plate camera use the existing return posts.
        const float u=side*8.34f;
        a.cube(BridgeSteel,{u,1.26f,25.35f},{.32f,.74f,.25f},parking_design::graphite);
        a.cube(CoolDiffuser,{u,1.405f,25.49f},{.24f,.18f,.039f},stripe);
        a.cube(Galvanized,{u,1.155f,25.49f},{.23f,.039f,.077f},steel);
        for (float y:{.22f,.47f,.72f}) a.cube(White,{u,y,25.08f},{.31f,.122f,.395f},amber);
        a.beam(AnodizedTrim,{u,2.1f,25.08f},{u,3.26f,26.89f},.12f,.134f,steel);
        a.cube(AnodizedTrim,{u,2.84f,26.35f},{.28f,.22f,.37f},steel);
        a.cube(Glass,{u,2.83f,26.55f},{.19f,.15f,.06f},tone);
    }
}

} // namespace

void buildDestinationParking(Art& a,const CityDestination& site) {
    const Parcel plot{site.at(parkingX,parkingZ),site.outward,site.right,wall*2.f,wall*2.f};
    placeParcel(a,plot,SceneryLayer::Buildings,[&] {
        for (unsigned level=0;level<floorCount;++level) parkingDeck(a,site,level);
        for (unsigned lower=0;lower+1u<floorCount;++lower) parkingRamp(a,site,lower);
        garageEnvelope(a,site);
    });
    parkingEntry(a,site.at(parkingX+8.8f,parkingZ+27.7f),site.outward);
}

} // namespace relay::scenery
