#include "city_monuments.hpp"

#include <cmath>

namespace relay::scenery {
namespace {

constexpr V3 plazaCenter{0,0,-12};
constexpr Color limestone{.93f,.87f,.73f,1}, sandstone{.86f,.70f,.53f,1};
constexpr Color mortar{.73f,.70f,.63f,1}, antiqueBronze{.52f,.67f,.55f,1};
constexpr Color brightBronze{.80f,.68f,.44f,1}, lead{.62f,.70f,.65f,1};
constexpr Color iron{.43f,.47f,.44f,1};
// Fine mineral grain gives the hand-cut profiles clean edges under raking spotlights.
constexpr Finish cutStone=LimeRender;

struct ProfileRing { float height,radius; };

// The profile shares normals through the tapered shaft and dome panels. End rings
// remain open where a face is covered by a separately modeled cornice or glazing cap.
void roundProfile(Art& a,Finish finish,V3 center,std::span<const ProfileRing> profile,unsigned sectors,
                  Color color,unsigned flutes=0) {
    auto& mesh=a.bucket[finish];
    const auto vertex=[&](unsigned row,unsigned sector) {
        const auto [height,radius]=profile[row];
        const float u=float(sector)/float(sectors);
        const float theta=2.f*rf::pi*u;
        const float phase=float(flutes)*theta;
        const float trough=.5f+.5f*std::cos(phase);
        const float channel=flutes?.081f*trough*trough:0.f;
        const float tread=flutes?.081f*float(flutes)*trough*std::sin(phase):0.f;
        const auto before=row>0u?profile[row-1u]:profile[row];
        const auto after=row+1u<profile.size()?profile[row+1u]:profile[row];
        const float drdy=(after.radius-before.radius)/std::max(.0001f,after.height-before.height);
        const V3 outward{std::sin(theta),0,std::cos(theta)};
        const V3 tangent{std::cos(theta),0,-std::sin(theta)};
        const auto normal=rf::normalized(outward+V3{0,-drdy,0}-tangent*(tread/std::max(.08f,radius)));
        return gfx::Vertex{center+outward*(radius-channel)+V3{0,height,0},normal,color,u*2.f*rf::pi*profile.front().radius*.62f,
            height*.56f};
    };
    for (unsigned row=0;row+1u<profile.size();++row) {
        for (unsigned sector=0;sector<sectors;++sector)
            mesh.smoothQuad(vertex(row,sector),vertex(row,sector+1u),vertex(row+1u,sector+1u),vertex(row+1u,sector));
    }
}

void inscription(Art& a,std::string_view title,std::string_view date,V3 center,float width,float height) {
    const Color face{.41f,.49f,.42f,1};
    a.rounded(cutStone,center,{width+.23f,height+.20f,.22f},sandstone);
    a.rounded(OxidizedZinc,center+V3{0,0,.135f},{width,height,.058f},face);
    // Bronze reveal and recessed picture light above the engraved panel.
    for (const float side:{-1.f,1.f}) {
        a.cube(CopperPanel,center+V3{side*(width*.5f+.026f),0,.145f},{.052f,height+.086f,.073f},brightBronze);
        a.cube(CopperPanel,center+V3{0,side*(height*.5f+.026f),.145f},{width,.052f,.075f},brightBronze);
    }
    a.cube(CopperPanel,center+V3{0,height*.50f,.244f},{width*.73f,.063f,.18f},brightBronze);
    a.cube(WarmDiffuser,center+V3{0,height*.50f-.038f,.245f},{width*.66f,.018f,.068f});
    const float scale=std::min(height*.064f,(width-.23f)/(5.9f*float(title.size())));
    lettering(a,BacklitSign,title,center+V3{0,height*.14f,.171f},{1,0,0},{0,1,0},scale,{.92f,.86f,.68f,1});
    lettering(a,SignWhite,date,center+V3{0,-height*.28f,.171f},{1,0,0},{0,1,0},scale*.60f,{.88f,.76f,.53f,1});
    for (const float x:{-1.f,1.f}) for (const float y:{-1.f,1.f})
        a.rounded(CopperPanel,center+V3{x*(width*.5f-.078f),y*(height*.5f-.065f),.162f},{.041f,.043f,.022f},brightBronze);
}

void shipRelief(Art& a,V3 center,float radius) {
    const auto z=center.z;
    a.rounded(WeatheredMetal,center,{2.22f*radius,2.38f*radius,.11f},iron);
    a.rounded(OxidizedZinc,center+V3{0,0,.064f},{2.f*radius,2.14f*radius,.050f},antiqueBronze);
    const auto at=[&](float x,float y,float depth=.096f) { return center+V3{x*radius,y*radius,depth}; };
    auto& copper=a.bucket[CopperPanel];
    const V3 outward{0,0,1};
    copper.quad(at(-.74f,-.21f),at(-.52f,-.48f),at(.42f,-.48f),at(.74f,-.21f),brightBronze,outward);
    copper.triangle(at(-.05f,.76f),at(.62f,-.12f),at(-.05f,-.12f),brightBronze,outward);
    copper.triangle(at(-.16f,.53f),at(-.18f,-.11f),at(-.68f,-.11f),antiqueBronze,outward);
    a.beam(CopperPanel,at(-.10f,-.23f),at(-.10f,.83f),radius*.057f,.027f,brightBronze);
    for (const float line:{-.61f,-.78f}) {
        std::array<V3,11> wave;
        for (unsigned i=0;i<wave.size();++i) {
            const float p=float(i)/float(wave.size()-1u);
            wave[i]={center.x+rf::mix(-.80f,.80f,p)*radius,
                center.y+(line+.053f*std::sin(p*rf::pi*5.f))*radius,z+.10f};
        }
        a.pipe(CopperPanel,wave,.018f*radius,brightBronze);
    }
}

void memorialArch(Art& a,bool detail) {
    constexpr float base=-12.f,spring=5.1f,inner=3.45f,front=1.62f;
    if (detail) {
        for (float side:{-1.f,1.f}) {
            const float x=side*4.28f;
            shipRelief(a,{x,3.04f,base+front+.230f},.39f);
            for (float y:{1.23f,4.18f}) {
                const float z=base+front+.175f;
                a.beam(cutStone,{x-.58f,y,z},{x+.58f,y,z},.10f,.10f,sandstone);
            }
            // The rope moulding follows the outer edge of the carved maritime plaque.
            for (int tooth=0;tooth<8;++tooth) {
                const V3 seam{x-.53f+float(tooth)*.1514f,1.42f,base+front+.202f};
                a.beam(CopperPanel,seam,seam+V3{.072f,.12f,0},.034f,.036f,antiqueBronze);
            }
        }
        inscription(a,"MARINERS' MEMORIAL","GLASSPORT HARBOUR  /  1874",{0,9.52f,base+1.93f},7.68f,.75f);
        return;
    }
    const auto point=[&](float radius,float theta,float z) {
        return V3{radius*std::cos(theta),spring+radius*std::sin(theta),base+z};
    };
    for (float side:{-1.f,1.f}) {
        const float x=side*4.28f;
        a.rounded(cutStone,{x,.13f,base},{2.50f,.26f,3.85f},sandstone);
        a.rounded(cutStone,{x,2.63f,base},{1.73f,4.74f,3.16f},mortar);
        a.obstacle({x,2.52f,base},{1.91f,5.04f,3.55f});
        for (int course=0;course<9;++course) {
            const float width=course==0?2.36f:1.75f;
            a.rounded(cutStone,{x,.29f+float(course)*.565f,base},{width,.55f,front*2.f+.14f},
                colored(limestone,.88f+.10f*random01(unsigned(course)*27u+117u)));
        }
        a.rounded(cutStone,{x,4.92f,base},{2.18f,.31f,3.51f},sandstone);
        a.rounded(cutStone,{x,2.56f,base+front+.101f},{1.24f,3.90f,.27f},limestone);
        a.rounded(RusticatedStone,{x,2.56f,base+front+.242f},{.96f,3.58f,.056f},colored(sandstone,.86f));
    }
    // A continuous mortared vault fills the thin recessed joints between individual stones.
    constexpr unsigned stones=23;
    for (unsigned i=0;i<stones;++i) {
        const float begin=rf::pi*float(i)/stones,end=rf::pi*float(i+1u)/stones;
        const float start=begin+.0022f,finish=end-.0022f,mid=(begin+end)*.5f;
        const float depth=i==stones/2u?front+.24f:front+.034f;
        const auto stone=colored(limestone,.87f+.12f*random01(i*39u+25u));
        auto& vault=a.bucket[cutStone];
        vault.quad(point(inner+.013f,begin,-front),point(inner+.013f,end,-front),
            point(inner+.013f,end,front),point(inner+.013f,begin,front),mortar,{-std::cos(mid),-std::sin(mid),0});
        for (const float face:{-1.f,1.f}) {
            auto& voussoir=a.bucket[cutStone];
            voussoir.quad(point(inner,start,face*depth),point(4.97f,start,face*depth),
                point(4.97f,finish,face*depth),point(inner,finish,face*depth),stone,{0,0,face});
            voussoir.quad(point(3.47f,begin,face*(front+.172f)),point(3.59f,begin,face*(front+.218f)),
                point(3.59f,end,face*(front+.218f)),point(3.47f,end,face*(front+.172f)),sandstone,{0,0,face});
            voussoir.quad(point(4.86f,begin,face*(front+.125f)),point(4.99f,begin,face*(front+.154f)),
                point(4.99f,end,face*(front+.154f)),point(4.86f,end,face*(front+.125f)),limestone,{0,0,face});
        }
        a.bucket[cutStone].quad(point(4.96f,begin,-front),point(4.96f,end,-front),
            point(4.96f,end,front),point(4.96f,begin,front),limestone,{std::cos(mid),std::sin(mid),0});
    }
    a.rounded(cutStone,{0,9.84f,base},{10.24f,.59f,3.71f},limestone);
    a.rounded(cutStone,{0,10.22f,base},{10.62f,.29f,3.88f},sandstone);
    a.rounded(CopperPanel,{0,10.43f,base},{9.32f,.23f,3.02f},antiqueBronze);
    a.rounded(cutStone,{0,10.67f,base},{2.35f,.31f,2.30f},sandstone);
    a.rounded(cutStone,{0,10.94f,base},{1.81f,.25f,1.91f},limestone);
    shipRelief(a,{0,11.02f,base+.92f},.43f);
}

void foundersColumn(Art& a,bool detail) {
    const auto center=plazaCenter;
    if (detail) {
        inscription(a,"FOUNDERS' COLUMN","THE FIRST CHARTER  /  1828",center+V3{0,1.59f,2.09f},3.41f,.84f);
        for (float sign:{-1.f,1.f}) {
            a.rounded(OxidizedZinc,center+V3{sign*1.942f,1.53f,0},{.057f,.96f,1.86f},antiqueBronze);
            for (int line=0;line<5;++line)
                a.rounded(CopperPanel,center+V3{sign*1.979f,1.23f+float(line)*.14f,0},{.026f,.024f,1.50f},brightBronze);
        }
        return;
    }
    for (int stair=0;stair<5;++stair) {
        const float width=8.6f-.82f*float(stair);
        a.rounded(cutStone,center+V3{0,.11f+float(stair)*.22f,0},{width,.222f,width},
            colored(limestone,.88f+.027f*float(stair)));
    }
    a.obstacle(center+V3{0,.60f,0},{6.95f,1.20f,6.95f});
    a.rounded(cutStone,center+V3{0,1.18f,0},{4.27f,.20f,4.27f},sandstone);
    a.rounded(cutStone,center+V3{0,1.72f,0},{3.92f,1.12f,3.92f},limestone);
    a.rounded(cutStone,center+V3{0,2.34f,0},{4.16f,.19f,4.16f},sandstone);
    constexpr std::array foot{ProfileRing{2.32f,1.61f},ProfileRing{2.43f,1.69f},ProfileRing{2.52f,1.67f},
        ProfileRing{2.66f,1.54f},ProfileRing{2.77f,1.46f},ProfileRing{2.95f,1.50f},ProfileRing{3.10f,1.42f}};
    roundProfile(a,cutStone,center,foot,40,limestone);
    constexpr std::array shaft{ProfileRing{3.05f,1.43f},ProfileRing{4.83f,1.423f},ProfileRing{6.91f,1.39f},
        ProfileRing{9.20f,1.347f},ProfileRing{11.35f,1.262f},ProfileRing{13.62f,1.18f}};
    roundProfile(a,cutStone,center,shaft,112,limestone,16);
    constexpr std::array cap{ProfileRing{13.53f,1.19f},ProfileRing{13.72f,1.27f},ProfileRing{13.86f,1.28f},
        ProfileRing{14.00f,1.42f},ProfileRing{14.16f,1.60f},ProfileRing{14.29f,1.63f}};
    roundProfile(a,cutStone,center,cap,40,sandstone);
    a.rounded(cutStone,center+V3{0,14.43f,0},{3.23f,.31f,3.23f},limestone);
    a.cyl(OxidizedZinc,center+V3{0,14.73f,0},{2.05f,.30f,2.05f},antiqueBronze);

    const V3 stern=center+V3{-.80f,15.10f,0},bow=center+V3{.93f,15.27f,0};
    for (float face:{-1.f,1.f}) a.bucket[CopperPanel].quad(stern+V3{0,0,face*.31f},
        center+V3{-.49f,14.90f,face*.25f},center+V3{.50f,14.90f,face*.25f},
        bow+V3{0,0,face*.18f},antiqueBronze,{0,0,face});
    const V3 mast=center+V3{-.14f,15.03f,0};
    a.pipe(CopperPanel,std::array{mast,mast+V3{0,2.24f,0}},.08f,brightBronze);
    auto& sail=a.bucket[CopperPanel];
    for (float face:{-1.f,1.f}) {
        const V3 top=mast+V3{0,2.10f,0},foot=mast+V3{0,.37f,0};
        const V3 corner=mast+V3{1.15f,.34f,0},belly=mast+V3{.43f,.87f,face*.22f};
        sail.triangle(top,belly,foot,antiqueBronze,{0,0,face});
        sail.triangle(top,corner,belly,brightBronze,{0,0,face});
        sail.triangle(belly,corner,foot,antiqueBronze,{0,0,face});
    }
    a.beam(CopperPanel,mast+V3{0,2.11f,0},stern,.031f,.031f,brightBronze);
}

void archedSlit(Art& a,V3 center,float radius,float height,float yaw,Color tone) {
    auto& wall=a.bucket[cutStone];
    auto& recess=a.bucket[Charcoal];
    const auto at=[&](float x,float y,float z) { return center+rf::rotate({x,y,z},yaw); };
    const auto forward=rf::rotate({0,0,1},yaw);
    recess.quad(at(-radius,0,.021f),at(radius,0,.021f),at(radius,height,.021f),at(-radius,height,.021f),
        iron,forward);
    constexpr unsigned segments=12;
    for (unsigned i=0;i<segments;++i) {
        const float start=rf::pi*float(i)/segments,end=rf::pi*float(i+1u)/segments;
        const auto arc=[&](float scale,float angle,float depth) {
            return at(std::cos(angle)*scale,height+std::sin(angle)*scale,depth);
        };
        recess.triangle(at(0,height,.021f),arc(radius,start,.021f),arc(radius,end,.021f),iron,forward);
        wall.quad(arc(radius,start,.076f),arc(radius+.12f,start,.076f),
            arc(radius+.12f,end,.076f),arc(radius,end,.076f),tone,forward);
    }
    for (float sign:{-1.f,1.f}) {
        a.beam(cutStone,at((radius+.06f)*sign,-.10f,.071f),
            at((radius+.06f)*sign,height,.071f),.12f,.135f,tone);
        a.beam(CastIron,at(sign*radius*.36f,.07f,.041f),
            at(sign*radius*.36f,height+radius*.61f,.041f),.032f,.037f,iron);
    }
    a.beam(cutStone,at(-radius-.18f,-.09f,.09f),at(radius+.18f,-.09f,.09f),.18f,.16f,tone);
}

void beaconTower(Art& a,bool detail) {
    const auto center=plazaCenter;
    if (detail) {
        inscription(a,"EASTBANK BEACON","HARBOUR LIGHT  /  1891",center+V3{0,1.38f,3.44f},4.52f,.96f);
        for (unsigned face=0;face<4u;++face) {
            const float yaw=float(face)*rf::pi*.5f;
            archedSlit(a,center+rf::rotate({0,4.38f,2.429f},yaw),.35f,2.37f,yaw,sandstone);
            for (float side:{-1.f,1.f}) for (int course=0;course<6;++course)
                a.rounded(cutStone,center+rf::rotate({side*2.16f,2.98f+float(course)*1.24f,2.444f},yaw),
                    {course%2? .54f:.71f,.55f,.13f},sandstone,yaw);
        }
        return;
    }
    a.rounded(RusticatedStone,center+V3{0,1.28f,0},{6.6f,2.56f,6.6f},sandstone);
    a.obstacle(center+V3{0,1.35f,0},{6.58f,2.70f,6.58f});
    a.rounded(RusticatedStone,center+V3{0,6.06f,0},{4.83f,9.68f,4.83f},limestone);
    for (float level:{.14f,2.53f,10.63f,10.90f}) {
        const float width=level<3.f?6.78f:5.33f;
        a.rounded(cutStone,center+V3{0,level,0},{width,.23f,width},sandstone);
    }
    constexpr std::array tower{ProfileRing{10.81f,2.64f},ProfileRing{12.8f,2.61f},
        ProfileRing{15.6f,2.48f},ProfileRing{18.30f,2.36f}};
    roundProfile(a,RusticatedStone,center,tower,24,limestone);
    for (float y:{11.02f,14.28f,18.19f})
        a.cyl(cutStone,center+V3{0,y,0},{y<16.f?5.39f:5.03f,.20f,y<16.f?5.39f:5.03f},sandstone);
    a.cyl(CopperPanel,center+V3{0,18.76f,0},{7.25f,.31f,7.25f},antiqueBronze);
    constexpr unsigned panes=12;
    for (unsigned bay=0;bay<panes;++bay) {
        const float yaw=2.f*rf::pi*float(bay)/panes;
        const auto mount=[&](float r,float y,float delta=0.f) { return center+rf::rotate({0,y,r},yaw+delta); };
        const float step=2.f*rf::pi/panes;
        a.beam(cutStone,mount(2.31f,17.69f),mount(3.38f,18.60f),.27f,.36f,sandstone);
        a.beam(BridgeSteel,mount(3.42f,18.91f),mount(3.42f,19.86f),.070f,.086f,iron);
        a.beam(BridgeSteel,mount(3.42f,19.85f),mount(3.42f,19.85f,step),.100f,.108f,lead);
        a.beam(BridgeSteel,mount(3.42f,19.22f),mount(3.42f,19.22f,step),.059f,.062f,iron);
        a.beam(MarineSteel,mount(2.53f,18.90f),mount(2.53f,21.43f),.108f,.117f,lead);
        a.beam(MarineSteel,mount(2.53f,19.58f),mount(2.53f,19.58f,step),.090f,.074f,lead);
        a.bucket[DisplayGlass].quad(mount(2.523f,18.94f,.012f),mount(2.523f,18.94f,step-.012f),
            mount(2.523f,21.42f,step-.012f),mount(2.523f,21.42f,.012f),{.77f,.87f,.86f,.77f},
            rf::rotate({0,0,1},yaw+step*.5f));
    }
    a.cyl(WarmWindow,center+V3{0,20.18f,0},{1.59f,1.45f,1.59f},{.91f,.76f,.48f,1});
    for (int collar=0;collar<8;++collar)
        a.cyl(CopperPanel,center+V3{0,19.52f+float(collar)*.187f,0},{1.64f,.051f,1.64f},brightBronze);
    a.cyl(CopperPanel,center+V3{0,21.54f,0},{5.52f,.22f,5.52f},antiqueBronze);
    constexpr std::array roof{ProfileRing{21.62f,2.63f},ProfileRing{21.88f,2.45f},ProfileRing{22.36f,1.63f},
        ProfileRing{22.82f,.83f},ProfileRing{23.04f,.29f},ProfileRing{23.08f,.18f}};
    roundProfile(a,CopperPanel,center,roof,40,antiqueBronze);
    a.cyl(CopperPanel,center+V3{0,23.40f,0},{.13f,.64f,.13f},brightBronze);
    a.beam(CopperPanel,center+V3{-1.1f,23.58f,0},center+V3{1.14f,23.58f,0},.070f,.083f,brightBronze);
    a.bucket[CopperPanel].triangle(center+V3{.77f,23.67f,0},center+V3{.77f,23.49f,0},
        center+V3{1.19f,23.58f,0},brightBronze,{0,0,1});
}

void treatyPavilion(Art& a,bool detail) {
    const auto center=plazaCenter;
    if (detail) {
        inscription(a,"TREATY GARDEN","THE ORCHARD ACCORD  /  1912",center+V3{0,.92f,4.14f},2.68f,.64f);
        for (unsigned bay=0;bay<10u;++bay) {
            const float yaw=2.f*rf::pi*float(bay)/10.f;
            const auto beam=[&](float x,float y,float z) { return center+rf::rotate({x,y,z},yaw); };
            for (int dentil=-2;dentil<=2;++dentil)
                a.rounded(cutStone,beam(float(dentil)*.454f,5.12f,4.951f),{.19f,.17f,.20f},sandstone,yaw);
            for (const float side:{-1.f,1.f})
                a.beam(Timber,beam(side*.69f,4.906f,1.79f),beam(side*.83f,4.906f,4.05f),.107f,.147f,iron);
        }
        return;
    }
    for (unsigned tier=0;tier<3u;++tier) {
        const float radius=5.61f-.37f*float(tier),y=.21f*float(tier);
        const std::array ring{ProfileRing{y,radius},ProfileRing{y+.14f,radius},
            ProfileRing{y+.19f,radius-.033f},ProfileRing{y+.22f,radius-.055f}};
        roundProfile(a,cutStone,center,ring,48,colored(limestone,.87f+.045f*float(tier)));
        // Each ring has a flat tread, including the floor covered by the colonnade.
        const V3 tread=center+V3{0,y+.213f,0};
        for (unsigned face=0;face<48u;++face) {
            const float angle=2.f*rf::pi*float(face)/48.f,next=2.f*rf::pi*float(face+1u)/48.f;
            a.bucket[Paving].triangle(tread,tread+rf::rotate({0,0,radius-.038f},angle),
                tread+rf::rotate({0,0,radius-.038f},next),limestone,{0,1,0});
        }
    }
    a.obstacle(center+V3{0,.31f,0},{8.9f,.62f,8.9f});
    for (unsigned column=0;column<10u;++column) {
        const float angle=2.f*rf::pi*float(column)/10.f+rf::pi/10.f;
        const auto pier=center+rf::rotate({0,0,4.25f},angle);
        a.rounded(cutStone,pier+V3{0,.72f,0},{.83f,.18f,.83f},sandstone,angle);
        a.cyl(cutStone,pier+V3{0,.87f,0},{.62f,.16f,.62f},limestone);
        constexpr std::array shaft{ProfileRing{.87f,.24f},ProfileRing{1.31f,.245f},
            ProfileRing{3.03f,.228f},ProfileRing{4.53f,.192f},ProfileRing{4.69f,.197f}};
        roundProfile(a,cutStone,pier,shaft,24,limestone);
        a.cyl(cutStone,pier+V3{0,4.76f,0},{.65f,.17f,.65f},sandstone);
        a.rounded(cutStone,pier+V3{0,4.91f,0},{.76f,.17f,.76f},limestone,angle);
    }
    a.cyl(cutStone,center+V3{0,5.14f,0},{10.24f,.56f,10.24f},limestone);
    a.cyl(CopperPanel,center+V3{0,5.45f,0},{9.69f,.22f,9.69f},antiqueBronze);
    constexpr float eave=5.53f,rise=2.27f,radius=4.75f;
    std::array<ProfileRing,12> dome;
    for (unsigned row=0;row<dome.size();++row) {
        const float angle=.5f*rf::pi*float(row)/float(dome.size()-1u);
        dome[row]={eave+rise*std::sin(angle),std::max(.012f,radius*std::cos(angle))};
    }
    roundProfile(a,CopperPanel,center,dome,60,antiqueBronze);
    for (unsigned seam=0;seam<20u;++seam) {
        std::array<V3,12> path;
        for (unsigned row=0;row<path.size();++row) {
            const auto point=dome[row];
            path[row]=center+rf::rotate({0,point.height+.022f,point.radius+.018f},2.f*rf::pi*float(seam)/20.f);
        }
        a.pipe(OxidizedZinc,path,.028f,lead);
    }
    a.cyl(CopperPanel,center+V3{0,7.87f,0},{.60f,.18f,.60f},brightBronze);
    a.cyl(OxidizedZinc,center+V3{0,8.16f,0},{.32f,.54f,.32f},antiqueBronze);
    a.bucket[CopperPanel].add(a.crown,rf::compose(center+V3{0,8.47f,0},{},{.35f,.35f,.35f}),brightBronze);
    a.rounded(cutStone,center+V3{0,.97f,0},{1.86f,.70f,1.24f},sandstone);
    a.rounded(OxidizedZinc,center+V3{0,1.35f,0},{1.78f,.11f,1.12f},antiqueBronze);
}

} // namespace

void buildCityMonument(Art& a,DestinationKind kind,bool detail) {
    switch (kind) {
    case DestinationKind::MemorialArch: memorialArch(a,detail); break;
    case DestinationKind::FoundersColumn: foundersColumn(a,detail); break;
    case DestinationKind::BeaconTower: beaconTower(a,detail); break;
    case DestinationKind::TreatyPavilion: treatyPavilion(a,detail); break;
    case DestinationKind::Hotel: case DestinationKind::Store: case DestinationKind::Supermarket: case DestinationKind::Mall: case DestinationKind::Airport:
    case DestinationKind::Observatory: case DestinationKind::Windmill:
    case DestinationKind::RailViaduct: case DestinationKind::WaterTower: case DestinationKind::MotorPark: case DestinationKind::Stadium: case DestinationKind::Port: case DestinationKind::RidgeSign: case DestinationKind::RailStation: break;
    }
}

} // namespace relay::scenery
