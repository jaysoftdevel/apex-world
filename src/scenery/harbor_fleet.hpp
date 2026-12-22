#pragma once

#include "southhaven.hpp"

namespace relay::scenery::southhaven {

enum class Cargo { Feeder, Product, Bulk, Vehicles };

struct Coaster {
    Berth berth;
    float halfLength,beam,freeboard;
    Cargo load;
    std::string_view name;
    Color hull,trim;
};

// Leave a fairway outside the cranes and clear each pier return. Beam is
// the full beam, the common mooring origin is 25 m off the surveyed quay.
inline constexpr float sea=CityLayout::waterLevel;
inline constexpr Coaster fleet[]{
    {{{3945,sea,-3093}},63,20,6.6f,Cargo::Feeder,"AURORA KEY",oxide,ochre},
    {{{3945,sea,-3792}},94,27,6.3f,Cargo::Product,"SOLENT IRIS",{.065f,.102f,.147f,1},enamel},
    {{{3220,sea,-4005},true},78,24,7.2f,Cargo::Bulk,"MICA FALLS",{.34f,.129f,.081f,1},ochre},
    {{{3757,sea,-4005},true},54,19,5.7f,Cargo::Vehicles,"CAPE ROWAN",{.09f,.32f,.54f,1},teal}
};

inline void coastalCargo(Art& a,const Coaster& ship) {
    const auto& b=ship.berth;
    const float l=ship.halfLength,w=ship.beam*.5f,h=ship.freeboard;
    const bool roRo=ship.load==Cargo::Vehicles;
    // The vehicle ferry has a forward wheelhouse and full-width stern gate.
    const float bridge=(roRo?.49f:-.645f)*l;
    const float deck=h+(roRo?9.26f:0.f);
    struct Section { float station,width,sheer; };
    constexpr Section profile[]{{-1,.60f,.7f},{-.91f,.86f,.21f},{-.77f,1,0},{.53f,1,0},
        {.72f,.94f,.22f},{.84f,.79f,.58f},{.93f,.52f,1.3f},{.98f,.25f,1.82f},{1,.018f,2.1f}};
    const auto at=[&](Section q,float side,int band) {
        const float y=std::array{-2.f,.76f,1.07f,h+q.sheer-.32f,h+q.sheer}[band];
        return b.at(w*q.width*side*(band==0?.79f:band<3?.944f:1.f),y,q.station*l);
    };
    const Color paints[]{oxide,ink,ship.hull,ship.trim};
    for (unsigned j=1;j<std::size(profile);++j) {
        const auto p=profile[j-1],q=profile[j];
        a.bucket[MarineSteel].quad(at(p,-1,4),at(p,1,4),at(q,1,4),at(q,-1,4),{.51f,.54f,.51f,1},rise);
        for (float s:{-1.f,1.f}) {
            for (int k=0;k<4;++k)
                a.bucket[HullPlate].quad(at(p,s,k),at(q,s,k),at(q,s,k+1),at(p,s,k+1),paints[k],b.outward()*s);
            a.beam(White,at(p,s,4)+rise,at(q,s,4)+rise,.084f,.082f,chalk);
            const int posts=1+int((q.station-p.station)*l/4.f);
            for (int m=0;m<posts;++m) {
                const auto foot=rf::mix(at(p,s,4),at(q,s,4),float(m)/posts);
                a.beam(White,foot,foot+rise,.069f,.069f,chalk);
            }
        }
    }
    for (float s:{-1.f,1.f}) {
        const auto end=profile[s<0?0:std::size(profile)-1];
        for (int k=0;k<4;++k)
            a.bucket[HullPlate].quad(at(end,-1,k),at(end,1,k),at(end,1,k+1),at(end,-1,k+1),paints[k],b.along()*s);
        // Flat raised rubbing strake keeps the name readable against the flare.
        b.box(a,White,{s*w,.61f*h,0},{.084f,.44f*h,.88f*l},ship.hull);
        nameplate(a,b.at(s*(w+.062f),.61f*h,0),b.along()*(-s),ship.name,.84f*l,.316f*h);
        b.box(a,White,{s*w,.34f*h,0},{.16f,.145f,1.03f*l},ship.trim);
        for (float endZ:{-.83f,.77f})
            a.cyl(White,b.at(s*.55f*w,h+.87f,endZ*l),{1.83f,1.28f,1.83f},ink);
    }
    // Aft exhaust casing, wraparound wheelhouse, radar, liferafts and position lamps.
    b.box(a,NorthEnamel,{0,deck+3.82f,bridge},{1.43f*w,7.7f,11.8f},chalk);
    for (float s:{-1.f,1.f}) {
        for (int n=-2;n<=2;++n) for (float y:{2.2f,5.27f})
            b.box(a,n==1?WarmWindow:Glass,{s*.72f*w,deck+y,bridge+n*1.94f},{.19f,1.13f,1.39f},chalk);
        b.box(a,White,{s*w*.813f,deck+2.42f,bridge},{1.8f,1.42f,5.29f},enamel);
        b.box(a,White,{s*.87f*w,deck+9.f,bridge},{.09f,2.35f,6.92f},chalk);
        a.cyl(s>0?AmberLamp:CoolDiffuser,b.at(s*.855f*w,deck+10.76f,bridge),{.39f,.48f,.39f},chalk);
    }
    b.box(a,White,{0,deck+7.82f,bridge},{1.79f*w,.36f,12.25f},ship.trim);
    b.box(a,Glass,{0,deck+9.f,bridge},{1.72f*w,2.18f,6.8f},chalk);
    b.box(a,White,{0,deck+10.23f,bridge},{1.81f*w,.34f,7.34f},chalk);
    b.box(a,HullPlate,{0,deck+5.88f,bridge-8.34f},{4.32f,11.8f,3.8f},ship.trim);
    b.box(a,Charcoal,{0,deck+12.28f,bridge-8.34f},{4.48f,1.21f,3.96f},ink);
    a.cyl(White,b.at(0,deck+13.8f,bridge),{.37f,7.f,.37f},chalk);
    b.box(a,White,{0,deck+15,bridge},{5.71f,.24f,.56f},chalk);
    a.cyl(AmberLamp,b.at(0,deck+17.45f,bridge),{.32f,.39f,.32f},enamel);

    switch (ship.load) {
    case Cargo::Feeder:
        for (int row=0;row<5;++row)
            for (int col=-3;col<=3;++col)
                stack(a,b,col*2.52f,h,-23.f+row*12.9f,2+(row+col+3)%2,unsigned(row*7+col+3),false);
        break;
    case Cargo::Product:
        // Manifold and expansion loops, deck vents and raised inspection walk.
        for (int j=-3;j<=3;++j) {
            const float x=1.02f*j;
            b.box(a,Galvanized,{x,h+.75f,9},{.54f,.59f,118.f},j==0?enamel:chalk);
            for (float z:{-38.f,-12.f,14.f,40.f,63.f})
                a.cyl(White,b.at(x,h+1.f,z),{.81f,1.18f,.81f},oxide);
        }
        for (float s:{-1.f,1.f}) for (int i=0;i<6;++i) {
            const float z=-39.f+i*19.5f;
            a.cyl(MarineSteel,b.at(8.7f*s,h+.35f,z),{5.57f,.73f,5.57f},chalk);
            a.cyl(White,b.at(8.7f*s,h+1.48f,z),{1.15f,1.65f,1.15f},oxide);
            b.box(a,White,{0,h+1.38f,z+s*4.8f},{1.5f,2.76f,.19f},ink);
        }
        b.box(a,BridgeSteel,{0,h+2.78f,9},{1.9f,.19f,119.f},chalk);
        for (float s:{-1.f,1.f})
            b.box(a,White,{s*.94f,h+3.67f,9},{.075f,.083f,119.f},ochre);
        break;
    case Cargo::Bulk:
        for (float z:{-25.f,6.f,37.f}) {
            b.box(a,HullPlate,{0,h+.76f,z},{17.f,1.54f,23.41f},ink);
            for (int i=-3;i<=3;++i)
                b.box(a,MarineSteel,{0,h+1.81f,z+3.31f*i},{17.42f,.6f,3.18f},ship.trim);
        }
        derrick(a,b,0,h,-9.5f,-1,ship.trim);
        derrick(a,b,0,h,21.5f,1,ship.trim);
        break;
    case Cargo::Vehicles:
        b.box(a,NorthEnamel,{0,h+4.63f,-5.f},{1.76f*w,9.26f,1.43f*l},chalk);
        for (float s:{-1.f,1.f}) {
            b.box(a,White,{s*.883f*w,h+2.73f,-5.f},{.13f,1.47f,1.424f*l},ship.trim);
            for (int i=0;i<15;++i)
                b.box(a,Charcoal,{s*.886f*w,h+6.84f,-39.f+i*4.86f},{.19f,1.22f,3.51f},ink);
        }
        b.box(a,BridgeSteel,{0,h+4.69f,-.863f*l},{1.41f*w,8.94f,.56f},teal);
        for (int i=-3;i<=3;++i)
            b.box(a,White,{i*1.8f,h+4.69f,-.871f*l},{.27f,8.95f,.44f},ochre);
        break;
    }
    moor(a,b,w*.83f,h+.94f,l*.81f,l*1.06f);
    a.art.reflectionBoxes.push_back({b.at(0,h*.5f,0),b.extent({w,h*.5f,l*.84f}),0,ship.hull,.32f});
    a.art.reflectionBoxes.push_back({b.at(0,deck+5.f,bridge),b.extent({w*.72f,5.f,5.9f}),0,chalk,.18f});
    a.flush();
}

} // namespace relay::scenery::southhaven
