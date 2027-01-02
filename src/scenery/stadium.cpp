#include "art.hpp"
#include "city/stadium.hpp"
#include "mesh_lettering.hpp"
#include "venue_detail.hpp"
#include <array>
#include <cmath>

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0},east{1,0,0},north{0,0,1};
constexpr Color pearl{.93f,.96f,.99f,1},steel{.52f,.61f,.69f,1},ink{.035f,.055f,.095f,1},
    teal{.055f,.91f,.86f,1},gold{1.f,.55f,.13f,1},coral{1.f,.12f,.29f,1},
    ice{.57f,.84f,1.f,1},warm{1.f,.81f,.56f,1},blue{.12f,.38f,.94f,1};
constexpr int bays=stadium::bays;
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
    // Build contiguous stepped decks in four-bay chunks. Chairs are paired
    // faces in the same mesh, with no individual objects or draw calls.
    constexpr std::array fabric{Color{.04f,.41f,.49f,1},Color{.69f,.12f,.09f,1},blue};
    for (int b=0;b<bays;++b) {
        const float i=float(b),j=i+1.f;
        const V3 outward=rf::normalized(ring(i+.5f,1,1,0)-centre);
        const V3 inward=outward*-1.f;
        unsigned tier=0;
        for (const auto& deck:stadium::stands) {
            const auto corner=[&](float sector,float r,float y){
                return ring(sector,deck.x+stadium::tread*r,deck.z+stadium::tread*r,deck.base+y);
            };
            const auto front=corner(i,0,0),end=corner(j,0,0);
            a.bucket[BoardConcrete].quad(front-up*2.7f,end-up*2.7f,end,front,ink,inward);
            a.beam(NeutralDiffuser,front-up*.53f,end-up*.53f,.17f,.49f,b%8<3?teal:pearl);
            a.beam(AnodizedTrim,front+up*.72f,end+up*.72f,.06f,.06f,steel);
            a.beam(AnodizedTrim,front,front+up*.72f,.06f,.06f,steel);
            for (int r=0;r<deck.rows;++r) {
                const float f=float(r),y=f*deck.rise;
                const V3 l=corner(i,f,y),h=corner(j,f,y),lo=corner(i,f+1,y),hi=corner(j,f+1,y);
                const V3 left=corner(i,f+.48f,y),right=corner(j,f+.48f,y);
                const float span=rf::distance(left,right);
                const V3 side=(right-left)*(1.f/span);
                const int count=stadium::rowSeats(b,r,span);
                if (!count) {
                    if (r==3) {
                        const V3 mid=(left+right)*.5f;
                        a.cube(SignHousing,mid+up*1.22f,{span,2.52f,.18f},ink,yaw(inward));
                        a.beam(WarmDiffuser,left+up*2.56f,right+up*2.56f,.2f,.17f,warm);
                        a.bucket[Cement].quad(l,h,corner(j,f+5,y),corner(i,f+5,y),steel,up);
                    }
                    continue;
                }
                a.bucket[Cement].quad(l,h,hi,lo,steel,up);
                a.bucket[BoardConcrete].quad(lo,hi,hi+up*deck.rise,lo+up*deck.rise,ink,inward);
                const bool stairs=(b%2)==0;
                if (stairs) {
                    const V3 step=lo+up*(deck.rise*.25f)-outward*.18f;
                    a.cube(Cement,step+side*.65f,{1.27f,deck.rise*.5f,.36f},pearl,yaw(inward));
                }
                const auto tint=(r%12==10 || (b%10==0 && r>15))?pearl:fabric[tier];
                const V3 start=left+side*((span+(stairs?1.27f:0.f)-(count-1)*stadium::seatPitch)*.5f);
                a.art.stadiumSeats+=unsigned(count);
                const V3 w=side*.216f,v=outward*.205f,back=up*.435f+outward*.06f;
                for (int k=0;k<count;++k) {
                    const V3 p=start+side*(float(k)*stadium::seatPitch)+up*.39f;
                    const Color c=colored(tint,.79f+.065f*float((k+3*r+b)%4));
                    a.bucket[White].quad(p-v-w,p-v+w,p+v+w,p+v-w,c,up);
                    a.bucket[White].quad(p+v-w,p+v+w,p+v+w+back,p+v-w+back,c,inward);
                }
            }
            ++tier;
        }
        if (b%4==3) a.flush(SceneryLayer::StadiumInterior);
    }
    for (auto end:{east,east*-1.f}) {
        for (float side:{-9.f,9.f})
            a.cube(BridgeSteel,centre+end*81.f+rf::cross(up,end)*side+up*46.f,{.9f,18.f,.9f},ink);
        panel(a,centre+end*80.f+up*37.f,end*-1.f,"G P   2   -   1   U T D",26.f,8.f,teal);
    }
    a.flush();
}

void bowl(Art& a) {
    for (int b=0;b<bays;++b) {
        const float i=float(b),j=i+1.f;
        const auto n=rf::normalized(ring(i+.5f,1.f,1.f,0)-centre);
        const auto base=ring(i,stadium::shellX,stadium::shellZ,0),next=ring(j,stadium::shellX,stadium::shellZ,0);
        const auto accent=(b/10)%2?teal:coral;
        const auto strip=(b/10)%2?NeonMint:NeonRose;
        const auto ribbon=[&](Finish mat,float x,float z,float low,float high,Color col) {
            a.bucket[mat].quad(ring(i,x,z,low),ring(j,x,z,low),ring(j,x,z,high),ring(i,x,z,high),col,n);
        };
        // A low ticket plinth and open perimeter galleries replace the
        // opaque curtain wall. The cantilevered slabs meet the last tread
        // of each bank. Wide cutouts between portals let the street see in.
        ribbon(BoardConcrete,stadium::shellX,stadium::shellZ,-1.f,1.08f,steel);
        ribbon(PressedSteel,stadium::shellX,stadium::shellZ,1.08f,2.95f,ink);
        for (float y:{1.23f,1.83f,2.43f})
            a.beam(PressedSteel,ring(i,135.2f,122.2f,y),ring(j,135.2f,122.2f,y),.33f,.34f,steel);
        ribbon(WarmDiffuser,135.22f,122.22f,2.82f,2.97f,warm);
        a.obstacle((base+next)*.5f+up*1.35f,{rf::distance(base,next)+.12f,3.2f,1.15f},
                   std::atan2(base.z-next.z,next.x-base.x));
        constexpr std::array bands{teal,coral,ice};
        constexpr std::array led{NeonMint,NeonRose,NeutralDiffuser};
        for (unsigned tier=0;tier<stadium::stands.size();++tier) {
            const auto& d=stadium::stands[tier];
            const float dx=stadium::tread*float(d.rows);
            const float y=d.base+d.rise*float(d.rows-1);
            const float x=d.x+dx,z=d.z+dx;
            const auto tone=bands[tier];
            // Expose the precast treads from below. Their steps line up
            // with the seats, even beyond the individual chair draw range.
            const auto rear0=ring(i,x,z,y-.68f);
            const auto lip0=ring(i,d.x,d.z,d.base-.68f);
            for (int r=0;r<d.rows;++r) {
                const float offset=stadium::tread*float(r);
                const float h=d.base+d.rise*float(r)-.68f;
                const auto edge=[&](float at,float step) {
                    return ring(at,d.x+offset+step,d.z+offset+step,h);
                };
                const auto l=edge(i,0),rgt=edge(j,0);
                const auto p=edge(i,stadium::tread),q=edge(j,stadium::tread);
                a.bucket[BoardConcrete].quad(l,rgt,q,p,steel,up*-1.f);
                if (r+1==d.rows) break;
                const auto rise=up*d.rise;
                a.bucket[White].quad(p,q,q+rise,p+rise,colored(tone,r%4==0?.86f:.47f),n);
                if (r%6==4) {
                    const auto line=up*(d.rise*.13f)+n*.035f;
                    a.beam(led[tier],p+line,q+line,.074f,.082f,colored(tone,.55f));
                }
            }
            a.beam(BridgeSteel,lip0-up*.33f,rear0-up*.33f,.56f,.91f,pearl);
            // The last rows have a continuous coloured seat-back line, cut
            // at each stair. The individual seats in front retain their count.
            const float gap=b%2==0?.14f:.018f;
            for (int row=0;row<3;++row) {
                const float h=y-float(row)*d.rise;
                const float rx=x-stadium::tread*row-.044f,rz=z-stadium::tread*row-.044f;
                a.bucket[White].quad(ring(i+gap,rx,rz,h+.08f),ring(j-.016f,rx,rz,h+.08f),
                    ring(j-.016f,rx,rz,h+.72f),ring(i+gap,rx,rz,h+.72f),colored(tone,.65f),n);
            }
            // Recess alternate sections of the promenade behind the
            // balcony edge. Sight lines stay open between radial supports.
            const bool terrace=(b%5==1 || b%5==2 || b%5==3);
            const float overhang=terrace?1.64f:-1.6f;
            const float bx=stadium::shellX+overhang,bz=stadium::shellZ+overhang;
            const auto rim0=ring(i,bx,bz,y),rim1=ring(j,bx,bz,y);
            const auto inner0=ring(i,x,z,y),inner1=ring(j,x,z,y);
            // Keep the walk around the top row continuous. The wider
            // transfer bridges alternate with open observation bays.
            const float walk=terrace?2.45f:std::min(2.45f,bx-x);
            const auto walk0=ring(i,x+walk,z+walk,y),walk1=ring(j,x+walk,z+walk,y);
            const auto slab=[&](V3 p,V3 q,V3 r,V3 s) {
                const V3 drop=up*.68f;
                a.bucket[Cement].quad(p,q,r,s,pearl,up);
                a.bucket[BoardConcrete].quad(p-drop,s-drop,r-drop,q-drop,steel,up*-1.f);
            };
            slab(inner0,inner1,walk1,walk0);
            const float width=std::min(4.05f,bx-x-walk);
            const auto rail0=ring(i,bx-width,bz-width,y),rail1=ring(j,bx-width,bz-width,y);
            if (width>.001f) slab(rail0,rail1,rim1,rim0);
            if (bx-x-walk-width>.001f && b%5==2) slab(walk0,walk1,rail1,rail0);
            if (bx-x-walk-width>.001f && b%5!=2) {
                a.beam(AnodizedTrim,walk0+up*1.09f,walk1+up*1.09f,.09f,.09f,pearl);
                a.beam(BridgeSteel,walk0-up*.34f,walk1-up*.34f,.23f,.69f,ink);
                a.beam(led[tier],walk0-up*.19f+n*.12f,walk1-up*.19f+n*.12f,.09f,.17f,tone);
                a.beam(AnodizedTrim,rail0+up*1.09f,rail1+up*1.09f,.09f,.09f,pearl);
            }
            a.beam(BridgeSteel,rear0,rim0-up*.68f,.44f,.56f,steel);
            a.beam(BridgeSteel,rim0-up*.42f,rim1-up*.42f,.52f,1.02f,ink);
            a.beam(led[tier],rim0+n*.28f-up*.39f,rim1+n*.28f-up*.39f,.17f,.26f,tone);
            a.beam(AnodizedTrim,rim0+n*.13f,rim1+n*.13f,.29f,.19f,pearl);
            if (b%5==2) {
                constexpr std::array levels{"LEVEL 1","LEVEL 2","LEVEL 3"};
                panel(a,(rim0+rim1)*.5f+n*.51f-up*.34f,n,levels[tier],5.3f,1.31f,tone);
            }
            // Open, thin balustrades, projecting balcony returns and
            // recessed wayfinding strips distinguish the three levels.
            for (float h:{.49f,1.14f})
                a.beam(AnodizedTrim,rim0+up*h,rim1+up*h,.097f,.094f,pearl);
            for (int k=0;k<8;++k) {
                const auto p=rf::mix(rim0,rim1,float(k)/8.f);
                a.beam(AnodizedTrim,p,p+up*1.14f,.085f,.085f,steel);
            }
            if (b%5==1 || b%5==3) {
                const auto u=b%5==1?i:j;
                const auto p=ring(u,stadium::shellX-1.6f,stadium::shellZ-1.6f,y);
                const auto q=ring(u,stadium::shellX+1.64f,stadium::shellZ+1.64f,y);
                a.beam(BridgeSteel,p-up*.42f,q-up*.42f,.52f,1.02f,ink);
                a.beam(AnodizedTrim,p+up*1.14f,q+up*1.14f,.11f,.11f,pearl);
            }
            const auto light0=rf::mix(rim0,rim1,.18f)-n*1.32f-up*.76f;
            const auto light1=rf::mix(rim0,rim1,.82f)-n*1.32f-up*.76f;
            a.beam(WarmDiffuser,light0,light1,.29f,.17f,warm);
        }
        // Keep the folded roof and its original rain/parking footprint.
        // Transfer trusses sit at the cores, leaving three bays open.
        const float lift=3.6f*std::cos(i*tau*4.f/bays);
        const float endLift=3.6f*std::cos(j*tau*4.f/bays);
        const auto toe=ring(i,137.00f,124.00f,0),shoulder=ring(i,141.00f,128.00f,47.8f+lift);
        a.beam(BridgeSteel,toe,shoulder,.77f,.84f,pearl);
        if (b%5==0 || b%5==4) {
            a.beam(AnodizedTrim,toe,ring(j,141.00f,128.00f,47.8f+endLift),.58f,.52f,steel);
            a.beam(strip,toe+n*.30f,ring(j,141.00f,128.00f,47.8f+endLift)+n*.30f,.14f,.17f,accent);
        }
        a.obstacle(toe+up*2.f,{1.44f,5.f,1.44f});
        const auto cap=ring(i,143.00f,130.00f,49.5f+lift),end=ring(j,143.00f,130.00f,49.5f+endLift);
        const auto rim=ring(i,75,60,54.7f+lift*.26f),rimEnd=ring(j,75,60,54.7f+endLift*.26f);
        const auto peak=ring(i+.5f,109.00f,95.00f,54.2f+.31f*(lift+endLift));
        // A shared curved edge for the roof skins, fascia and luminous
        // band avoids separate bright beads when a bay spans a few pixels.
        const auto panelFace=[&](V3 l,V3 r) {
            a.bucket[CanopyFabric].triangle(l,r,peak,b%2?pearl:ice,up);
            a.bucket[PressedSteel].triangle(r,l,peak,steel,up*-1.f);
        };
        auto outer=cap,inner=rim;
        for (unsigned segment=1;segment<=4;++segment) {
            const float angle=i+float(segment)*.25f;
            const float wave=3.6f*std::cos(angle*tau*4.f/bays);
            const auto nextOuter=segment==4?end:ring(angle,143,130,49.5f+wave);
            const auto nextInner=segment==4?rimEnd:ring(angle,75,60,54.7f+wave*.26f);
            panelFace(outer,nextOuter);
            panelFace(nextInner,inner);
            a.art.rainCover.addQuad(outer,nextOuter,nextInner,inner);
            a.beam(AnodizedTrim,outer,nextOuter,.95f,1.45f,ink);
            a.beam(strip,outer+up*.48f,nextOuter+up*.48f,1.16f,.72f,accent);
            a.beam(NeutralDiffuser,inner,nextInner,.78f,.76f,pearl);
            outer=nextOuter;
            inner=nextInner;
        }
        panelFace(end,rimEnd);
        panelFace(rim,cap);
        for (auto l:std::array{cap,end,rimEnd,rim})
            a.beam(AnodizedTrim,l+up*.055f,peak+up*.055f,.14f,.16f,pearl);
        a.beam(BridgeSteel,cap,rim,.52f,.81f,pearl);
        // Recessed soffit fins and individually spaced segments below the
        // continuous roof light trace each wave around the stadium.
        const auto out=n*.55f;
        for (int k=0;k<4;++k) {
            const float angle=i+(float(k)+.5f)*.25f;
            const V3 edge=ring(angle,143,130,49.5f+3.6f*std::cos(angle*tau*4.f/bays))+out;
            const auto toe=edge-n*.59f-up*(1.46f+.26f*float((b+k)%3));
            a.beam(AnodizedTrim,edge, toe,.29f,.22f,steel);
            a.beam(strip,edge+out*.24f-up*.42f,toe+out*.24f,.15f,.14f,pearl);
        }
        a.beam(BridgeSteel,ring(i,stadium::shellX,stadium::shellZ,42),rim,.41f,.45f,steel);
        a.beam(BridgeSteel,ring(i,stadium::shellX,stadium::shellZ,43.2f),cap,.46f,.47f,pearl);
        if (b%5==0) {
            const auto tip=ring(i,141.00f,128.00f,64+lift);
            a.beam(BridgeSteel,ring(i,stadium::shellX,stadium::shellZ,37),tip,.88f,.88f,steel);
            a.beam(Galvanized,tip,rim,.16f,.16f);
            a.beam(Galvanized,tip,ring(i+2,145.00f,132.00f,49.6f+endLift),.14f,.14f);
            a.cube(NeutralDiffuser,tip,{.43f,.51f,.43f},coral);
            const auto light=ring(i,143.00f,130.00f,43.f);
            wash(a,light,ring(i,142.00f,129.00f,.1f),rf::cross(up,n)*2.1f,31600.f,65.f,.86f,accent);
        }
        if (b%10==9) a.flush(SceneryLayer::Ridge);
    }
}

// Banks of individually modelled reflectors share one photometric source
// per truss. Light and emissive lens geometry have the same optical centre.
void floodlights(Art& a) {
    for (int b=0;b<bays;b+=10) {
        const float i=float(b)+5.f;
        const auto tower=ring(i,109.00f,95.00f,76);
        const auto normal=rf::normalized(centre+up*63.f-tower),right=rf::cross(up,normal);
        const auto target=ring(i,35,22,.15f);
        const auto aim=rf::normalized(target-tower);
        const auto pitch=rf::normalized(rf::cross(aim,right));
        for (float d:{-3.f,3.f}) {
            const auto head=tower+right*d;
            a.beam(BridgeSteel,ring(i,138.00f,125.00f,40)+right*d,head,1.06f,1.18f,steel);
            a.beam(BridgeSteel,head,ring(i,138.00f,125.00f,40)-right*d,.39f,.39f,pearl);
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
        wash(a,tower+aim*1.1f,target,right*6.f,375000.f,155.f,.64f,pearl);
    }
    a.flush(SceneryLayer::Ridge);
}


void entries(Art& a) {
    constexpr std::array names{"NORTH  /  A","WEST  /  B","SOUTH  /  C","EAST  /  D"};
    for (int k=0;k<4;++k) {
        const auto face=std::array{north,east,V3{0,0,-1},V3{-1,0,0}}[k];
        const auto along=rf::cross(up,face);
        const auto foot=centre+face*(k%2?136.f:123.f);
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
            a.cube(PressedSteel,gate,{5.8f,4.4f,.22f},ink,angle);
            for (int rib=-8;rib<=8;++rib)
                a.cube(AnodizedTrim,gate+along*(float(rib)*.32f)+face*.12f,{.048f,4.35f,.08f},steel,angle);
            for (float dx:{-2.1f,-.7f,.7f,2.1f}) {
                const auto validator=gate+along*dx+face*1.44f-up*1.62f;
                a.cube(PressedSteel,validator,{.29f,1.16f,1.51f},steel,angle);
                a.cube(NeonMint,validator+up*.59f,{.24f,.06f,.45f},teal,angle);
            }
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

        // Each transfer bay gets an individually identified checkpoint.
        // Leave the validator islands and the clear lane between them intact.
        constexpr std::array lanes{"1","2","3","4","5","6"};
        for (int j=-3;j<=3;++j) {
            const float leg=6.f*j;
            for (float s:{-1.f,1.f})
                a.beam(AnodizedTrim,at(leg,5.32f,10),at(leg+1.53f*s,6.69f,10),.19f,.24f,steel);
            a.cube(AnodizedTrim,at(leg,.18f,10),{.71f,.34f,.71f},ink,angle);
            if (j==3) continue;
            const float x=leg+3.f;
            const auto sign=at(x,5.65f,10);
            a.cube(AnodizedTrim,sign,{1.44f,1.12f,.18f},ink,angle);
            for (float dx:{-.49f,.49f})
                a.cube(AnodizedTrim,at(x+dx,6.44f,10),{.074f,.53f,.09f},steel,angle);
            label(a,sign+face*.106f,face,lanes[j+3],.85f,.74f,accent);
            for (float dx:{-2.1f,-.7f,.7f,2.1f}) {
                venue::reader({a,at(x+dx,.86f,4.395f),face});
                a.cube(AnodizedTrim,at(x+dx,.13f,3.64f),{.30f,.19f,1.52f},ink,angle);
            }
        }
        for (float side:{-1.f,1.f}) {
            const float bay=side*36.f;
            // Each booth has a shutter, lower counter grille and a locked
            // staff return. The camera looks out over the queue.
            venue::camera({a,at(bay-side*4.99f,2.82f,9.40f),face});
            venue::serviceDoor({a,at(bay+side*5.7f,0,7.f),along*side},accent);
            a.cube(AnodizedTrim,at(bay,2.79f,9.53f),{10.84f,.22f,.33f},steel,angle);
            a.cube(White,at(bay,.31f,9.405f),{10.85f,.107f,.037f},accent,angle);
            for (float dx:{-3.6f,0.f,3.6f}) {
                const float x=bay+dx;
                venue::transaction({a,at(x-.32f,1.075f,9.45f),face});
                for (float end:{-1.f,1.f})
                    a.cube(AnodizedTrim,at(x+end*1.63f,1.87f,9.49f),{.081f,1.7f,.125f},steel,angle);
                a.cube(AnodizedTrim,at(x,2.27f,9.486f),{3.24f,.078f,.105f},ink,angle);
                a.cube(AnodizedTrim,at(x+.83f,1.116f,9.53f),{.124f,.13f,.106f},ink,angle);
                for (float end:{-1.f,1.f})
                    a.beam(AnodizedTrim,at(x+end*1.19f,.58f,9.4f),at(x+end*1.19f,.96f,9.89f),.087f,.087f,steel);
            }
        }
        a.flush(SceneryLayer::ArchitectureDetail);
    }
}

void parkingGate(Art& a,const stadium::Drive& road,std::string_view name,Color band) {
    const auto foot=road.gate,face=road.out,along=rf::cross(up,face);
    const auto angle=yaw(face);
    const auto at=[&](float x,float y,float z){return foot+along*x+up*y+face*z;};
    ++a.art.stadiumParkingGates;
    for (float side:{-1.f,1.f}) {
        const auto island=at(side*6.86f,.14f,0);
        a.cube(HonedConcrete,island,{1.9f,.28f,6.f},pearl,angle);
        const auto post=at(side*6.86f,2.88f,0);
        a.cube(PressedSteel,post,{.64f,5.75f,.85f},ink,angle);
        a.obstacle(post,{1.84f,5.76f,5.85f},angle);
        a.cube(AnodizedTrim,at(side*6.86f,1.08f,1.65f),{1.72f,1.82f,1.82f},steel,angle);
        a.cube(SignHousing,at(side*6.86f,2.38f,1.65f),{1.76f,.86f,1.86f},ink,angle);
        a.cube(PressedSteel,at(side*6.86f,2.92f,1.65f),{2.04f,.22f,2.17f},pearl,angle);
        // Booms are raised on both sides. A full two-lane throat stays open.
        for (int j=0;j<9;++j)
            a.cube(j%2?White:PressedSteel,at(side*5.91f,1.18f+.45f*j,2.14f),
                   {.17f,.45f,.13f},j%2?pearl:coral,angle);
        a.cube(NeonMint,at(side*3.f,5.24f,.27f),{.97f,.15f,.23f},teal,angle);
        a.cube(NeutralDiffuser,at(side*3.f,5.35f,-.2f),{1.68f,.13f,.46f},pearl,angle);
    }
    a.cube(BridgeSteel,at(0,5.68f,0),{15.8f,.48f,1.15f},steel,angle);
    panel(a,at(0,6.51f,.46f),face,name,13.7f,1.94f,band);
    panel(a,at(0,6.51f,-.46f),face*-1.f,road.highway=="M40"?"EXIT  M40":"EXIT  M45",13.7f,1.94f,teal);
    wash(a,at(0,5.29f,0),at(0,.15f,1),along*3.1f,6900.f,22.f,1.24f,warm);
    a.flush();

    // Mirror both service islands in the local driveway frame. Hardware
    // stays behind the existing raised arms, including at the skew gates.
    for (float side:{-1.f,1.f}) {
        const float x=side*6.86f;
        const venue::Face window{a,at(x,0,2.58f),face};
        for (float s:{-1.f,1.f}) {
            window.box(AnodizedTrim,s*.82f,2.38f,.016f,{.082f,.87f,.069f},pearl);
            window.plate(White,s*.41f,2.38f,.012f,.724f,.69f,{.18f,.34f,.42f,1});
            window.box(White,s*.66f,.49f,-.009f,{.196f,.36f,.076f},gold);
        }
        window.box(White,0,1.86f,.029f,{1.72f,.125f,.23f},band);
        window.box(NeutralDiffuser,0,2.825f,.115f,{1.32f,.048f,.07f},warm);
        venue::reader({a,at(x-side*.46f,1.32f,2.56f),face});
        venue::louvres({a,at(x+side*.26f,1.09f,2.56f),face},.69f,.75f);
        // Hinge and protective housing on the lane edge of each kiosk.
        a.cube(AnodizedTrim,at(x-side*.89f,1.21f,2.15f),{.235f,.51f,.46f},ink,angle);
        a.cube(White,at(x-side*.89f,1.21f,2.401f),{.196f,.29f,.055f},gold,angle);
        a.cube(AnodizedTrim,at(x-side*.89f,1.21f,2.447f),{.102f,.112f,.062f},steel,angle);
        // The returning driver sees a glazed rear window and steel service panel.
        const venue::Face back{a,at(x,0,.72f),face*-1.f};
        back.plate(White,0,2.38f,.009f,1.54f,.69f,{.13f,.27f,.32f,1});
        back.box(AnodizedTrim,0,1.92f,0,{1.79f,.081f,.18f},pearl);
        back.box(AnodizedTrim,0,1.16f,-.003f,{1.51f,1.14f,.065f},ink);
        back.plate(White,0,1.16f,.037f,1.38f,1.01f,steel);
        back.plate(White,side*.54f,1.17f,.046f,.075f,.33f,ink);
        venue::camera({a,at(x,4.26f,.424f),face});
        venue::camera({a,at(x,4.26f,-.424f),face*-1.f});
        a.beam(AnodizedTrim,at(x,4.07f,0),at(side*5.35f,5.51f,0),.171f,.196f,steel);
        for (float y:{.68f,1.06f,1.44f})
            a.cube(White,at(x,y,0),{.66f,.17f,.87f},gold,angle);
    }
    a.flush(SceneryLayer::ArchitectureDetail);
}

void parking(Art& a,const CityLayout& city) {
    const auto mark=[&](V3 p,float w,float d,Color c) {
        const auto u=east*(w*.5f),v=north*(d*.5f);
        p.y+=.043f;
        a.bucket[RoadPaint].quad(p-u-v,p-u+v,p+u+v,p+u-v,c,up);
    };
    const auto row=[&](V3 start,int spaces) {
        if (spaces<=0) return;
        constexpr float pitch=2.65f;
        for (int bay=0;bay<spaces;++bay)
            mark(start+east*((float(bay)+.5f)*pitch),pitch,.13f,pearl);
        for (int i=0;i<=spaces;++i) {
            const auto corner=start+east*(pitch*float(i));
            mark(corner,.108f,10.48f,pearl);
            if (i==spaces) continue;
            for (float dir:{-1.f,1.f}) {
                const auto serial=++a.art.stadiumParkingSpaces;
                const auto seed=(serial*2654435761u)^(serial<<15u);
                // Record the actual stall. The common parking pass selects
                // the street vehicle, its paint, LODs and collision shape.
                const auto slot=corner+V3{pitch*.5f,0.f,dir*2.66f};
                const auto forward=north*((seed&16u)?dir:-dir);
                a.art.parkingBays.push_back({slot,forward,pitch-.11f,5.14f,seed,false});
            }
        }
    };
    const auto lamp=[&](V3 pos,V3 approach,std::string_view zone,Color band) {
        const auto top=pos+up*12.f;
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
    constexpr std::array names{"P1  SOUTH","P2  WEST","P3  NORTH","P4  DROP OFF","P5  BLUE",
        "P6  CLUB","P7  GOLD","P8  NORTH","P9  EAST","P10  SOUTH"};
    constexpr std::array zones{"P1","P2","P3","P4","P5","P6","P7","P8","P9","P10"};
    for (unsigned k=0;k<stadium::drives.size();++k) {
        const auto& road=stadium::drives[k];
        const auto& lot=stadium::lots[road.lot];
        const Color band=k%2?coral:teal;
        parkingGate(a,road,names[k],band);
        // Follow the grade down to the kerb, stopping short of traffic lanes.
        const auto paint=[&](float d,float side) {
            auto p=road.gate+road.out*d+rf::cross(up,road.out)*side;
            p.y=city.elevation(p.x,p.z)+.043f;
            return p;
        };
        for (float d=1.f;d<road.length-12.f;d+=4.f)
            a.bucket[RoadPaint].quad(paint(d,-.07f),paint(d+1.82f,-.07f),
                paint(d+1.82f,.07f),paint(d,.07f),gold,up);
        a.flush(SceneryLayer::Infrastructure);
        if (k==1 || k==3) continue; // transfer and drop-off plazas
        const float x=road.gate.x;
        const float dir=road.out.z<0.f?1.f:-1.f;
        const float entry=dir>0.f?lot.z0:lot.z1;
        const float depth=k==0?71.f:k==2?35.f:lot.z1-lot.z0;
        // Leave the turn from the skewed gates into the central aisle clear.
        for (float d=15.f;d<depth-6.f;d+=4.f)
            mark({x,lot.level,entry+dir*d},.14f,1.82f,gold);
        // 5.24 m stalls, at least 7 m cross aisles. Both arms have a
        // return lane at the far end, including the two short main lots.
        int line=0;
        for (float d=19.f;d<depth-12.5f;d+=17.6f,++line) {
            const float z=entry+d*dir;
            const int left=int((x-9.f-lot.x0-8.f)/2.65f),right=int((lot.x1-8.f-x-9.f)/2.65f);
            row({x-9.f-float(left)*2.65f,lot.level,z},left);
            row({x+9.f,lot.level,z},right);
            if (line%2==0) for (float side:{-1.f,1.f})
                lamp({x+side*8.15f,lot.level,z},north*-dir,zones[k],band);
            a.flush(SceneryLayer::Infrastructure);
        }
    }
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
    totem(-2002,1667,stadium::drives[0].out,"P1   SOUTH",teal);
    totem(-1948,1671,stadium::drives[0].out,"P1   SOUTH",teal);
    totem(-1898,1787,stadium::drives[1].out,"P2   WEST",coral);
    totem(-2044,2069,stadium::drives[2].out,"P3   NORTH",teal);
    totem(-2179,1916,stadium::drives[3].out,"P4   EAST",coral);
    totem(-1924,1711,east,"P1   SOUTH",teal);
    totem(-1882,1819,north,"GATES   B C",teal);
    a.flush();
}
} // namespace

void glassportStadium(Art& art,const CityLayout& city) {
    field(art);
    seating(art);
    bowl(art);
    entries(art);
    floodlights(art);
    parking(art,city);
    directions(art,city);
}

} // namespace relay::scenery
