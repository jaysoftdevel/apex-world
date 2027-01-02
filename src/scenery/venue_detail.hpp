#pragma once

#include "art.hpp"

namespace relay::scenery::venue {

inline constexpr V3 vertical{0,1,0};
inline constexpr Color dark{.043f,.064f,.086f,1},light{.84f,.89f,.92f,1},mint{.13f,.96f,.71f,1};

// A flush detail has a single front quad. Reserve solid parts for objects
// that project visibly in profile, especially on the angled parking islands.
struct Face {
    Art& a;
    V3 origin,out,right;
    float angle;
    Face(Art& art,V3 center,V3 normal)
        :a(art),origin(center),out(normal),right(rf::cross(vertical,normal)),angle(std::atan2(normal.x,normal.z)) {}
    V3 at(float x,float y,float depth) const { return origin+right*x+vertical*y+out*depth; }
    void box(Finish f,float x,float y,float d,V3 size,Color color) const {
        a.cube(f,at(x,y,d),size,color,angle);
    }
    void plate(Finish f,float x,float y,float d,float width,float height,Color color) const {
        const auto c=at(x,y,d),u=right*(width*.5f),v=vertical*(height*.5f);
        a.bucket[f].quad(c-u-v,c+u-v,c+u+v,c-u+v,color,out);
    }
};

// Mounted scanner with hood, display, ticket slot and ready light.
inline void reader(const Face& f) {
    f.box(AnodizedTrim,0,0,.034f,{.224f,.408f,.076f},dark);
    f.box(AnodizedTrim,0,.201f,.074f,{.24f,.033f,.15f},light);
    f.plate(NeutralDiffuser,0,.092f,.077f,.167f,.099f,{.35f,.78f,.98f,1});
    f.plate(White,0,-.041f,.077f,.194f,.065f,light);
    f.plate(White,0,-.041f,.082f,.158f,.031f,dark);
    f.plate(NeutralDiffuser,0,-.134f,.077f,.101f,.027f,mint);
}

// Cash drawer, talk-through grille and horizontal shutter handle.
inline void transaction(const Face& f) {
    f.box(AnodizedTrim,0,.064f,.04f,{.69f,.12f,.09f},dark);
    f.plate(White,0,.068f,.091f,.51f,.034f,light);
    f.box(AnodizedTrim,0,.018f,.197f,{.66f,.044f,.30f},light);
    f.box(AnodizedTrim,0,.54f,.018f,{.24f,.27f,.051f},dark);
    for (int i=-1;i<=1;++i) f.plate(White,0,.54f+.062f*i,.049f,.16f,.023f,light);
}

inline void camera(const Face& f) {
    f.box(AnodizedTrim,0,0,.025f,{.168f,.32f,.074f},dark);
    f.a.beam(AnodizedTrim,f.at(0,-.09f,.035f),f.at(0,.068f,.31f),.078f,.078f,light);
    f.box(White,0,.157f,.38f,{.254f,.196f,.457f},light);
    f.box(AnodizedTrim,0,.255f,.417f,{.297f,.039f,.56f},dark);
    f.plate(White,0,.147f,.614f,.207f,.148f,dark);
    f.plate(NeutralDiffuser,.073f,.19f,.62f,.029f,.027f,mint);
}

inline void louvres(const Face& f,float width,float height) {
    f.plate(White,0,0,.008f,width,height,dark);
    for (int i=-2;i<=2;++i)
        f.box(AnodizedTrim,0,height*.17f*i,.036f,{width*.94f,height*.057f,.069f},light);
}

// Low-profile personnel door for the service side of the stands.
inline void serviceDoor(const Face& f,Color accent) {
    f.box(AnodizedTrim,0,1.235f,.025f,{1.27f,2.47f,.082f},light);
    f.plate(White,0,1.2f,.073f,1.13f,2.39f,dark);
    f.plate(White,0,.19f,.082f,1.09f,.32f,light);
    f.plate(White,0,1.75f,.082f,.76f,.69f,light);
    f.plate(White,0,1.75f,.091f,.68f,.61f,{.13f,.24f,.29f,1});
    f.box(AnodizedTrim,.327f,1.05f,.12f,{.312f,.064f,.095f},light);
    f.box(White,0,2.61f,.1f,{1.43f,.16f,.26f},accent);
    f.plate(NeutralDiffuser,0,2.61f,.236f,1.01f,.077f,light);
}

// Lower impact rail, paired catches, hand grips and caution panels.
inline void shutter(const Face& f,float width,Color accent) {
    f.box(AnodizedTrim,0,.079f,.031f,{width,.15f,.08f},dark);
    for (float side:{-1.f,1.f}) {
        const float x=side*(width*.5f-.25f);
        f.plate(White,x,.48f,.012f,.28f,.61f,dark);
        for (int i=0;i<3;++i)
            f.plate(White,x,.29f+i*.184f,.02f,.266f,.082f,accent);
        f.box(AnodizedTrim,x-side*.55f,.219f,.064f,{.194f,.28f,.148f},light);
    }
    for (float x:{-.26f,.26f})
        f.box(AnodizedTrim,x,.774f,.064f,{.066f,.088f,.149f},dark);
    f.box(AnodizedTrim,0,.774f,.14f,{.55f,.066f,.075f},light);
}

} // namespace relay::scenery::venue
