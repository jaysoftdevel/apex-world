#pragma once

#include "highway.hpp"
#include "world_art.hpp"
#include <algorithm>
#include <cmath>
#include <span>

namespace relay::scenery {

// Burn the underside footprint once into two spare channels below the light
// probes. One filtered lookup covers moving vehicles and static geometry alike.
// Coverage is a soft sky aperture, not another directional sun shadow.
inline void bakeDeckMask(std::span<unsigned char> mask,int size,V3 origin,float step,
                         float verticalRange,const Highway& highway) {
    constexpr float penumbra=6.f;
    const auto pixel=[&](float v) { return std::clamp(int(std::floor(v/step)),0,size-1); };
    const auto fade=[](float d) {
        const float u=std::clamp(d,0.f,1.f);
        return u*u*(3.f-2.f*u);
    };
    for (const auto& road:highway.sections()) {
        for (std::size_t i=1;i<road.stations.size();++i) {
            const auto& a=road.stations[i-1];
            const auto& b=road.stations[i];
            const auto axis=b.center-a.center;
            const float length2=axis.x*axis.x+axis.z*axis.z;
            if (length2<.0001f) continue;
            const float leftA=-road.edge(a,-1.f),leftB=-road.edge(b,-1.f);
            const float rightA=road.edge(a,1.f),rightB=road.edge(b,1.f);
            const float reach=penumbra+std::max({leftA,leftB,rightA,rightB});
            const int minX=pixel(std::min(a.center.x,b.center.x)-reach-origin.x);
            const int maxX=pixel(std::max(a.center.x,b.center.x)+reach-origin.x);
            const int minZ=pixel(std::min(a.center.z,b.center.z)-reach-origin.z);
            const int maxZ=pixel(std::max(a.center.z,b.center.z)+reach-origin.z);
            const float inverseLength=1.f/std::sqrt(length2);
            for (int z=minZ;z<=maxZ;++z) for (int x=minX;x<=maxX;++x) {
                const float dx=origin.x+(float(x)+.5f)*step-a.center.x;
                const float dz=origin.z+(float(z)+.5f)*step-a.center.z;
                const float u=(axis.x*dx+axis.z*dz)/length2;
                const float t=std::clamp(u,0.f,1.f);
                const float endDistance=std::abs(u-t)/inverseLength;
                if (endDistance>=penumbra) continue;
                const auto right=rf::mix(a.right,b.right,t);
                const float lateral=(dx-axis.x*t)*right.x+(dz-axis.z*t)*right.z;
                const float left=rf::mix(leftA,leftB,t),rightEdge=rf::mix(rightA,rightB,t);
                const float inset=std::min(left+lateral,rightEdge-lateral);
                const float coverage=fade(.5f+inset/(2.f*penumbra))*(1.f-fade(endDistance/penumbra))*
                    std::min(1.f,(left+rightEdge)/19.f);
                const int strength=int(std::lround(coverage*255.f));
                const auto at=(std::size_t(z)*size+x)*4u;
                if (!strength || strength<mask[at+1]) continue;
                const float y=a.center.y+axis.y*t+rf::mix(a.crossfall,b.crossfall,t)*lateral;
                const auto height=static_cast<unsigned char>(std::lround(
                    std::clamp((y-origin.y)/verticalRange,0.f,1.f)*float(strength)));
                if (strength==mask[at+1] && height<=mask[at]) continue;
                mask[at]=height;
                mask[at+1]=static_cast<unsigned char>(strength);
            }
        }
    }
}

// BA hold a separate height-weighted sky obstruction field. Distance
// to the oriented footprint lets a tower affect the sidewalk without
// projecting a permanent black rectangle across the road. Bound the
// influence on low cottages and fade below the roofline in the shader.
inline void bakeBuildingMask(std::span<unsigned char> mask,int size,V3 origin,float step,
                             float verticalRange,std::span<const MapBuilding> buildings) {
    const auto pixel=[&](float v) { return std::clamp(int(std::floor(v/step)),0,size-1); };
    for (const auto& building:buildings) {
        const auto stamp=[&](V3 center,float w,float d,float height) {
            if (height<2.5f || w<1.f || d<1.f || center.y>=origin.y+verticalRange) return;
            const float reach=std::min(28.f,4.f+height*.48f);
            const float radius=std::hypot(w,d)+reach;
            const float top=rf::clamp((center.y+std::min(30.f,height)-origin.y)/verticalRange);
            const float shade=std::min(.51f,.14f+.009f*height)*std::min(1.f,(w+d)*.074f);
            const int x0=pixel(center.x-origin.x-radius),x1=pixel(center.x-origin.x+radius);
            const int z0=pixel(center.z-origin.z-radius),z1=pixel(center.z-origin.z+radius);
            for (int z=z0;z<=z1;++z) for (int x=x0;x<=x1;++x) {
                const V3 delta{origin.x+(float(x)+.5f)*step-center.x,0.f,origin.z+(float(z)+.5f)*step-center.z};
                const float dx=std::max(0.f,std::abs(rf::dot(delta,building.right))-w);
                const float dz=std::max(0.f,std::abs(rf::dot(delta,building.front))-d);
                const float r2=(dx*dx+dz*dz)/(reach*reach);
                if (r2>=1.f) continue;
                const float u=1.f-std::sqrt(r2);
                const int strength=int(std::lround(255.f*shade*u*u*(3.f-2.f*u)));
                const auto at=(std::size_t(z)*size+x)*4u;
                if (strength<=mask[at+3]) continue;
                mask[at+2]=static_cast<unsigned char>(std::lround(top*float(strength)));
                mask[at+3]=static_cast<unsigned char>(strength);
            }
        };
        stamp(building.center,building.halfWidth,building.halfDepth,building.roofHeight);
        if (building.rearWing) {
            const auto& wing=*building.rearWing;
            stamp(wing.center,wing.halfWidth,wing.halfDepth,std::min(4.5f,building.roofHeight));
        }
    }
}

} // namespace relay::scenery
