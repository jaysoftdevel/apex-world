#include "art.hpp"
#include "city/stadium.hpp"
#include "mesh_lettering.hpp"
#include <array>
#include <cmath>

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0},east{1,0,0},north{0,0,1};
constexpr Color pearl{.93f,.96f,.99f,1},steel{.52f,.61f,.69f,1},ink{.035f,.055f,.095f,1},
    teal{.055f,.91f,.86f,1},gold{1.f,.55f,.13f,1},coral{1.f,.12f,.29f,1},
    ice{.57f,.84f,1.f,1},warm{1.f,.81f,.56f,1},blue{.12f,.38f,.94f,1};
constexpr int bays=80;
constexpr float tau=6.28318530718f;
constexpr V3 centre=stadium::origin;
V3 point(float x,float y,float z) { return centre+V3{x,y,z}; }
V3 ring(float i,float rx,float rz,float y) {
    const float t=i*(tau/float(bays));
    return point(rx*std::sin(t),y,rz*std::cos(t));
}
float yaw(V3 face) { return std::atan2(face.x,face.z); }

void wash(Art& a,V3 source,V3 target,V3 span,float flux,float range,float cone,Color colour) {
    const auto aim=rf::normalized(target-source);
    auto lamp=stripLight(source,aim,span,.16f,flux,range,cone*.48f,cone,colour);
    lamp.castShadow=false;
    lamp.shadowId=(1ull<<44)+a.art.lights.size();
    a.roadsideLight(lamp,~0u,true);
}
void label(Art& a,V3 at,V3 face,std::string_view text,float w,float h,Color tint) {
    const auto along=rf::cross(up,face);
    const float scale=std::min(w/relay::art::signWidth(text),h/7.f);
    lettering(a,NeutralDiffuser,text,at,along,up,scale,tint);
}
void panel(Art& a,V3 at,V3 face,std::string_view text,float w,float h,Color tint) {
    const auto angle=yaw(face);
    a.cube(AnodizedTrim,at,{w+.15f,h+.16f,.32f},steel,angle);
    a.cube(SignHousing,at+face*.17f,{w,h,.09f},ink,angle);
    a.cube(tint.r>tint.g?NeonRose:NeonMint,at+face*.23f-up*(h*.41f),{w-.18f,h*.052f,.05f},tint,angle);
    label(a,at+face*.25f+up*(h*.04f),face,text,w*.89f,h*.58f,pearl);
}
void field(Art& a) {
    for (int i=0;i<16;++i)
        a.cube(Lawn,point(-56.25f+7.5f*i,.067f,0),{7.5f,.09f,80},
            i%2?Color{.55f,.82f,.62f,1}:Color{.42f,.72f,.55f,1});
    const auto stripe=[&](float x,float z,float w,float h) {
        a.cube(RoadPaint,point(x,.125f,z),{w,.014f,h},pearl);
    };
    stripe(0,0,.15f,68);
    for (float side:{-1.f,1.f}) {
        stripe(0,side*34,105,.15f);
        stripe(side*52.5f,0,.15f,68);
        for (auto [depth,span]:std::array{std::pair{16.5f,40.32f},std::pair{5.5f,18.32f}}) {
            stripe(side*(52.5f-depth),0,.15f,span);
            for (float end:{-1.f,1.f}) stripe(side*(52.5f-depth*.5f),end*span*.5f,depth,.15f);
        }
        stripe(side*41.5f,0,.32f,.32f);
        for (float z:{-3.66f,3.66f}) {
            a.cube(White,point(side*52.5f,1.34f,z),{.13f,2.44f,.13f},pearl);
            a.beam(Steel,point(side*52.5f,2.56f,z),point(side*54.3f,.14f,z),.075f,.075f);
        }
        a.cube(White,point(side*52.5f,2.56f,0),{.13f,.13f,7.44f},pearl);
    }
    for (int i=0;i<bays;++i)
        a.beam(White,ring(float(i),9.15f,9.15f,.13f),ring(float(i+1),9.15f,9.15f,.13f),.14f,.02f,pearl);
    a.flush(SceneryLayer::Ridge);
}

// The three seating decks, aisles and fascia share radial divisions with
// the concourse. The broad bands stay legible from above the ring road.
void seating(Art& a) {
    for (int b=0;b<bays;++b) {
        const float i=float(b),j=i+1.f;
        for (int tier=0;tier<3;++tier) {
            const float m=float(tier);
            const float x=66.f+m*11.4f,z=54.f+m*10.4f,h=1.35f+m*10.6f;
            const auto inner=ring(i,x,z,h),outer=ring(i,x+9.8f,z+9.5f,h+8.f);
            const auto finish=tier==1?coral:((b/4)%3==0?blue:ice);
            a.bucket[Cement].quad(inner,ring(j,x,z,h),ring(j,x+9.8f,z+9.5f,h+8.f),outer,ink,up);
            for (int row=0;row<12;++row) {
                const float f=row/12.f;
                const float height=h+8.f*f;
                const float aisle=b%3==0?.14f:.018f;
                const auto seat=[&](float index,float u) {
                    return ring(index,x+9.8f*u,z+9.5f*u,height+.71f);
                };
                a.bucket[White].quad(seat(i+aisle,f),seat(j-.018f,f),seat(j-.018f,f+.057f),
                    seat(i+aisle,f+.057f),colored(finish,row%2?.78f:1.f),up);
            }
            a.beam(NeutralDiffuser,inner-up*.32f,ring(j,x,z,h-.32f),.17f,.44f,
                b%8<3?teal:pearl);
        }
        if (b%10==9) a.flush(SceneryLayer::Main);
    }
    for (auto end:{east,east*-1.f}) {
        for (float side:{-9.f,9.f})
            a.cube(BridgeSteel,centre+end*88.f+rf::cross(up,end)*side+up*33.f,{.9f,15.f,.9f},ink);
        panel(a,centre+end*87.f+up*33.f,end*-1.f,"G P   2   -   1   U T D",26.f,8.f,teal);
    }
    a.flush();
}

void bowl(Art& a) {
    for (int b=0;b<bays;++b) {
        const float i=float(b),j=i+1.f;
        const auto n=rf::normalized(ring(i+.5f,1.f,1.f,0)-centre);
        const auto base=ring(i,99,84,0),next=ring(j,99,84,0);
        const auto accent=(b/10)%2?teal:coral;
        const auto strip=(b/10)%2?NeonMint:NeonRose;
        const auto ribbon=[&](Finish mat,float x,float z,float low,float high,Color col) {
            a.bucket[mat].quad(ring(i,x,z,low),ring(j,x,z,low),ring(j,x,z,high),ring(i,x,z,high),col,n);
        };
        ribbon(BoardConcrete,99,84,-1,1.15f,steel);
        ribbon(ArchitecturalGlass,99,84,1.15f,8.65f,ice);
        ribbon(PressedSteel,99,84,8.65f,10.4f,steel);
        ribbon(SpandrelGlass,99,84,10.4f,33.6f,ink);
        a.obstacle((base+next)*.5f+up*7.f,{rf::distance(base,next)+.12f,15.f,1.15f},
                   std::atan2(base.z-next.z,next.x-base.x));
        for (float y:{0.f,8.7f,17.4f,25.9f,33.7f}) {
            a.beam(AnodizedTrim,ring(i,99.15f,84.15f,y),ring(j,99.15f,84.15f,y),.6f,.37f,steel);
            if (y>0.f && y<32.f) {
                ribbon(CurtainGlass,99.3f,84.3f,y+.5f,y+4.8f,steel);
                ribbon(b%4==0?InteriorWarm:InteriorCool,99.35f,84.35f,y+2.7f,y+3.78f,warm);
                ribbon(strip,99.6f,84.6f,y+.18f,y+.47f,accent);
            }
        }
        for (float u:{i,i+.5f}) {
            a.beam(AnodizedTrim,ring(u,99.47f,84.47f,0),ring(u,99.47f,84.47f,33.6f),.24f,.27f,steel);
        }
        // Cross-braced exoskeleton with folded silver fins and recessed light.
        const float lift=3.6f*std::cos(i*tau*4.f/bays);
        const float endLift=3.6f*std::cos(j*tau*4.f/bays);
        const auto toe=ring(i,101,86,0),shoulder=ring(j,108,93,35.8f+endLift);
        a.beam(BridgeSteel,toe,shoulder,1.06f,.9f,pearl);
        a.beam(AnodizedTrim,ring(j,101,86,8.4f),ring(i,108,93,35.8f+lift),.56f,.5f,steel);
        a.beam(strip,ring(i,103,88,10),ring(j,109,94,35.8f+endLift),.18f,.18f,accent);
        a.obstacle(toe+up*2.f,{1.44f,5.f,1.44f});
        const auto cap=ring(i,113,98,37.5f+lift),end=ring(j,113,98,37.5f+endLift);
        const auto rim=ring(i,75,60,42.7f+lift*.26f),rimEnd=ring(j,75,60,42.7f+endLift*.26f);
        const auto peak=ring(i+.5f,94.f,79.f,42.2f+.31f*(lift+endLift));
        for (auto [l,r]:std::array{std::pair{cap,end},std::pair{end,rimEnd},std::pair{rimEnd,rim},std::pair{rim,cap}}) {
            a.bucket[CanopyFabric].triangle(l,r,peak,b%2?pearl:ice,up);
            a.beam(AnodizedTrim,l+up*.055f,peak+up*.055f,.14f,.16f,pearl);
            a.bucket[PressedSteel].triangle(r,l,peak,steel,up*-1.f);
        }
        a.art.rainCover.addQuad(cap,end,rimEnd,rim);
        a.beam(BridgeSteel,cap,rim,.52f,.81f,pearl);
        a.beam(AnodizedTrim,cap,end,.95f,1.45f,ink);
        a.beam(strip,cap+up*.48f,end+up*.48f,1.12f,.47f,accent);
        // Recessed soffit fins and individually spaced segments below the
        // continuous roof light trace each wave around the stadium.
        const auto out=n*.55f;
        for (int k=0;k<4;++k) {
            const V3 edge=rf::mix(cap,end,(float(k)+.5f)*.25f)+out;
            const auto toe=edge-n*.59f-up*(1.46f+.26f*float((b+k)%3));
            a.beam(AnodizedTrim,edge, toe,.29f,.22f,steel);
            a.beam(strip,edge+out*.24f-up*.42f,toe+out*.24f,.15f,.14f,pearl);
        }
        a.beam(NeutralDiffuser,rim,rimEnd,.74f,.66f,pearl);
        a.beam(BridgeSteel,ring(i,99,84,30),rim,.41f,.45f,steel);
        a.beam(BridgeSteel,ring(i,99,84,31.2f),cap,.46f,.47f,pearl);
        if (b%5==0) {
            const auto tip=ring(i,108,93,52+lift);
            a.beam(BridgeSteel,ring(i,99,84,24),tip,.88f,.88f,steel);
            a.beam(Galvanized,tip,rim,.16f,.16f);
            a.beam(Galvanized,tip,ring(i+2,112,97,37.6f+endLift),.14f,.14f);
            a.cube(NeutralDiffuser,tip,{.43f,.51f,.43f},coral);
            const auto light=ring(i,110,95,31.f);
            wash(a,light,ring(i,109,94,.1f),rf::cross(up,n)*2.1f,23400.f,51.f,.86f,accent);
        }
        if (b%10==9) a.flush(SceneryLayer::Ridge);
    }
}

// Banks of individually modelled reflectors share one photometric source
// per truss. Light and emissive lens geometry have the same optical centre.
void floodlights(Art& a) {
    for (int b=0;b<bays;b+=10) {
        const float i=float(b)+5.f;
        const auto tower=ring(i,94,79,63);
        const auto normal=rf::normalized(centre+up*63.f-tower),right=rf::cross(up,normal);
        const auto target=ring(i,35,22,.15f);
        const auto aim=rf::normalized(target-tower);
        const auto pitch=rf::normalized(rf::cross(aim,right));
        for (float d:{-3.f,3.f}) {
            const auto head=tower+right*d;
            a.beam(BridgeSteel,ring(i,102,87,28)+right*d,head,1.06f,1.18f,steel);
            a.beam(BridgeSteel,head,ring(i,102,87,28)-right*d,.39f,.39f,pearl);
        }
        for (float row:{-1.f,0.f,1.f}) {
            const auto c=tower+pitch*(row*1.35f);
            a.beam(AnodizedTrim,c-right*8.f,c+right*8.f,1.35f,1.46f,ink);
            for (int k=0;k<12;++k) {
                const auto p=c+right*((float(k)-5.5f)*1.3f)+aim*.99f;
                const auto x=right*.54f,y=pitch*.52f;
                a.bucket[NeutralDiffuser].quad(p-x-y,p+x-y,p+x+y,p-x+y,pearl,aim);
            }
        }
        a.beam(NeutralDiffuser,tower-right*7.9f-aim*1.07f,tower+right*7.9f-aim*1.07f,.54f,.72f,ice);
        wash(a,tower+aim*1.1f,target,right*6.f,286000.f,123.f,.64f,pearl);
    }
    a.flush(SceneryLayer::Ridge);
}


void entries(Art& a) {
    constexpr std::array names{"NORTH  /  A","WEST  /  B","SOUTH  /  C","EAST  /  D"};
    for (int k=0;k<4;++k) {
        const auto face=std::array{north,east,V3{0,0,-1},V3{-1,0,0}}[k];
        const auto along=rf::cross(up,face);
        const auto foot=centre+face*(k%2?100.f:85.f);
        const auto at=[&](float x,float y,float z){return foot+along*x+up*y+face*z;};
        const auto angle=yaw(face);
        const auto accent=k%2?coral:teal;
        // Projecting illuminated nameplate supported at the transfer truss.
        for (float x:{-23.f,-11.f,0.f,11.f,23.f})
            a.beam(BridgeSteel,at(x,31,-6),at(x,28,10),.65f,.7f,steel);
        panel(a,at(0,27,10),face,"GLASSPORT STADIUM",57.f,6.6f,accent);
        a.cube(PressedSteel,at(0,7.2f,6),{43.f,1.f,16.f},pearl,angle);
        const auto strip=k%2?NeonRose:NeonMint;
        // Project the roof identity onto the entry gantry with a pair of
        // illuminated chevrons at each end of the nameplate.
        for (float side:{-1.f,1.f}) {
            for (float x:{25.3f,26.8f}) {
                for (float y:{-1.21f,1.21f})
                    a.beam(strip,at(x*side,27+y,10.36f),at((x-.86f)*side,27,10.36f),.22f,.24f);
            }
            for (int bay=0;bay<5;++bay) {
                const auto x=side*(10.3f+2.36f*float(bay));
                a.cube(AnodizedTrim,at(x,7.23f,14.10f),{.13f,.73f,.25f},steel,angle);
                a.cube(CoolDiffuser,at(x,6.64f,10.f),{.32f,.16f,6.85f},ice,angle);
            }
        }
        a.cube(strip,at(0,6.95f,14.06f),{43.f,.28f,.22f},accent,angle);
        panel(a,at(0,8.7f,13.7f),face,names[k],18.f,2.4f,accent);
        a.art.rainCover.addQuad(at(-21.5f,7,-2),at(-21.5f,7,14),at(21.5f,7,14),at(21.5f,7,-2));
        for (int j=-3;j<=3;++j) {
            float x=6.f*j;
            const auto leg=at(x,3.3f,10.f);
            a.cube(HonedConcrete,leg,{.68f,6.8f,.68f},pearl,angle);
            a.obstacle(leg,{.68f,6.8f,.68f},angle);
            a.cube(NeutralDiffuser,leg+face*.36f,{.14f,5.9f,.06f},accent,angle);
            if (j==3) continue;
            x+=3.f;
            const auto gate=at(x,2.2f,2.2f);
            a.cube(DisplayGlass,gate,{5.8f,4.4f,.22f},ice,angle);
            a.obstacle(gate,{5.8f,4.4f,.22f},angle);
            for (float dx:{-2.85f,-1.43f,0.f,1.43f,2.85f})
                a.cube(AnodizedTrim,gate+along*dx+face*.15f,{.11f,4.38f,.12f},pearl,angle);
            a.cube(WarmDiffuser,at(x,4.82f,2.2f),{5.6f,.63f,.19f},warm,angle);
            a.cube(NeutralDiffuser,at(x,6.61f,8.f),{4.f,.13f,.62f},pearl,angle);
            if ((j+3)%2==0) wash(a,at(x,6.46f,8),at(x,.2f,10),along*1.95f,5600.f,17.f,1.13f,warm);
        }
        for (float side:{-1.f,1.f}) {
            const auto sign=at(26.f*side,4.f,10);
            a.cube(PressedSteel,sign,{3.4f,8.f,1.14f},ink,angle);
            a.obstacle(sign,{3.4f,8.f,1.14f},angle);
            panel(a,sign+face*.64f+up*2.7f,face,"GATE",3.3f,1.7f,accent);
            label(a,sign+face*.65f-up*.58f,face,std::array{"A","B","C","D"}[k],2.65f,3.9f,accent);
            // Ticket and information windows flank the arrival plaza, leaving
            // the central approach and all through aisles clear.
            const float bay=side*36.f;
            const auto body=at(bay,1.66f,7.f);
            a.rounded(PressedSteel,body,{11.4f,3.32f,4.8f},ink,angle);
            a.obstacle(body,{11.4f,3.32f,4.8f},angle);
            a.cube(AnodizedTrim,at(bay,3.36f,7.8f),{12.2f,.21f,6.5f},steel,angle);
            a.cube(NeutralDiffuser,at(bay,3.27f,11.06f),{12.2f,.12f,.09f},accent,angle);
            panel(a,at(bay,3.92f,10.64f),face,side>0.f?"TICKETS":"INFORMATION",8.7f,1.08f,accent);
            a.art.rainCover.addQuad(at(bay-6.1f,3.36f,4.55f),at(bay+6.1f,3.36f,4.55f),
                                    at(bay+6.1f,3.36f,11.05f),at(bay-6.1f,3.36f,11.05f));
            for (float dx:{-3.6f,0.f,3.6f}) {
                a.cube(InteriorWarm,at(bay+dx,1.86f,9.42f),{3.28f,1.67f,.06f},warm,angle);
                a.cube(AnodizedTrim,at(bay+dx,1.01f,9.68f),{3.46f,.13f,.64f},pearl,angle);
                a.cube(SignHousing,at(bay+dx+.83f,1.39f,9.53f),{.7f,.49f,.12f},ink,angle);
                a.cube(NeutralDiffuser,at(bay+dx+.83f,1.39f,9.6f),{.6f,.37f,.03f},ice,angle);
            }
            wash(a,at(bay,3.15f,10.88f),at(bay,.15f,12.f),along*3.2f,1140.f,9.f,1.18f,warm);
        }
        a.flush();
    }
}

void parked(Art& a,V3 p,unsigned seed) {
    constexpr std::array paints{pearl,ink,blue,steel,Color{.55f,.041f,.029f,1},
        Color{.32f,.39f,.39f,1},Color{.67f,.55f,.47f,1}};
    const auto paint=paints[seed%paints.size()];
    const float h=seed%5==1?1.69f:1.41f;
    const float sign=seed%3==0?1.f:-1.f;
    a.rounded(AnodizedTrim,p+up*.64f,{1.9f,.81f,4.48f},paint);
    a.rounded(SpandrelGlass,p+up*(h*.5f+.45f)-north*(.17f*sign),{1.71f,h-.85f,2.45f},ink);
    a.rounded(AnodizedTrim,p+up*h-north*(.28f*sign),{1.51f,.12f,1.91f},paint);
    for (float dx:{-.91f,.91f}) {
        for (float dz:{-1.42f,1.42f})
            a.cube(Rubber,p+V3{dx,.34f,dz},{.21f,.66f,.66f},ink);
        a.cube(White,p+V3{dx*.74f,.85f,2.24f*sign},{.43f,.16f,.06f},pearl);
        a.cube(White,p+V3{dx*.74f,.85f,-2.24f*sign},{.48f,.16f,.06f},coral);
    }
    a.obstacle(p+up*h*.5f,{1.94f,h,4.52f});
}

void parking(Art& a) {
    // Two-sided rows, continuous through aisles and a pair of clear entry
    // lanes. Slot positions stay deterministic across streaming rebuilds.
    const auto mark=[&](float x,float z,float w,float d,Color c) {
        const auto p=point(x,.043f,z),u=east*(w*.5f),v=north*(d*.5f);
        a.bucket[RoadPaint].quad(p-u-v,p-u+v,p+u+v,p+u-v,c,up);
    };
    unsigned serial=0;
    const auto row=[&](float x0,float z,int spaces) {
        constexpr float pitch=2.84f;
        const float span=spaces*pitch;
        mark(x0+span*.5f,z,span,.17f,pearl);
        for (int i=0;i<=spaces;++i) {
            const float x=x0+pitch*float(i);
            mark(x,z,.123f,10.64f,pearl);
            if (i==spaces) continue;
            for (float dir:{-1.f,1.f}) {
                ++serial;
                const auto seed=(serial*2654435761u)^(serial<<15u);
                const auto slot=point(x+pitch*.5f,.024f,z+dir*2.73f);
                if (random01(seed)>.69f) parked(a,slot,seed);
                else if (i%6==0)
                    a.cube(Cement,slot-north*(dir*2.16f)+up*.09f,{1.66f,.18f,.18f},steel);
            }
        }
        a.flush(SceneryLayer::Infrastructure);
    };
    for (int i=0;i<5;++i) {
        const float z=-202.f+17.6f*i;
        row(-50,z,22);
        row(38,z,16);
        if (i>2) row(-80,z,7);
    }
    for (float z:{127.f,144.5f}) {
        row(-101,z,26);
        row(-4,z,21);
    }
    // Keep the P4 driveway open between rows, including its light standards.
    for (float z:{-49.f,-32.f,-15.f,9.f,26.f,43.f}) row(-145.f,z,7);
    for (int i=0;i<3;++i) row(119.f,-52.f+17.6f*i,4);
    for (int i=0;i<24;++i) {
        mark(26,-209.f+float(i)*4.f,.16f,1.64f,gold);
        mark(-14.f,114.f+float(i)*1.6f,.16f,.82f,gold);
    }
    for (int i=0;i<12;++i) mark(14.f+2.f*i,-118,1.f,4.5f,pearl);
    a.flush();
    const auto lamp=[&](float x,float z,V3 approach,std::string_view zone,Color band) {
        const auto pos=point(x,0,z),top=pos+up*12.f;
        a.cube(BoardConcrete,pos+up*.54f,{.93f,1.08f,.93f},steel);
        a.cube(BridgeSteel,pos+up*6.f,{.23f,12,.23f},ink);
        a.obstacle(pos+up*5.96f,{.85f,12,.85f});
        a.cube(AnodizedTrim,top,{4.f,.23f,.59f},ink);
        for (float q:{-1.52f,1.52f})
            a.cube(NeutralDiffuser,top+east*q-up*.18f,{.84f,.15f,.52f},pearl);
        // The wayfinding blade faces both the driveway and returning visitors.
        for (float direction:{1.f,-1.f}) {
            const auto face=approach*direction;
            panel(a,pos+up*4.55f+face*.28f,face,zone,1.32f,1.75f,band);
        }
        wash(a,top-up*.26f,pos,east*1.78f,14500.f,38.f,1.23f,ice);
    };
    for (float z:{-202.f,-166.8f,-131.6f}) for (float x:{-53.f,14.4f,36.f,85.6f})
        lamp(x,z,north*-1.f,"P1",teal);
    for (float x:{-105.f,-24.f,-6.f,59.f}) lamp(x,127.f,north,"P3",teal);
    for (float z:{-49.f,-15.f,43.f}) lamp(-149.f,z,east*-1.f,"P4",coral);
    for (float z:{-52.f,-17.f}) lamp(133.f,z,east,"P2",coral);
    a.flush();
}

void directions(Art& a,const CityLayout& city) {
    const auto totem=[&](float x,float z,V3 face,std::string_view text,Color accent) {
        const V3 base{x,city.elevation(x,z),z};
        const auto along=rf::cross(up,face);
        for (float d:{-3.1f,3.1f}) {
            auto pos=base+along*d+up*2.55f;
            a.cube(BridgeSteel,pos,{.29f,6.5f,.29f},steel,yaw(face));
            a.obstacle(pos,{.31f,6.5f,.31f},yaw(face));
        }
        for (float dir:{-1.f,1.f}) {
            const auto f=face*dir;
            panel(a,base+up*5.9f+f*.19f,f,"STADIUM",8.6f,2.14f,accent);
            panel(a,base+up*3.86f+f*.19f,f,text,8.6f,1.55f,pearl);
        }
        wash(a,base+up*5.7f+face*.65f,base+face*4.f,along*2.5f,5400.f,13.f,1.f,accent);
    };
    totem(-2002,1667,north*-1.f,"P1   SOUTH",teal);
    totem(-1948,1671,north*-1.f,"P1   SOUTH",teal);
    totem(-1898,1777,east,"P2   WEST",coral);
    totem(-2044,2069,north,"P3   NORTH",teal);
    totem(-2179,1916,east*-1.f,"P4   EAST",coral);
    totem(-1924,1711,east,"P1   SOUTH",teal);
    totem(-1882,1810,north,"GATES   B C",teal);
    a.flush();
}
} // namespace

void glassportStadium(Art& art,const CityLayout& city) {
    field(art);
    seating(art);
    bowl(art);
    entries(art);
    floodlights(art);
    parking(art);
    directions(art,city);
}

} // namespace relay::scenery
