#include "city_destinations.hpp"
#include "entries.hpp"
#include "parcels.hpp"

namespace relay::scenery {
namespace {

constexpr float parkingX=26.5f,parkingZ=-33.f,deckSpacing=3.35f;
constexpr float wall=25.f,lane=16.f,rampEnd=15.f,thickness=.27f,floorLift=.024f;
constexpr unsigned floorCount=4;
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
    const V3 tip{x,y+.025f,z+direction*.81f},left{x-.42f,y+.025f,z+direction*.20f};
    const V3 right{x+.42f,y+.025f,z+direction*.20f};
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
    parkingDirection(a,x0+2.42f,y,direction*18.2f,-direction);
    parkingDirection(a,x1-2.42f,y+deckSpacing,-direction*18.2f,direction);
}

void parkingDeck(Art& a,const CityDestination& site,unsigned level) {
    const float y=floorLift+float(level)*deckSpacing;
    const bool ground=level==0u,covered=level+1u<floorCount;
    const auto slab=[&](float x0,float x1,float z0,float z1) {
        drivingSlab(a,site,x0,x1,z0,z1,y,y,covered,!ground,!ground);
    };
    slab(-lane,lane,-rampEnd,rampEnd);
    slab(-wall,wall,-wall,-rampEnd);
    slab(-wall,wall,rampEnd,wall);
    // Intermediate decks bridge only the unused ramp corridor. The hole on each active side reaches both landings.
    if (level==0u || level+1u==floorCount) slab(lane,wall,-rampEnd,rampEnd);
    if (!ground) {
        for (float end:{-1.f,1.f}) guard(a,{-24.9f,y,24.87f*end},{24.9f,y,24.87f*end},concrete);
        for (float side:{-1.f,1.f}) for (float end:{-1.f,1.f})
            guard(a,{side*24.87f,y,15.f*end},{side*24.87f,y,24.9f*end},concrete);
        if (level+1u==floorCount) guard(a,{24.87f,y,-15.f},{24.87f,y,15.f},concrete);
    }
    guard(a,{-15.88f,y,-rampEnd},{-15.88f,y,rampEnd},steel);
    if (level>0u && level+1u<floorCount) guard(a,{15.88f,y,-rampEnd},{15.88f,y,rampEnd},steel);
    // Two rows of stalls, a central traffic aisle and generous turning heads at both ends.
    for (float side:{-1.f,1.f}) {
        for (int bay=-5;bay<=5;++bay) {
            lanePaint(a,side*12.98f,y,float(bay)*2.68f,5.08f,.106f);
            if (bay==5) continue;
            const V3 position{side*12.98f,y,(float(bay)+.5f)*2.68f};
            const unsigned seed=0x4654f12bu+site.design*257u+level*37u+unsigned(bay+5)+unsigned(side>0.f)*11u;
            a.art.parkingBays.push_back({worldPoint(site,position),site.right*side,2.574f,5.08f,seed,covered});
        }
        lanePaint(a,side*10.51f,y,0,.104f,26.8f);
    }
    for (int dash=-3;dash<=3;++dash) lanePaint(a,0,y,4.62f*float(dash),.087f,1.67f,amber);
    for (float end:{-1.f,1.f}) {
        const float z=end*18.12f;
        parkingDirection(a,end*3.65f,y,z,-end);
        if (level==0u) lanePaint(a,0,y,z+end*4.f,7.85f,.12f);
    }
    if (!covered) return;
    for (float x:{-13.32f,13.32f}) for (float z:{-23.6f,-13.93f,0.f,13.93f,23.6f}) {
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
    constexpr std::array letters{"LEVEL 1","LEVEL 2","LEVEL 3","ROOF"};
    const Color tone=site.design==0u?Color{.61f,.74f,.79f,1}:Color{.75f,.63f,.51f,1};
    for (float side:{-1.f,1.f}) {
        for (float z:{-24.65f,-15.0f,-5.f,5.f,15.f,24.65f}) {
            a.rounded(BoardConcrete,{side*24.61f,5.37f,z},{.74f,10.74f,.61f},concrete);
            a.obstacle({side*24.61f,5.37f,z},{.74f,10.74f,.61f});
        }
        for (unsigned level=1u;level<floorCount;++level) {
            const float y=float(level)*deckSpacing;
            a.rounded(TowerBand,{side*25.05f,y-.14f,0},{.49f,.81f,50.2f},tone);
            a.beam(BridgeSteel,{side*25.13f,y+.89f,-24.95f},{side*25.13f,y+.89f,24.95f},.12f,.15f,steel);
            for (float z:{-22.0f,-11.f,0.f,11.f,22.f})
                a.rounded(BridgeSteel,{side*25.23f,y-.20f,z},{.18f,.18f,4.5f},tone);
        }
    }
    for (unsigned level=0u;level<floorCount;++level) {
        const float y=float(level)*deckSpacing;
        if (level>0u) a.rounded(TowerBand,{0,y-.10f,25.05f},{50.25f,.73f,.45f},tone);
        a.rounded(GuideBoard,{7.55f,y+1.02f,25.1f},{4.66f,.65f,.13f},tone);
        lettering(a,SignWhite,letters[level],{7.55f,y+1.02f,25.175f},{1,0,0},{0,1,0},.077f);
    }
    a.rounded(BridgeSteel,{0,3.58f,25.73f},{17.85f,.67f,1.75f},tone);
    lettering(a,SignWhite,"PARKING  /  4 LEVELS",{0,3.56f,26.63f},{1,0,0},{0,1,0},.084f);
    a.cube(NeutralDiffuser,{0,3.223f,25.65f},{10.25f,.039f,.18f});
    for (float side:{-1.f,1.f}) {
        a.rounded(GuideBoard,{side*3.3f,2.77f,25.23f},{3.68f,.47f,.16f},tone);
        lettering(a,SignWhite,side>0.f?"ENTRY":"EXIT",{side*3.3f,2.77f,25.32f},{1,0,0},{0,1,0},.065f);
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
