#include "airport_art.hpp"
#include "entries.hpp"
#include "parking_design.hpp"

namespace relay::scenery {
namespace {

using namespace airfield;

constexpr float deckSpacing=3.85f,foot=.048f,slabThickness=.32f;
constexpr unsigned decks=6;

class GarageArt {
    Art& a;
    const airport::ParkingGarage& site;
    const airport::Rectangle footprint=site.building;
    const float halfWidth=footprint.width()*.5f,halfDepth=footprint.depth()*.5f;
    const float rampEdge=halfWidth-13.4f,rampEnd=halfDepth-13.f;
    const float coreX=halfWidth-3.1f,coreZ=halfDepth-1.8f;
    const Color accent;

    V3 place(float x,float y,float z) const {
        return point(footprint.center().x+x,footprint.center().z+z,y);
    }

    void drivingSlab(float west,float east,float south,float north,float y0,float y1,bool raised,bool covered) {
        const auto p=place(west,y0,south),q=place(west,y1,north),r=place(east,y1,north),s=place(east,y0,south);
        const auto normal=rf::normalized(rf::cross(q-p,s-p));
        const auto vertex=[](V3 pos,V3 n) { return gfx::Vertex{pos,n,concrete,pos.x*.23f,pos.z*.23f}; };
        auto& batch=a.bucket[BoardConcrete];
        batch.smoothQuad(vertex(p,normal),vertex(q,normal),vertex(r,normal),vertex(s,normal));
        a.art.promenade.addStackedQuad(airport::toWorld(p),airport::toWorld(q),airport::toWorld(r),
            airport::toWorld(s),covered,raised?slabThickness:0.f);
        if (!raised) return;
        roofQuad(a,p,q,r,s);
        const auto down=up*slabThickness;
        batch.smoothQuad(vertex(s-down,normal*-1.f),vertex(r-down,normal*-1.f),
            vertex(q-down,normal*-1.f),vertex(p-down,normal*-1.f));
        batch.quad(p,p-down,q-down,q,concrete,{-1,0,0});
        batch.quad(r,r-down,s-down,s,concrete,{1,0,0});
        batch.quad(s,s-down,p-down,p,concrete,{0,0,-1});
        batch.quad(q,q-down,r-down,r,concrete,{0,0,1});
    }

    void rail(V3 from,V3 to,Color tint,bool sideWall=false) {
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

    void paint(float x,float y,float z,float w,float d,Color tint=white) {
        const auto p=place(x,y,z);
        stripe(a,p.x,p.z,w,d,tint,p.y+.029f);
    }

    void arrow(float x,float y,float z,float direction) {
        a.bucket[RoadPaint].triangle(place(x,y+.031f,z+direction*.9f),
            place(x+.46f*direction,y+.031f,z+direction*.10f),place(x-.46f*direction,y+.031f,z+direction*.10f),yellow,up);
        paint(x,y,z-direction*.48f,.17f,1.20f,yellow);
    }

    static float gradeAt(float t) {
        constexpr float ease=.064f;
        const float remaining=1.f-t;
        const float distance=t<ease?.5f*t*t/ease:remaining<ease?1.f-ease-.5f*remaining*remaining/ease:t-.5f*ease;
        return deckSpacing*distance/(1.f-ease);
    }

    void ramp(unsigned lower) {
        const bool west=lower%2u==0;
        const float heading=west?1.f:-1.f;
        const float x0=west?-halfWidth:rampEdge,x1=west?-rampEdge:halfWidth;
        const float y=foot+float(lower)*deckSpacing;
        constexpr unsigned pieces=12;
        for (unsigned i=0;i<pieces;++i) {
            const float u=float(i)/float(pieces),v=float(i+1u)/float(pieces);
            const float aZ=heading*rf::mix(-rampEnd,rampEnd,u),bZ=heading*rf::mix(-rampEnd,rampEnd,v);
            const float aY=y+gradeAt(u),bY=y+gradeAt(v);
            if (west) drivingSlab(x0,x1,aZ,bZ,aY,bY,true,lower+2u<decks);
            else drivingSlab(x0,x1,bZ,aZ,bY,aY,true,lower+2u<decks);
            for (const float x:{x0+.18f,x1-.18f}) rail(place(x,aY,aZ),place(x,bY,bZ),steel);
            const float center=(x0+x1)*.5f;
            const auto p=place(center-.073f,aY+.028f,aZ),q=place(center-.073f,bY+.028f,bZ);
            a.bucket[RoadPaint].quad(p,q,q+east*.146f,p+east*.146f,yellow,up);
        }
        const float x=(x0+x1)*.5f;
        arrow(x-heading*2.6f,y,-heading*(rampEnd+4.f),heading);
        arrow(x+heading*2.6f,y+deckSpacing,heading*(rampEnd+4.f),-heading);
        a.flush(SceneryLayer::Buildings);
    }

    void stalls(unsigned level,float y,bool covered) {
        constexpr float width=3.13f;
        const int limit=static_cast<int>(std::floor((rampEdge-4.2f)/width));
        const float outside=rampEnd-4.5f;
        // A 12.52 m central two-way spine runs uninterrupted from the
        // portal to the back aisle, perpendicular to two parking streets.
        constexpr int clear=2;
        for (float row:{-outside,-3.45f,3.45f,outside}) {
            for (float side:{-1.f,1.f}) {
                for (int bay=clear;bay<=limit;++bay) {
                    paint(side*float(bay)*width,y,row,.085f,5.62f);
                    if (bay==limit) continue;
                    const auto center=place(side*(float(bay)+.5f)*width,y,row);
                    const auto seed=0x6dc8041u+level*503u+unsigned(bay)*29u+unsigned(side>0.f)*277u+
                        unsigned((row+outside+1.f)*17.f)+unsigned(footprint.west);
                    const auto forward=north*(std::abs(row)>5.f?std::copysign(1.f,row):-std::copysign(1.f,row));
                    a.art.parkingBays.push_back({center,forward,width-.085f,5.58f,seed,covered});
                }
                const auto back=std::abs(row)>5.f?2.81f:-2.81f;
                paint(side*.5f*float(limit+clear)*width,y,row+(row>0.f?back:-back),
                    float(limit-clear)*width,.099f);
            }
        }
        const float lane=(outside+3.45f)*.5f;
        const int ends=static_cast<int>((rampEdge-6.f)/4.7f);
        for (const float z:{-lane,lane}) {
            for (int i=-ends;i<=ends;++i) if (std::abs(i)>1) paint(float(i)*4.70f,y,z,1.61f,.090f,yellow);
            for (float bank:{-1.f,1.f}) for (float dir:{-1.f,1.f}) {
                const float x=bank*(rampEdge*.56f),line=z+dir*2.35f;
                const auto head=place(x+dir*.9f,y+.031f,line);
                const auto stem=place(x+dir*.1f,y+.031f,line);
                a.bucket[RoadPaint].triangle(head,stem-north*(.46f*dir),stem+north*(.46f*dir),yellow,up);
                paint(x-dir*.48f,y,line,1.2f,.17f,yellow);
            }
        }
        for (float side:{-1.f,1.f}) {
            arrow(side*3.55f,y,side*(rampEnd+4.f),-side);
            for (int i=-6;i<=6;++i) paint(.9f*float(i),y,side*(rampEnd+.85f),.44f,1.65f);
            for (float z=2.2f;z<rampEnd-1.f;z+=4.4f)
                if (std::abs(z-lane)>4.4f) paint(0,y,side*z,.11f,1.76f,yellow);
        }
    }

    void deck(unsigned level) {
        const float y=foot+float(level)*deckSpacing;
        const bool covered=level+1u<decks,raised=level>0u;
        const auto slab=[&](float x0,float x1,float z0,float z1) {
            drivingSlab(x0,x1,z0,z1,y,y,raised,covered);
        };
        slab(-rampEdge,rampEdge,-rampEnd,rampEnd);
        // Open the slabs above both switchback stairs, retaining the
        // full width of the vehicle ramps and 9.4 m of turning apron.
        for (float side:{-1.f,1.f}) {
            const auto half=[&](float x0,float x1,float z0,float z1) {
                if (side>0.f) slab(x0,x1,z0,z1);
                else slab(-x1,-x0,-z1,-z0);
            };
            if (!raised) half(-halfWidth,halfWidth,rampEnd,halfDepth);
            else {
                half(-halfWidth,halfWidth,rampEnd,coreZ-1.8f);
                half(-halfWidth,coreX-2.8f,coreZ-1.8f,halfDepth);
                half(coreX+2.8f,halfWidth,coreZ-1.8f,halfDepth);
            }
        }
        // Construction voids give each ramp full headroom to its upper landing.
        const bool eastRamp=raised && covered;
        if (!eastRamp) slab(rampEdge,halfWidth,-rampEnd,rampEnd);
        for (float side:{-1.f,1.f}) {
            const auto edge=[&](float x0,float x1) {
                rail(place(side*x0,y,side*(halfDepth-.14f)),place(side*x1,y,side*(halfDepth-.14f)),concrete,true);
            };
            if (raised || side<0.f) edge(-halfWidth+.14f,coreX-2.8f);
            else { edge(-halfWidth+.14f,-8.15f); edge(8.15f,coreX-2.8f); }
            for (float end:{-1.f,1.f})
                rail(place(side*(halfWidth-.14f),y,end*halfDepth),place(side*(halfWidth-.14f),y,end*rampEnd),concrete,true);
            const bool closedRamp=side<0.f || eastRamp;
            if (closedRamp) rail(place(side*(rampEdge-.15f),y,-rampEnd),place(side*(rampEdge-.15f),y,rampEnd),concrete);
            else rail(place(side*(halfWidth-.14f),y,-rampEnd),place(side*(halfWidth-.14f),y,rampEnd),concrete,true);
        }
        stalls(level,y,covered);
        if (covered) {
            for (float x=-rampEdge+8.0f;x<rampEdge-5.f;x+=16.8f) {
                for (float z:{-rampEnd+.3f,0.f,rampEnd-.3f}) {
                    if (std::abs(x)<6.65f) continue;
                    const auto base=place(x,y,z);
                    boxWithCollision(a,BoardConcrete,base+up*1.78f,{.60f,3.56f,.64f},concrete);
                    a.cube(AnodizedTrim,base+up*.48f,{.621f,.94f,.66f},level%2u?accent:yellow);
                }
                for (float z:{-(rampEnd*.5f-.8f),rampEnd*.5f-.8f})
                    downlight(a,place(x,y+3.46f,z),5.6f,950.f,10.f,4200.f+float(level)*150.f);
            }
        }
        constexpr std::array names{"LEVEL 1  /  STREET","LEVEL 2","LEVEL 3","LEVEL 4","LEVEL 5","LEVEL 6  /  ROOF"};
        const auto signAt=place(-18.5f,y+1.52f,halfDepth+.85f);
        for (float side:{-1.f,1.f})
            a.cube(BridgeSteel,signAt+east*(side*5.9f)-north*.47f,{.1f,.12f,.84f},steel);
        sign(a,names[level],signAt,13.3f,.93f,.139f,false);
        a.flush(SceneryLayer::Buildings);
    }

    void facade() {
        const float top=foot+float(decks-1u)*deckSpacing;
        for (float side:{-1.f,1.f}) {
            const auto base=place(side*coreX,foot,side*coreZ);
            parking_design::stairTower(a,base,north*side,decks,deckSpacing,accent);
            coverRoof(a,base+up*(top-foot+3.05f),6.f,4.18f);
            parking_design::screen(a,place(side*(halfWidth+.42f),.36f,0),east*side,
                halfDepth*2.f,top+.83f,accent,side);
            a.flush(SceneryLayer::Buildings);
            const auto section=[&](float x0,float x1,float bottom) {
                // Short batches keep each section independently cullable.
                const int parts=int(std::ceil((x1-x0)/24.f));
                const float span=(x1-x0)/float(parts);
                for (int i=0;i<parts;++i) {
                    const float x=x0+(float(i)+.5f)*span;
                    const auto mid=place(side*x,bottom,side*(halfDepth+.42f));
                    parking_design::screen(a,mid,north*side,span,top+1.19f-bottom,accent,x*.32f);
                    for (int post:{-1,1}) {
                        const auto support=place(side*(x+float(post)*span*.25f),.5f*(top+bottom),side*(halfDepth+.07f));
                        a.cube(PressedSteel,support,{.35f,top-bottom,.21f},steel);
                    }
                    for (unsigned level=1;level<decks;++level) {
                        const float y=foot+float(level)*deckSpacing-.21f;
                        if (y<bottom) continue;
                        const auto edge=place(side*x,y,side*(halfDepth+.09f));
                        a.cube(TowerBand,edge,{span,.43f,.19f},level%2u?accent:steel);
                        a.cube(NeutralDiffuser,edge-up*.24f+north*(side*.10f),{span*.54f,.042f,.08f});
                    }
                    a.flush(SceneryLayer::Buildings);
                }
            };
            section(-halfWidth,-10.65f,.36f);
            section(-10.65f,10.65f,side>0.f?4.6f:.36f);
            section(10.65f,coreX-2.8f,.36f);
        }
        coverRoof(a,place(0,4.355f,halfDepth+3.6f),21.f,9.3f);
        a.cube(StandingSeamRoof,place(0,4.14f,halfDepth+3.6f),{21.f,.43f,9.3f},steel);
        a.beam(BridgeSteel,place(-10.31f,4.07f,halfDepth-.90f),place(10.31f,4.07f,halfDepth-.90f),
            .43f,.58f,steel);
        for (const float side:{-1.f,1.f}) {
            const auto foot=place(side*9.57f,.048f,halfDepth+6.78f);
            boxWithCollision(a,BoardConcrete,foot+up*.27f,{.87f,.54f,.91f},concrete);
            a.beam(BridgeSteel,foot+up*.43f,foot+up*4.09f,.31f,.42f,steel);
            a.obstacle(foot+up*1.89f,{.34f,3.86f,.45f});
            scenicSpot(a,foot+up*3.86f,place(side*4.9f,.082f,halfDepth+13.8f),1080.f,18.f,4000.f);
        }
        for (float side:{-1.f,1.f}) {
            // Angled braces and illuminated lane edges stop short of the opening.
            const float edge=side*9.57f;
            a.beam(BridgeSteel,place(edge,2.1f,halfDepth+6.78f),place(edge,3.99f,halfDepth+2.1f),.21f,.31f,steel);
            a.cube(AnodizedTrim,place(edge,1.35f,halfDepth+6.78f),{.39f,1.57f,.49f},accent);
            a.cube(NeutralDiffuser,place(side*7.33f,3.89f,halfDepth+3.6f),{.105f,.068f,8.44f});
            // Ticket readers on the outside uprights, with cameras tucked
            // beside the lane signs. No new posts in either approach.
            const auto reader=place(edge,1.28f,halfDepth+7.08f);
            a.cube(AnodizedTrim,reader,{.49f,.69f,.18f},dark);
            a.cube(InteriorCool,reader+north*.103f+up*.14f,{.39f,.21f,.055f},blue);
            a.cube(Galvanized,reader+north*.126f-up*.105f,{.36f,.058f,.114f},steel);
            for (float y:{.25f,.42f})
                a.cube(White,place(edge,y,halfDepth+7.25f),{.80f,.086f,.05f},yellow);
            const auto scanner=place(side*7.12f,3.47f,halfDepth+6.01f);
            a.cube(BridgeSteel,scanner+up*.25f,{.078f,.49f,.10f},dark);
            a.cube(PressedSteel,scanner,{.44f,.33f,.62f},steel);
            a.cube(Glass,scanner+north*.323f,{.31f,.2f,.052f},blue);
            arrow(side*3.55f,foot,halfDepth+4.4f,-side);
            for (float dx:{-1.75f,1.75f})
                a.cube(BridgeSteel,place(side*3.55f+dx,3.74f,halfDepth+6.06f),{.07f,.42f,.07f},steel);
        }
        sign(a,site.name,place(0,4.11f,halfDepth+8.28f),21.1f,1.03f,.172f,false);
        sign(a,"P  /  LEVELS 1-6",place(3.55f,3.24f,halfDepth+6.06f),5.9f,.62f,.089f,false);
        sign(a,"EXIT",place(-3.55f,3.24f,halfDepth+6.06f),4.4f,.62f,.114f,false);
        downlight(a,place(0,3.89f,halfDepth+4.3f),14.2f,1950.f,11.f,3950.f);
        a.flush(SceneryLayer::Buildings);
    }
public:
    GarageArt(Art& art,const airport::ParkingGarage& garage,Color color) : a(art),site(garage),accent(color) {}

    void build() {
        surface(a,CityWalk,site.throat,airport::grade+foot,concrete);
        for (unsigned level=0;level<decks;++level) {
            deck(level);
            if (level+1u<decks) ramp(level);
        }
        facade();
        parkingEntry(a,place(10.85f,.06f,halfDepth+10.5f),north,"GARAGE");
        a.art.mapBuildings.push_back({.center=place(0,0,0),.front=north,.right=east,
            .halfWidth=halfWidth,.halfDepth=halfDepth,.landmark=true,.rearWing={},
            .streetAccess=MapStreetAccess{place(0,foot,halfDepth+.07f),{}}});
    }
};

} // namespace

void airportParking(Art& a) {
    constexpr std::array colors{blue,Color{.34f,.67f,.59f,1},Color{.85f,.48f,.25f,1}};
    for (unsigned index=0;index<airport::garages.size();++index)
        GarageArt(a,airport::garages[index],colors[index]).build();
}

} // namespace relay::scenery
