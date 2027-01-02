#pragma once

#include "art.hpp"
#include "city_queue.hpp"
#include "city/port.hpp"
#include "mesh_lettering.hpp"

namespace relay::scenery::southhaven {

inline constexpr V3 rise{0,1,0},west{1,0,0},north{0,0,1};
inline constexpr Color enamel{1.f,.245f,.043f,1},ochre{1.f,.72f,.08f,1},chalk{.95f,.97f,.92f,1},
    navy{.066f,.191f,.301f,1},teal{.071f,.488f,.516f,1},ink{.064f,.085f,.092f,1},oxide{.73f,.133f,.071f,1};
inline constexpr Color cargo[]{teal,oxide,ochre,navy,{.79f,.79f,.76f,1},{.2f,.37f,.57f,1},
    {.41f,.112f,.07f,1},{.19f,.43f,.27f,1}};

// Local X runs out over water. Local Z follows the berth, with the
// same geometry for both the west-facing and south-facing terminals.
struct Berth {
    V3 origin;
    bool south{};
    V3 outward() const { return south?V3{0,0,-1}:west; }
    V3 along() const { return south?west:north; }
    V3 at(float x,float y,float z) const { return origin+outward()*x+rise*y+along()*z; }
    V3 extent(V3 d) const { return south?V3{d.z,d.y,d.x}:d; }
    void box(Art& a,Finish f,V3 c,V3 d,Color tint,bool solid=false) const {
        const auto p=at(c.x,c.y,c.z),size=extent(d);
        a.cube(f,p,size,tint);
        if (solid) a.obstacle(p,size);
    }
};
inline void nameplate(Art& a,V3 center,V3 right,std::string_view text,float width,float height) {
    const float unit=std::min(width/relay::art::signWidth(text),height/7.f);
    lettering(a,SignWhite,text,center,right,rise,unit,chalk);
}
inline void yardLight(Art& a,V3 p,V3 toward,float distance) {
    const Color light{1.f,.846f,.642f,1};
    a.cube(WarmDiffuser,p,{1.44f,.14f,.81f},light);
    const auto flood=stripLight(p-rise*.08f,rf::normalized(toward),{.65f,0,0},.17f,
        distance*distance*1.35f,distance,.43f,1.08f,light);
    a.art.entryLights.push_back(unsigned(a.art.lights.size()));
    a.art.lights.push_back(flood);
}

inline void crane(Art& a,Berth b,float trolley,float drop,std::string_view number) {
    const auto p=[&](float x,float y,float z){return b.at(x,y,z);};
    const auto girder=[&](V3 u,V3 v,float w,Color c) { a.beam(w<.3f?Galvanized:PortEnamel,u,v,w,w,c); };
    // Two rail bogies on each side, inclined legs, and a braced portal
    // above truck height. Keep the span under the portal driveable.
    for (float x:{-36.f,-6.f}) {
        b.box(a,Steel,{x,.081f,0},{.28f,.135f,55},chalk);
        for (float side:{-1.f,1.f}) {
            const float s=side*9.5f;
            b.box(a,PaintedCladding,{x,1.18f,s},{2.96f,2.36f,6.8f},ochre,true);
            for (float offset:{-2.45f,-.8f,.8f,2.45f})
                b.box(a,Rubber,{x,.55f,s+offset},{3.1f,1.05f,.82f},chalk);
            girder(p(x,2.f,s),p(x,16.f,s),2.15f,enamel);
            girder(p(x,15.f,s),p(x== -6.f?-8.f:-26.f,45.f,side*4.25f),2.f,enamel);
            a.obstacle(p(x,7.85f,s),{2.14f,11.7f,2.14f});
            girder(p(x,8.5f,s),p(x,16.f,0.f),.63f,ochre);
            // Laminated chevrons and bolted footplates on the landside of each leg.
            b.box(a,Galvanized,{x,2.50f,s},{2.51f,.20f,2.59f},chalk);
            b.box(a,PortEnamel,{x-1.10f,3.8f,s},{.095f,2.30f,1.94f},ochre);
            for (float dy:{-.68f,0.f,.68f})
                a.beam(Charcoal,p(x-1.16f,3.47f+dy,s-.93f),p(x-1.16f,4.13f+dy,s+.93f),.21f,.065f);
            for (float u:{-1.13f,1.13f}) for (float v:{-1.16f,1.16f})
                a.cyl(CastIron,p(x+u,2.68f,s+v),{.13f,.19f,.13f},chalk);
        }
        b.box(a,White,{x,15.4f,0},{2.7f,2.2f,21.f},enamel);
    }
    for (float s:{-1.f,1.f}) {
        b.box(a,White,{-21.f,15.4f,s*9.5f},{31,2.05f,2.1f},enamel);
        girder(p(-36,16,s*9.5f),p(-8,43,s*4.25f),.88f,enamel);
        girder(p(-6,16,s*9.5f),p(-26,43,s*4.25f),.88f,enamel);
        // Suspended outreach boom, counter-jib and stay cables.
        const float side=4.25f*s;
        // Service walk, stanchions and cable conduit follow the boom. The
        // spreader runs underneath the deck between the two rails.
        b.box(a,Galvanized,{4.f,46.47f,side+s*.37f},{128,.16f,1.75f},chalk);
        for (float height:{47.08f,47.64f})
            b.box(a,PortEnamel,{4.f,height,side+s*1.16f},{128,.084f,.087f},ochre);
        for (int j=0;j<=32;++j) {
            const float dx=-60.f+4.f*j;
            b.box(a,Galvanized,{dx,47.07f,side+s*1.16f},{.097f,1.2f,.097f},chalk);
            if (j%4==0)
                b.box(a,WarmDiffuser,{dx,46.37f,side+s*1.03f},{.62f,.16f,.31f},chalk);
        }
        b.box(a,PortEnamel,{4.f,44.f,side},{128,2.42f,1.34f},enamel);
        b.box(a,PortEnamel,{4.f,46.f,side},{128,.88f,1.f},ochre);
        girder(p(-20,44,side),p(-11,76,side),1.68f,enamel);
        girder(p(-6,44,side),p(-11,76,side),1.63f,enamel);
        for (float end:{-57.f,-37.f,27.f,65.f}) girder(p(-11,75.6f,side),p(end,46.2f,side),.25f,ink);
        for (int k=0;k<16;++k) {
            const float x=-60.f+8.f*float(k);
            girder(p(x,44.9f,side),p(x+4.f,46.f,side),.22f,ochre);
            girder(p(x+4.f,46.f,side),p(x+8.f,44.9f,side),.22f,ochre);
        }
        b.box(a,White,{66.f,44.f,side},{2.5f,2.5f,1.5f},chalk);
        for (float x:{-2.6f,2.6f}) girder(p(trolley+x,43.f,side),p(trolley+x*.46f,drop,s*5.58f),.108f,ink);
    }
    for (float x=-58.f;x<68.f;x+=7.8f) b.box(a,White,{x,45.f,0},{.44f,.56f,9},enamel);
    b.box(a,White,{-11,76,0},{2.86f,2.4f,10.6f},enamel);
    for (float s:{-4.1f,4.1f}) a.cyl(AmberLamp,p(-11,77.4f,s),{.62f,.72f,.62f},enamel);
    b.box(a,CorrugatedMetal,{-45,49.5f,0},{17,6.6f,11},chalk);
    b.box(a,White,{-45,49.f,0},{17.12f,1.2f,11.12f},navy);
    for (float s:{-1.f,1.f}) {
        b.box(a,Glass,{-45,51.25f,5.51f*s},{14.f,1.45f,.13f},chalk);
        for (int j=-3;j<=3;++j) b.box(a,White,{-45+2.01f*j,51.25f,5.6f*s},{.14f,1.48f,.11f},chalk);
        b.box(a,White,{-2.f,44.f,s*4.97f},{21.f,2.38f,.135f},navy);
        lettering(a,BacklitSign,"GLASSPORT",p(-2.f,44.f,s*5.06f),b.outward()*s,rise,.207f,chalk);
        b.box(a,NeonMint,{-2.f,43.04f,s*5.06f},{20.5f,.14f,.10f},chalk);
        b.box(a,NeonHoney,{66.f,44.f,s*5.04f},{1.43f,.25f,.18f},chalk);
        b.box(a,White,{-36.f,6.15f,s*9.5f},{2.28f,2.19f,2.28f},navy);
        nameplate(a,p(-37.17f,6.15f,s*9.5f),b.along(),number,1.86f,1.37f);
    }
    b.box(a,White,{-53.58f,49.3f,0},{.16f,4.8f,9},navy);
    nameplate(a,p(-53.69f,49.3f,0),b.along(),number,7.5f,3.55f);
    b.box(a,White,{trolley,43.2f,0},{8,1.24f,10.6f},ochre);
    b.box(a,White,{trolley,41.28f,-5.f},{4.28f,3.23f,3.2f},chalk);
    b.box(a,Glass,{trolley,41.4f,-5.f},{4.4f,2.1f,3.28f},chalk);
    for (float side:{-1.f,1.f}) {
        b.box(a,AnodizedTrim,{trolley+side*1.29f,41.4f,-6.67f},{.12f,2.23f,.16f},navy);
        b.box(a,NeutralDiffuser,{trolley+side*1.64f,39.61f,-5.f},{.65f,.14f,.71f},chalk);
        b.box(a,PortEnamel,{trolley+side*1.96f,39.67f,-5.f},{.23f,.29f,3.44f},ochre);
    }
    b.box(a,PortEnamel,{trolley,drop,0},{2.56f,.76f,12.25f},ochre);
    b.box(a,FreightRibs,{trolley,drop-1.72f,0},{2.44f,2.62f,12.12f},teal);
    yardLight(a,p(-23,14.22f,9.5f),{0,-1,0},30.f);
    a.flush();
}

inline void stack(Art& a,Berth b,float x,float y,float z,int tiers,unsigned seed,bool solid) {
    for (int i=0;i<tiers;++i) {
        const float h=y+1.31f+float(i)*2.65f;
        const Color paint=cargo[(seed*13u+unsigned(i)*7u+(seed>>2u))%std::size(cargo)];
        b.box(a,FreightRibs,{x,h,z},{2.44f,2.6f,12.16f},paint);
        if (!solid) continue;
        for (float end:{-1.f,1.f}) {
            b.box(a,White,{x,h+1.23f,z+end*6.05f},{2.48f,.16f,.16f},paint);
            for (float l:{-.49f,.49f})
                b.box(a,Galvanized,{x+l,h,z+end*6.1f},{.048f,2.4f,.061f},chalk);
        }
    }
    if (solid) a.obstacle(b.at(x,y+float(tiers)*1.325f,z),b.extent({2.44f,float(tiers)*2.65f,12.16f}));
}

inline void moor(Art& a,Berth b,float eyeX,float eyeY,float eyeZ,float reach) {
    // Moor to actual bollard locations on each quay. The suspended catenary
    // ends on the water side, outside the pier roads and the crane tracks.
    const float run=b.south?770.f:(b.origin.z>-3200.f?190.f:b.origin.z<-3600.f?290.f:240.f);
    const float start=b.origin.z>-3200.f?-3000.f:b.origin.z<-3600.f?-3650.f:-3300.f;
    const int bays=int(std::ceil(run/48.f));
    for (float end:{-1.f,1.f}) for (float side:{-.73f,.73f}) {
        const auto eye=b.at(-eyeX,eyeY,end*eyeZ+side);
        const float wanted=end*reach+side*15.f;
        float z=1e5f;
        for (int i=0;i<bays;++i) for (float fraction:{.18f,.68f}) {
            const float along=b.south?3070.f+(i+fraction)*run/bays-b.origin.x:start-(i+fraction)*run/bays-b.origin.z;
            if (std::abs(along-wanted)<std::abs(z-wanted)) z=along;
        }
        const auto cleat=b.at(-26.03f,port::apron+1.f-CityLayout::waterLevel,z);
        const auto span=[&](float f){ return rf::mix(eye,cleat,f)-rise*(4.f*f*(1.f-f)*1.34f); };
        a.cyl(White,eye-rise*.31f,{.43f,.93f,.43f},ochre);
        for (int k=0;k<8;++k) a.beam(Timber,span(k*.125f),span((k+1)*.125f),.135f,.135f,chalk);
    }
}

// Paired cargo derricks with counterweights, wire stays and hooks.
inline void derrick(Art& a,Berth b,float x,float deck,float z,float direction,Color paint) {
    const auto at=[&](float h,float run){return b.at(x,deck+h,z+run*direction);};
    a.cyl(White,at(3.f,0),{2.83f,6.f,2.83f},paint);
    a.cyl(CastIron,at(6.1f,0),{3.24f,.37f,3.24f});
    b.box(a,White,{x,deck+8.f,z},{3.47f,3.6f,3.66f},paint);
    b.box(a,Glass,{x,deck+8.68f,z},{3.56f,.93f,3.74f},chalk);
    b.box(a,White,{x,deck+7.6f,z-direction*2.7f},{3.32f,2.6f,1.98f},ink);
    for (float side:{-.83f,.83f}) {
        const auto tip=at(13.f,16.f)+b.outward()*side;
        const auto apex=at(15.f,-.87f)+b.outward()*side;
        a.beam(White,at(8.f,1.f)+b.outward()*side,tip,.61f,.63f,paint);
        a.beam(White,at(9.f,-1.f)+b.outward()*side,apex,.38f,.34f,paint);
        a.beam(Charcoal,apex,tip,.092f,.092f,ink);
        a.beam(Charcoal,tip,at(6.9f,16.f),.071f,.071f,ink);
    }
    b.box(a,White,{x,deck+6.6f,z+direction*16.f},{1.31f,1.f,.9f},enamel);
}

inline void freighter(Art& a,Berth b) {
    // Moulded half-breadths along the waterline and sheer line. The
    // flared bow, transom and bilge share vertices across paint bands.
    struct Station { float z,keel,water,deck,sheer; };
    constexpr Station lines[]{
        {-99,3.8f,6.3f,9.1f,9.69f},{-95,6.1f,8.9f,11.3f,9.38f},
        {-90,9.2f,11.7f,13.2f,9.18f},{-82,11.9f,13.8f,14.4f,9.08f},
        {-74,13.1f,14.4f,14.8f,9.08f},{-52,13.7f,14.6f,14.8f,9.08f},
        {0,13.7f,14.6f,14.8f,9.08f},{54,13.7f,14.6f,14.8f,9.08f},
        {72,13.2f,14.3f,14.8f,9.08f},{79,11.1f,13.2f,14.4f,9.17f},
        {85,8.1f,10.8f,12.9f,9.61f},{90,5.7f,7.9f,10.6f,10.2f},
        {94,3.3f,5.1f,7.6f,10.75f},{98,1.8f,1.9f,3.8f,11.61f},
        {101,.19f,.32f,.48f,11.86f}
    };
    const Color hull=b.south?Color{.076f,.354f,.32f,1}:Color{.088f,.239f,.412f,1};
    const auto at=[&](Station s,float side,int band) {
        const float h=std::array{-4.6f,.06f,1.22f,1.55f,s.sheer-.51f,s.sheer}[band];
        const float w=band==0?s.keel:rf::mix(s.water,s.deck,h/s.sheer);
        return b.at(side*w,h,s.z);
    };
    const Color paint[]{oxide,{.64f,.124f,.09f,1},ink,hull,chalk};
    for (unsigned j=1;j<std::size(lines);++j) {
        const auto l=lines[j-1],r=lines[j];
        a.bucket[MarineSteel].quad(at(l,-1,5),at(l,1,5),at(r,1,5),at(r,-1,5),{.47f,.56f,.59f,1},rise);
        for (float s:{-1.f,1.f}) {
            for (int k=0;k<5;++k)
                a.bucket[HullPlate].quad(at(l,s,k),at(r,s,k),at(r,s,k+1),at(l,s,k+1),paint[k],b.outward()*s);
            a.beam(White,at(l,s,5)+rise*1.04f,at(r,s,5)+rise*1.04f,.084f,.087f,chalk);
        }
    }
    for (float s:{-1.f,1.f}) {
        const auto end=lines[s>0?std::size(lines)-1:0];
        for (int k=0;k<5;++k)
            a.bucket[HullPlate].quad(at(end,-1,k),at(end,1,k),at(end,1,k+1),at(end,-1,k+1),paint[k],b.along()*s);
        const auto ship=b.south?"COPPER SOUND":"KESTREL BAY";
        nameplate(a,b.at(s*14.84f,5.65f,0),b.along()*(-s),ship,67.f,3.13f);
        nameplate(a,b.at(s*14.82f,6.8f,58.f),b.along()*(-s),b.south?"CS 702":"KB 314",11.f,1.32f);
        b.box(a,White,{s*14.81f,2.38f,0},{.17f,.31f,138.f},b.south?enamel:ochre);
        // Bridge wings with tinted glazing, exterior decks and lifeboats.
        for (float h:{12.f,15.2f,18.4f,21.6f,24.8f}) {
            if (s<0) b.box(a,WestAlloy,{0,h-1.45f,-64},{22,.23f,15.3f},chalk);
            for (int j=0;j<7;++j) {
                const float z=-69.55f+j*1.84f;
                b.box(a,White,{s*10.08f,h,z},{.21f,1.42f,1.33f},ink);
                b.box(a,(j+int(h))%5==1?WarmWindow:Glass,{s*10.2f,h,z},{.053f,1.22f,1.16f},chalk);
            }
            b.box(a,White,{s*10.93f,h-.35f,-64},{.09f,.09f,15.3f},chalk);
        }
        for (float dz:{-68.2f,-60.4f}) {
            a.beam(White,b.at(10.3f*s,12.6f,dz),b.at(14.31f*s,16.3f,dz),.28f,.24f,chalk);
            b.box(a,Charcoal,{14.31f*s,14.86f,dz},{.081f,2.84f,.081f},ink);
        }
        a.bucket[White].add(a.crown,rf::compose(b.at(13.f*s,13.51f,-64.3f),{},b.extent({3.59f,2.61f,10.8f})),enamel);
        b.box(a,White,{13.f*s,14.33f,-64.3f},{2.37f,1.36f,6.2f},enamel);
        b.box(a,Glass,{13.f*s,14.61f,-64.3f},{2.42f,.38f,5.47f},chalk);
        b.box(a,White,{s*13.9f,30.4f,-64},{.116f,2.45f,.116f},chalk);
        a.cyl(s>0?AmberLamp:CoolDiffuser,b.at(s*13.9f,31.68f,-64),{.34f,.45f,.34f},chalk);
    }
    b.box(a,NorthEnamel,{0,17,-64},{20,16,14},chalk);
    b.box(a,White,{0,27,-64},{29,3.7f,9.3f},chalk);
    b.box(a,Glass,{0,27.2f,-64},{29.1f,1.82f,9.49f},chalk);
    b.box(a,White,{0,29,-64},{29.7f,.45f,9.9f},chalk);
    b.box(a,HullPlate,{0,21,-75},{7,24,5.5f},b.south?enamel:navy);
    b.box(a,White,{0,32.9f,-75},{7.12f,2.8f,5.64f},ink);
    b.box(a,White,{0,27.8f,-75},{7.12f,3.8f,5.64f},chalk);
    // Aft winches, hawser drums and hatches sit clear of the cargo cells.
    b.box(a,BridgeSteel,{0,9.52f,-88.9f},{8.9f,.75f,5.4f},teal);
    for (float s:{-1.f,1.f}) {
        b.box(a,White,{0,9.97f,-88.9f+s*2.35f},{8.f,.17f,.23f},ochre);
        for (float z:{-85.f,83.f}) {
            const auto bed=b.at(s*8.f,9.54f,z);
            b.box(a,BridgeSteel,{s*8.f,9.54f,z},{4.32f,.92f,3.72f},teal);
            a.cyl(White,bed+rise*.78f,{2.62f,.60f,2.62f},ink);
            a.cyl(White,bed+rise*1.48f,{1.9f,.89f,1.9f},ochre);
            a.cyl(MarineSteel,bed+rise*2.02f,{2.56f,.29f,2.56f});
        }
        lettering(a,White,b.south?"CS":"KB",b.at(s*3.59f,27.8f,-75.f),b.along()*(-s),rise,.35f,navy);
        for (float h:{17.7f,21.6f}) {
            b.box(a,White,{s*3.54f,h,-75.f},{.13f,2.88f,3.95f},ink);
            for (int j=-3;j<=3;++j)
                b.box(a,White,{s*3.65f,h+.38f*j,-75.f},{.14f,.129f,3.91f},oxide);
        }
    }
    for (float x:{-2.f,0.f,2.f}) a.cyl(CastIron,b.at(x,34.81f,-75),{1.35f,1.37f,1.35f});
    for (float s:{-1.f,1.f}) {
        for (int k=-7;k<=7;++k) b.box(a,White,{1.95f*k,27.2f,-64+s*4.77f},{.13f,1.97f,.11f},chalk);
        b.box(a,White,{s*7.f,30.56f,-64},{.71f,2.89f,.71f},chalk);
        a.bucket[White].add(a.crown,rf::compose(b.at(s*7.f,32.62f,-64),{},{2.82f,2.68f,2.82f}),chalk);
        b.box(a,White,{0,17.4f,s*83.f},{.45f,16.f,.45f},chalk);
        b.box(a,White,{0,23.f,s*83.f},{8,.25f,.28f},chalk);
        a.cyl(AmberLamp,b.at(0,25.52f,s*83),{.48f,.48f,.48f},ochre);
    }
    b.box(a,White,{0,34.f,-64},{.44f,10.f,.44f},chalk);
    for (int j=0;j<3;++j) b.box(a,White,{0,31.6f+j*2.85f,-64},{10.f-j*2.18f,.31f,.46f},chalk);
    a.cyl(AmberLamp,b.at(0,39.31f,-64),{.45f,.55f,.45f},oxide);
    // Copper Sound carries breakbulk cargo between the two container bays.
    // Leave the central deck clear of the shore cranes at stations -52 and +53.
    if (b.south) {
        for (float sign:{-1.f,1.f}) {
            derrick(a,b,7.f*sign,9.35f,12.f,-sign,ochre);
            for (float z:{-20.f,35.f}) {
                b.box(a,MarineSteel,{sign*6.6f,9.94f,z},{11.7f,1.2f,21.3f},teal);
                for (int i=0;i<5;++i) {
                    const float x=sign*(2.5f+2.03f*i);
                    a.beam(Galvanized,b.at(x,11.38f,z-9),b.at(x,11.38f,z+9),1.49f,1.64f,chalk);
                }
                for (float end:{-6.f,0.f,6.f})
                    b.box(a,White,{sign*6.6f,12.25f,z+end},{10.59f,.16f,.31f},enamel);
            }
        }
        b.box(a,MarineSteel,{0,9.8f,3},{24.f,1.f,21.f},teal);
    }
    for (int row=0;row<10;++row) {
        const float z=-48.f+13.25f*row;
        b.box(a,BridgeSteel,{0,9.21f,z},{27.41f,.26f,12.94f},ink);
        if (b.south && row>=2 && row<=7) continue;
        for (int j=0;j<10;++j) {
            const unsigned seed=unsigned(row*17+j)+(b.south?71u:0u);
            const int tiers=3+int(random01(seed+17u)*2.999f);
            stack(a,b,-12.f+2.67f*j,9.35f,z,tiers,seed,false);
            if (j!=0 && j!=9) continue;
            const float s=j==0?-1.f:1.f;
            const float x=-12.f+2.67f*j+1.24f*s;
            for (int k=0;k<tiers;++k) {
                const auto mark=std::array{"BAY LINE","ARGO","ATLANTIC","TIDE","MARINER","JETTY"}[(seed+unsigned(k)*7u)%6u];
                nameplate(a,b.at(x,10.65f+k*2.65f,z),b.along()*(-s),mark,8.4f,1.11f);
            }
        }
    }
    a.art.reflectionBoxes.push_back({b.at(0,4.52f,0),b.extent({14.51f,4.5f,90.f}),0,hull,.31f});
    if (b.south) {
        for (float z:{-41.38f,64.63f})
            a.art.reflectionBoxes.push_back({b.at(0,15.f,z),b.extent({13.28f,5.6f,13.f}),0,teal,.14f});
    } else a.art.reflectionBoxes.push_back({b.at(0,16.f,11),b.extent({13.28f,6.6f,66.f}),0,{.31f,.27f,.205f,1},.11f});
    moor(a,b,13.68f,9.83f,81.f,103.f);
    a.flush();
    const auto rig=[&a,b,lines] {
        for (float s:{-1.f,1.f}) {
            for (unsigned j=1;j<std::size(lines);++j) {
                const auto left=lines[j-1],right=lines[j];
                const int n=int(std::ceil((right.z-left.z)/2.34f));
                for (int k=0;k<n;++k) {
                    const float t=float(k)/n;
                    const float x=rf::mix(left.deck,right.deck,t);
                    const auto post=b.at(x*s,rf::mix(left.sheer,right.sheer,t),rf::mix(left.z,right.z,t));
                    a.beam(White,post,post+rise*1.04f,.064f,.066f,chalk);
                }
            }
            for (int j=0;j<6;++j) {
                b.box(a,White,{s*10.91f,17.99f,-71.48f+2.98f*j},{.077f,15.4f,.078f},chalk);
                b.box(a,White,{s*14.58f,27.18f,-68.55f+1.82f*j},{.065f,1.92f,.075f},chalk);
            }
            for (float z:{-49.f,48.f}) for (int k=0;k<15;++k) {
                const float y=.85f+k*.375f;
                b.box(a,White,{s*(14.615f+.022f*y),y,z},{.046f,.109f,(k%4==0?.79f:.42f)},chalk);
            }
            for (int row=0;row<10;++row) for (float end:{-6.f,6.f}) {
                if (b.south && row>=2 && row<=7) continue;
                const float z=-48.f+13.25f*row+end;
                const auto seed=unsigned(row*17+(s<0?0:9))+(b.south?71u:0u);
                const float h=2.65f*(3+int(random01(seed+17u)*2.999f));
                b.box(a,Galvanized,{s*13.25f,9.35f+h*.5f,z},{.091f,h,.119f},chalk);
                a.beam(White,b.at(s*13.78f,9.34f,z),b.at(s*13.29f,13.64f,z+.75f),.079f,.084f,ochre);
            }
        }
        for (int j=0;j<3;++j)
            a.beam(Rubber,b.at(-6.f+j*6.f,29.24f,-64),b.at(0,38.67f,-64),.045f,.045f);
        a.flush(SceneryLayer::PublicSpace);
    };
    if (a.deferred) a.deferred->add(b.origin,rig,true);
    else rig();
}

inline void depot(Art& a,float x,float z,float length,std::string_view name,Color trim) {
    // Shed fronts face east, towards the quay road.
    const Berth b{{x,port::apron,z}};
    b.box(a,BoardConcrete,{0,1.35f,0},{42,2.7f,length},chalk,true);
    b.box(a,CorrugatedMetal,{0,7.44f,0},{41.9f,9.5f,length-.1f},chalk,true);
    b.box(a,White,{0,10.38f,0},{42.2f,2.85f,length+.12f},trim);
    b.box(a,StandingSeamRoof,{0,12.28f,0},{43.5f,.5f,length+1.24f},chalk);
    nameplate(a,b.at(-21.18f,10.4f,0),north,name,length*.74f,2.17f);
    const int count=int(length/9.f);
    for (int i=0;i<count;++i) {
        const float u=8.85f*(i-.5f*float(count-1));
        b.box(a,Charcoal,{-21.06f,3.54f,u},{.21f,5.79f,5.09f},chalk);
        b.box(a,PressedSteel,{-21.19f,3.46f,u},{.09f,5.55f,4.78f},chalk);
        b.box(a,Glass,{-21.26f,3.68f,u},{.09f,.74f,4.58f},chalk);
        b.box(a,White,{-21.65f,6.45f,u},{2.5f,.33f,5.27f},trim);
        // Numbered truck docks with split shutters and a sheltered call box.
        const auto label=std::to_string(i+1);
        b.box(a,White,{-22.912f,6.45f,u},{.084f,.57f,1.31f},navy);
        nameplate(a,b.at(-22.966f,6.45f,u),north,label,1.03f,.42f);
        for (float r:{-1.11f,0.f,1.11f})
            b.box(a,BridgeSteel,{-21.315f,3.68f,u+r},{.05f,.78f,.062f},ink);
        for (float y:{1.23f,1.98f,2.73f,4.52f,5.27f})
            b.box(a,Galvanized,{-21.25f,y,u},{.063f,.061f,4.72f},ink);
        b.box(a,Rubber,{-21.30f,.58f,u},{.34f,.23f,5.23f},ink);
        b.box(a,BridgeSteel,{-21.24f,1.55f,u+3.45f},{.49f,.95f,.48f},navy);
        b.box(a,AmberLamp,{-21.51f,1.79f,u+3.45f},{.093f,.22f,.33f},ochre);
        for (float t:{-1.f,1.f}) {
            b.box(a,Rubber,{-21.32f,1.18f,u+2.32f*t},{.36f,.79f,.34f},ink);
            a.beam(BridgeSteel,b.at(-21.05f,5.25f,u+2.45f*t),
                b.at(-22.53f,6.27f,u+2.45f*t),.103f,.15f,chalk);
        }
        for (float side:{-2.8f,2.8f}) {
            b.box(a,White,{-22.8f,.55f,u+side},{.41f,1.1f,.41f},ochre,true);
            b.box(a,Rubber,{-22.8f,.78f,u+side},{.431f,.178f,.431f},ink);
            b.box(a,RoadPaint,{-30,.042f,u+side},{15,.014f,.115f},chalk);
        }
        if (i%2==0) yardLight(a,b.at(-22.3f,6.13f,u),{-.47f,-1,0},15.f);
    }
    for (float s:{-1.f,1.f}) b.box(a,ArchitecturalGlass,{0,8.15f,s*length*.5f},{36,1.34f,.23f},chalk);
    for (int i=-1;i<=1;++i) b.box(a,Galvanized,{2,13.07f,i*length*.31f},{4.57f,1.16f,6.4f},chalk);
    a.flush();
}

inline void tankFarm(Art& a,float x,float z) {
    const V3 base{x,port::apron,z};
    for (float dx:{-15.f,15.f}) for (float dz:{-15.f,15.f}) {
        const auto p=base+V3{dx,0,dz};
        const float h=dx<0?17.f:21.5f;
        a.cyl(BoardConcrete,p+rise*.62f,{23,1.24f,23},chalk);
        a.cyl(White,p+rise*(.5f*h),{21.4f,h,21.4f},chalk);
        a.cyl(White,p+rise*(h-2.55f),{21.49f,1.36f,21.49f},teal);
        a.cyl(Galvanized,p+rise*h,{21.78f,.36f,21.78f},chalk);
        a.obstacle(p+rise*(h*.5f),{18.4f,h,18.4f});
        for (int i=0;i<20;++i) {
            const auto post=[&](int n){const float r=float(n)*rf::pi*.10f;
                return p+V3{10.27f*std::cos(r),h+1.14f,10.27f*std::sin(r)};};
            a.beam(White,post(i),post(i+1),.093f,.093f,ochre);
            a.beam(White,post(i)-rise,post(i),.085f,.085f,ochre);
        }
        a.pipe(Galvanized,std::array{p+V3{0,h+.64f,0},p+V3{0,h+.64f,-11.8f},
             p+V3{0,2.14f,-11.8f},base+V3{0,2.14f,dz-11.8f}},.29f);
    }
    a.beam(Galvanized,base+V3{0,2.14f,-29},base+V3{0,2.14f,20},.82f,.82f);
    for (float dz:{-26.f,-12.f,3.f,16.f}) a.cube(BridgeSteel,base+V3{0,1,dz},{1,2,1});
    a.flush();
}

inline void wharf(Art& a,V3 from,V3 to,V3 out) {
    const float run=rf::length(to-from);
    const int bays=int(std::ceil(run/48.f));
    for (int j=0;j<bays;++j) {
        const auto p=rf::mix(from,to,float(j)/bays),q=rf::mix(from,to,float(j+1)/bays);
        const auto mid=(p+q)*.5f;
        // The beam builder changes basis for the southern wall. Use
        // world-space sections to keep coping height constant at corners.
        const auto d=q-p;
        const auto beam=[&](Finish f,float h,float width,float depth,Color c) {
            const V3 size{std::abs(d.x)+std::abs(out.x)*width,depth,std::abs(d.z)+std::abs(out.z)*width};
            a.cube(f,mid+rise*h,size,c);
        };
        beam(BoardConcrete,-3.3f,3.4f,6.5f,chalk);
        beam(White,.05f,2.5f,.24f,chalk);
        beam(White,.22f,.64f,.25f,ochre);
        // A continuous low rubbing strip keeps cars off the vertical quay edge.
        a.obstacle(mid+rise*.16f,{std::abs(d.x)+.62f,.44f,std::abs(d.z)+.62f});
        for (float f:{.18f,.68f}) {
            const auto k=rf::mix(p,q,f);
            a.cyl(CastIron,k-out*1.03f+rise*.55f,{.62f,.93f,.62f});
            a.cyl(White,k-out*1.03f+rise*1.06f,{.92f,.26f,.92f},ochre);
            a.cube(Rubber,k+out*1.76f-rise*1.92f,{1.14f,3.32f,1.14f});
        }
    }
    a.flush();
}

inline void build(Art& a) {
    constexpr float y=port::apron,w=port::quay,tide=CityLayout::waterLevel;
    const auto face=[&](float start,float end) { wharf(a,{w,y,start},{w,y,end},west); };
    face(-3000,-3190);face(-3300,-3540);face(-3650,-3940);
    wharf(a,{3070,y,-3980},{3840,y,-3980},north*(-1.f));
    for (float center:{-3245.f,-3595.f}) {
        const float tip=center>-3500.f?4270.f:4220.f;
        for (float side:{-1.f,1.f}) {
            const float edge=center+55.f*side;
            wharf(a,{w,y,edge},{tip,y,edge},north*side);
            for (float x=3950;x<tip-20.f;x+=46.f) {
                const Berth pad{{x,y,center+side*41.f},true};
                for (int k=-1;k<=1;++k)
                    stack(a,pad,0,0,float(k)*12.8f,2+int(x/6.f+k+3)%3,unsigned(x)+k,true);
                a.flush();
            }
        }
        wharf(a,{tip,y,center-55},{tip,y,center+55},west);
    }
    crane(a,{{w,y,-3090}},31,21,"01");
    crane(a,{{w,y,-3340}},18,28,"02");
    crane(a,{{w,y,-3420}},39,31,"03");
    crane(a,{{w,y,-3498}},-19,13,"04");
    crane(a,{{w,y,-3750}},45,25,"05");
    crane(a,{{w,y,-3835}},-20,14,"06");
    crane(a,{{3525,y,port::southWall},true},22,31,"07");
    crane(a,{{3630,y,port::southWall},true},38,29,"08");
    freighter(a,{{3945,tide,-3420}});
    freighter(a,{{3577,tide,-4005},true});

    depot(a,3842,-3131,86,"SOUTHHAVEN   /   CUSTOMS",navy);
    depot(a,3840,-3375,126,"GLASSPORT   FREIGHT",teal);
    depot(a,3841,-3728,92,"PORT   LOGISTICS",oxide);
    tankFarm(a,3835,-3837);
    tankFarm(a,3325,-3940);
    tankFarm(a,3400,-3940);
    tankFarm(a,3740,-3940);
    for (int q=0;q<4;++q) {
        const Berth pad{{3818,y,-3516.f+q*17.f}};
        for (int k=0;k<8;++k)
            stack(a,pad,k*3.4f,0,0,2+(q*7+k)%3,unsigned(q*21+k),true);
        a.flush();
    }
    // Yard lighting uses the same nighttime light list as the bridge lanterns.
    for (float z:{-3080.f,-3194.f,-3327.f,-3450.f,-3544.f,-3660.f,-3776.f,-3865.f}) {
        const auto foot=V3{3796,y,z};
        a.cyl(BoardConcrete,foot+rise*.63f,{1.62f,1.26f,1.62f});
        a.cyl(Galvanized,foot+rise*11.9f,{.45f,23.8f,.45f});
        a.obstacle(foot+rise*11.9f,{.85f,23.8f,.85f});
        a.cube(BridgeSteel,foot+rise*23.6f,{4.48f,.42f,1.06f});
        for (float s:{-1.f,1.f}) yardLight(a,foot+V3{1.36f*s,23.32f,0},{s*.76f,-1,0},46.f);
        a.flush();
    }
}
} // namespace relay::scenery::southhaven
