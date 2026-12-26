#pragma once

#include <algorithm>
#include <array>
#include <iterator>
#include <cmath>

namespace relay::port {

// The main freight route crosses older local streets at an angle.
// Match both adjacent survey nodes, in either travel direction.
inline constexpr std::array freightRoute{1583u,1580u,1579u,1588u,1707u,1054u,1055u,1859u,1622u,1595u,1596u};
inline bool freightThrough(unsigned junction,const auto& in,const auto& out) {
    const auto a=in[in[0]==junction],b=out[out[0]==junction];
    for (unsigned i=1;i+1<freightRoute.size();++i) {
        if (freightRoute[i]!=junction || junction==1579u || junction==1595u) continue;
        const auto l=freightRoute[i-1],r=freightRoute[i+1];
        return (a==l && b==r) || (a==r && b==l);
    }
    return false;
}

// West is +X and south is -Z. Each row describes a straight shoreline
// between two latitudes. Jumps between rows are the ends of the piers.
struct Reach { float north,south,top,bottom; };
// Westernmost surveyed street junction. Share this edge between both
// maps, the physical water boundary and the visible tidal basin.
inline constexpr float westLimit=4498.64f;
inline constexpr Reach coast[]{
    {-2464,-2470,westLimit,4480}, {-2470,-2550,4480,4350}, {-2550,-2610,4350,4240},
    {-2610,-2710,4240,4200}, {-2710,-2790,4200,4070}, {-2790,-2880,4070,3980},
    {-2880,-3000,3980,3920}, {-3000,-3190,3920,3920},
    {-3190,-3300,4270,4270}, {-3300,-3540,3920,3920},
    {-3540,-3650,4220,4220}, {-3650,-3940,3920,3920},
    {-3940,-3980,3880,3840}, {-3980,-4100,3070,2990}, {-4100,-4190,2990,2900},
    {-4190,-4310,2900,2870}, {-4310,-4480,2870,2780}, {-4480,-4536,2780,2769.5f}
};
inline constexpr float apron=1.48f;
inline constexpr float quay=3920.f;
inline constexpr float southWall=-3980.f;

// Surveyed in metres, independent of the streaming grid. Rectangles can be
// split exactly at both terrain resolutions, including the ends of the piers.
struct Plot {
    float x0,x1,z0,z1;
    constexpr bool contains(float x,float z,float pad=0.f) const {
        return x>=x0-pad && x<=x1+pad && z>=z0-pad && z<=z1+pad;
    }
};
inline constexpr Plot yards[]{
    {3370,4270,-3980,-2990},{3140,3370,-3980,-3590}
};
struct Garden {
    float x,z;
    static constexpr float width=26.f,depth=17.f,walk=3.2f;
    constexpr Plot bed(float side,float row) const {
        return {x+(side<0?-width:walk),x+(side<0?-walk:width),
                z+(row<0?-depth:walk),z+(row<0?-walk:depth)};
    }
};
inline constexpr Garden gardens[]{{3626,-3150},{3639,-3571},{3315,-3861}};
inline constexpr bool paved(float x,float z) {
    if (!yards[0].contains(x,z) && !yards[1].contains(x,z)) return false;
    for (auto g:gardens) {
        const float u=x>g.x?x-g.x:g.x-x,v=z>g.z?z-g.z:g.z-z;
        if (u<=g.width && u>=g.walk && v<=g.depth && v>=g.walk) return false;
    }
    return true;
}

inline float edge(Reach r,float z) {
    return r.top+(r.bottom-r.top)*std::clamp((z-r.north)/(r.south-r.north),0.f,1.f);
}
inline bool wet(float x,float z) {
    if (x<2600.f || x>westLimit || z>coast[0].north || z<coast[std::size(coast)-1].south) return false;
    for (auto r:coast) if (z>=r.south) return x>edge(r,z);
    return false;
}
inline float distance(float x,float z) {
    if (x<2520.f || x>westLimit+80.f || z>coast[0].north+80.f) return 80.f;
    float d=80.f;
    float last=coast[0].top;
    for (auto r:coast) {
        if (z>r.north+d) break;
        if (z>=r.south-d) {
            const float dx=r.bottom-r.top,dz=r.south-r.north;
            const float t=std::clamp(((x-r.top)*dx+(z-r.north)*dz)/(dx*dx+dz*dz),0.f,1.f);
            d=std::min(d,std::hypot(x-r.top-t*dx,z-r.north-t*dz));
            d=std::min(d,std::hypot(x-westLimit,z-std::clamp(z,r.south,r.north)));
            if (last!=r.top)
                d=std::min(d,std::hypot(z-r.north,x-std::clamp(x,std::min(last,r.top),std::max(last,r.top))));
        }
        last=r.bottom;
    }
    return wet(x,z)?-d:d;
}

inline float smooth(float u) {
    u=std::clamp(u,0.f,1.f);
    return u*u*(3.f-2.f*u);
}
inline bool reserved(float x,float z,float radius=0.f) {
    return (x+radius>3370.f && z-radius<-2870.f) ||
           (x+radius>2960.f && z-radius<-3590.f) || (x+radius>3850.f && z-radius<-2570.f);
}
inline float grade(float x,float z,float base) {
    if (x<2760.f || z>-2290.f) return base;
    const float apronWest=smooth((x-2930.f)/615.f)*smooth((-z-2330.f)/720.f);
    const float apronSouth=smooth((x-2760.f)/440.f)*smooth((-z-3110.f)/660.f);
    return base+(apron-base)*std::max(apronWest,apronSouth);
}
} // namespace relay::port
