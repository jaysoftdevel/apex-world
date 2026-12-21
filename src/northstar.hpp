#pragma once
#include <frontier/math.hpp>
#include <string_view>
#include <vector>

// Northstar Motor Park. Points are in the same metre grid as the city, with +Z north.
// Facing north, camera right and geographical east are -X. The main gate
// faces the airport. All surfaces, stands and the pit lane use this origin.
namespace relay::northstar {
using rf::V3;
inline constexpr std::string_view gateName="Northstar Motor Park";
inline constexpr V3 origin{-1770,35,3980};
inline constexpr std::string_view parkway="Northstar Parkway",loop="Northstar Drive";
// Reserve the full plot and service roads before suburban streets are grown.
inline bool district(V3 p,float margin=0.f) {
    return std::abs(p.x-origin.x)<486.f+margin && p.z>origin.z-440.f-margin;
}
enum class Route { Oval,Course,Pit,Access };
inline constexpr std::array routes{Route::Oval,Route::Course,Route::Pit,Route::Access};
inline constexpr float halfWidth(Route r) {
    return r==Route::Oval?9.5f:r==Route::Pit?9.f:7.f;
}
inline float boundary(V3 p) {
    const auto d=p-origin;
    const float bowl=std::hypot(std::max(0.f,std::abs(d.x)-90.f),d.z)-292.f;
    const float stand=std::max(std::abs(d.x)-120.f,std::abs(d.z-306.f)-50.f);
    const float gate=std::max(std::abs(d.x-364.f)-35.f,std::abs(d.z-54.f)-42.f);
    return std::min({bowl,stand,gate});
}
inline bool reserved(V3 p,float margin=0.f) {
    return std::abs(p.x-origin.x)<400.f+margin && std::abs(p.z-origin.z)<360.f+margin && boundary(p)<=margin;
}
inline float grade(V3 p,float original) {
    if (std::abs(p.x-origin.x)>450.f || std::abs(p.z-origin.z)>405.f) return original;
    const float t=rf::clamp((boundary(p)-4.f)/45.f);
    return rf::mix(origin.y,original,t*t*(3.f-2.f*t));
}
inline std::vector<V3> build(Route r) {
    std::vector<V3> points;
    const auto at=[](float x,float z) { return origin+V3{x,0,z}; };
    const auto line=[&](V3 p) {
        const auto start=points.back();
        const int n=int(std::ceil(rf::distance(start,p)/4.f));
        for (int i=1;i<=n;++i) points.push_back(rf::mix(start,p,float(i)/float(n)));
    };
    const auto curve=[&](V3 b,V3 c,V3 end) {
        const auto a=points.back();
        const int n=int(std::ceil((rf::distance(a,b)+rf::distance(b,c)+rf::distance(c,end))/3.5f));
        for(int i=1;i<=n;++i) {
            const float t=float(i)/float(n),u=1.f-t;
            const auto v=(b-a)*(3.f*t*u*u)+(c-a)*(3.f*t*t*u)+(end-a)*(t*t*t);
            line(a+v);
        }
    };
    if (r==Route::Oval) {
        points.push_back(at(-90,260));
        for (float side:{1.f,-1.f}) {
            line(at(side*90,side*260));
            for(int i=1;i<=208;++i) {
                const float t=rf::pi*float(i)/208.f;
                points.push_back(at(side*(90.f+260.f*std::sin(t)),side*260.f*std::cos(t)));
            }
        }
        points.back()=points.front();
    } else if (r==Route::Course) {
        points.push_back(at(350,0));
        curve(at(350,-108),at(232,-185),at(189,-121));
        curve(at(157,-73),at(250,-10),at(209,57));
        curve(at(168,124),at(112,114),at(80,76));
        curve(at(40,28),at(103,-56),at(47,-114));
        curve(at(-17,-180),at(-93,-192),at(-140,-158));
        curve(at(-214,-104),at(-61,-66),at(-81,23));
        curve(at(-105,130),at(-219,114),at(-201,27));
        curve(at(-187,-41),at(-235,-103),at(-287,-84));
        curve(at(-326,-70),at(-350,-46),at(-350,0));
    } else if (r==Route::Pit) {
        points.push_back(at(-220,225.167f));
        curve(at(-162,258.653f),at(-141,234),at(-78,234));
        line(at(78,234));
        curve(at(141,234),at(162,258.653f),at(220,225.167f));
    } else {
        points.push_back(at(390,70));
        curve(at(355,70),at(350,38),at(350,0));
    }
    return points;
}
inline const std::vector<V3>& path(Route r) {
    static const std::array curves{build(Route::Oval),build(Route::Course),build(Route::Pit),build(Route::Access)};
    return curves[unsigned(r)];
}
// Reject whole groups of segments before evaluating the closest point. Tire
// samples never need to walk the entire infield spline.
inline float edge(V3 p,Route r) {
    if (r==Route::Oval) return std::abs(std::hypot(std::max(0.f,std::abs(p.x-origin.x)-90.f),p.z-origin.z)-260.f)-halfWidth(r);
    struct Block { V3 lo,hi; unsigned first,end; };
    static const auto blocks=[] {
        std::array<std::vector<Block>,4> result;
        for (auto route:routes) {
            const auto& nodes=path(route);
            for (unsigned i=1;i<nodes.size();i+=32) {
                Block b{nodes[i-1],nodes[i-1],i,std::min(i+32u,unsigned(nodes.size()))};
                for (unsigned j=i;j<b.end;++j) {
                    const auto v=nodes[j];
                    b.lo.x=std::min(b.lo.x,v.x); b.hi.x=std::max(b.hi.x,v.x);
                    b.lo.z=std::min(b.lo.z,v.z); b.hi.z=std::max(b.hi.z,v.z);
                }
                result[unsigned(route)].push_back(b);
            }
        }
        return result;
    }();
    p.y=origin.y;
    float best=std::numeric_limits<float>::max();
    const auto& nodes=path(r);
    for(const auto& b:blocks[unsigned(r)]) {
        const float dx=std::max({b.lo.x-p.x,0.f,p.x-b.hi.x});
        const float dz=std::max({b.lo.z-p.z,0.f,p.z-b.hi.z});
        if(dx*dx+dz*dz>=best) continue;
        for(unsigned j=b.first;j<b.end;++j) {
            const auto d=nodes[j]-nodes[j-1],q=p-nodes[j-1];
            const auto offset=q-d*rf::clamp(rf::dot(d,q)/std::max(.000001f,rf::dot(d,d)));
            best=std::min(best,rf::dot(offset,offset));
        }
    }
    return std::sqrt(best)-halfWidth(r);
}
inline float pavementEdge(V3 p) {
    float gap=edge(p,Route::Oval);
    if (p.z>origin.z+211.f) gap=std::min(gap,edge(p,Route::Pit));
    if (p.x>origin.x+325.f) gap=std::min(gap,edge(p,Route::Access));
    if (p.z<origin.z+148.f) gap=std::min(gap,edge(p,Route::Course));
    return gap;
}
} // namespace relay::northstar
