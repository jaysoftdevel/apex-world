#pragma once
#include "track.hpp"
#include <stdexcept>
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
enum class Route { Oval,Course,Pit,Access,South,East,Shore };
inline constexpr std::array routes{Route::Oval,Route::Course,Route::Pit,Route::Access,
    Route::South,Route::East,Route::Shore};
inline constexpr std::array routeNames{"Oval","Infield course","Pit lane","Entrance",
    "South Esses","East Bend","Riverside"};
inline constexpr std::array exterior{Route::South,Route::East,Route::Shore};
inline constexpr float eastLimit=-750.f,westLimit=444.f,southLimit=-400.f,northLimit=360.f;
inline constexpr bool racing(Route r) { return r!=Route::Access && r!=Route::Pit; }
// Nodes in the surveyed oval (two 180 m straights and two 260 m radius turns).
inline constexpr unsigned straightSteps=45,arcSteps=208,secondTurn=straightSteps*2+arcSteps;
inline constexpr unsigned southOut=straightSteps+130,southIn=secondTurn+52;
inline constexpr unsigned eastOut=secondTurn+86,eastIn=secondTurn+194;
inline constexpr unsigned infieldOut=straightSteps+arcSteps/2,infieldIn=secondTurn+arcSteps/2;
inline constexpr V3 fork{-480,0,-213},merge{-361,0,281};
// Only bank the four clear stretches between connections. The 14 survey
// intervals (~55 m) at either end ease both elevation and slope to zero.
// The central datum stays fixed, so racing lines and route lengths survive.
inline float bankRise(V3 p) {
    const float x=p.x-origin.x,z=p.z-origin.z,ax=std::abs(x)-90.f;
    if (ax<=0.f || ax>=282.f || std::abs(z)>=282.f) return 0.f;
    const float rr=ax*ax+z*z;
    if (rr<=238.f*238.f || rr>=282.f*282.f) return 0.f;
    const float station=float(x>0.f?straightSteps:secondTurn)
        +std::atan2(ax,x>0.f?z:-z)*(float(arcSteps)/rf::pi);
    const auto ease=[](float v) { v=std::clamp(v,0.f,1.f); return v*v*(3.f-2.f*v); };
    constexpr std::array<std::array<float,2>,4> sections{{{88,128},{193,253},{298,334},{412,462}}};
    for (const auto& range:sections) {
        const float span=std::min(station-range[0],range[1]-station);
        if (span<=0.f) continue;
        const float offset=std::sqrt(rr)-260.f;
        // 12 degrees, rolling back into the existing ground at the fence.
        return .21255656f*offset*ease(span/14.f)*ease((22.f-std::abs(offset))/9.f);
    }
    return 0.f;
}
inline V3 bankNormal(V3 p) {
    constexpr V3 dx{.15f,0,0},dz{0,0,.15f};
    return rf::normalized(V3{bankRise(p-dx)-bankRise(p+dx),.30f,bankRise(p-dz)-bankRise(p+dz)});
}
inline constexpr V3 pitBox{origin.x+5.f,origin.y,origin.z+227.9f};
inline bool inPitBox(V3 p) {
    const V3 d=p-pitBox;
    return std::abs(d.x)<4.1f && std::abs(d.z)<2.35f && std::abs(d.y)<2.f;
}
inline V3 arcPoint(float side,unsigned i) {
    const float t=rf::pi*float(i)/float(arcSteps);
    return origin+V3{side*(90.f+260.f*std::sin(t)),0.f,side*260.f*std::cos(t)};
}
inline V3 arcTangent(float side,unsigned i) {
    const float t=rf::pi*float(i)/float(arcSteps);
    return {side*std::cos(t),0.f,-side*std::sin(t)};
}
inline constexpr float halfWidth(Route r) {
    return r==Route::Oval?9.5f:r==Route::Pit?9.f:7.f;
}
inline float boundary(V3 p) {
    const auto d=p-origin;
    const float bowl=std::hypot(std::max(0.f,std::abs(d.x)-90.f),d.z)-292.f;
    const float stand=std::max(std::abs(d.x)-120.f,std::abs(d.z-306.f)-50.f);
    const float gate=std::max(std::abs(d.x-364.f)-35.f,std::abs(d.z-54.f)-42.f);
    // Reserve the west entrance, offices and visitor parking up to the
    // setback from Northstar Drive. All are on the circuit's level terrace.
    const float forecourt=std::max(std::abs(d.x-408.f)-34.f,std::abs(d.z-29.f)-81.f);
    // The eastern perimeter follows the river. Reserve the runoff and
    // service strips, leaving the opposite bank and the public loop intact.
    const float annex=std::max({d.x-365.f,-396.f-d.z,d.z-323.f,
        -.70711f*(d.x+d.z+748.f),-.855f*(d.x+.60f*d.z+680.f),
        -.98f*(d.x+.205f*d.z+685.f),.70711f*(d.z-d.x-911.f),
        .8575f*(d.x-.60f*d.z-507.f)});
    return std::min({bowl,stand,gate,forecourt,annex});
}
inline bool reserved(V3 p,float margin=0.f) {
    const auto d=p-origin;
    return d.x>eastLimit-margin && d.x<westLimit+margin && d.z>southLimit-margin &&
        d.z<northLimit+margin && boundary(p)<=margin;
}
// Shared by the paving tessellator and tyre contacts. The entrance flares
// at its junction with the street, outside the controlled side of the gate.
inline float parkingEdge(V3 p) {
    const auto d=p-origin;
    if (d.x<370.f || d.x>450.f || d.z< -56.f || d.z>75.f) return 100.f;
    const float court=std::max(std::abs(d.x-410.f)-29.f,std::abs(d.z)-46.f);
    const float neck=std::max(std::abs(d.x-427.f)-5.f-.48f*std::max(0.f,d.z-58.f),
                              std::abs(d.z-53.f)-11.f);
    return std::min(court,neck);
}
inline float grade(V3 p,float original) {
    const auto d=p-origin;
    if (d.x<eastLimit-55.f || d.x>westLimit+55.f || d.z<southLimit-55.f || d.z>northLimit+55.f)
        return original;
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
            for (unsigned i=1;i<=arcSteps;++i) points.push_back(arcPoint(side,i));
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
    } else if (r==Route::South) {
        const auto start=arcPoint(1,southOut-straightSteps),end=arcPoint(-1,southIn-secondTurn);
        points.push_back(start);
        curve(start+arcTangent(1,southOut-straightSteps)*44.f,at(355,-202),at(311,-252));
        curve(at(267,-302),at(206,-244),at(166,-312));
        curve(at(126,-380),at(86,-388),at(28,-357));
        curve(at(-30,-326),at(-61,-278),at(-126,-327));
        curve(at(-222,-399),at(-329,-328),at(-283,-269));
        curve(at(-263,-243),end-arcTangent(-1,southIn-secondTurn)*47.f,end);
    } else if (r==Route::East) {
        const auto start=arcPoint(-1,eastOut-secondTurn),end=arcPoint(-1,eastIn-secondTurn);
        points.push_back(start);
        curve(start+arcTangent(-1,eastOut-secondTurn)*63.f,at(-405,-46),at(-418,-112));
        curve(at(-431,-178),at(-424,-245),origin+fork);
        curve(at(-522,-189),at(-477,-100),at(-518,-65));
        curve(at(-567,-23),at(-616,-12),at(-606,59));
        curve(at(-596,130),at(-510,72),at(-455,116));
        curve(at(-400,160),at(-448,251),origin+merge);
        curve(at(-294,304),end-arcTangent(-1,eastIn-secondTurn)*76.f,end);
    } else if (r==Route::Shore) {
        points.push_back(origin+fork);
        curve(at(-522,-189),at(-536,-123),at(-555,-88));
        curve(at(-605,4),at(-638,14),at(-657,105));
        curve(at(-676,196),at(-623,270),at(-548,279));
        curve(at(-473,288),at(-448,251),origin+merge);
    } else {
        points.push_back(at(390,70));
        curve(at(355,70),at(350,38),at(350,0));
    }
    return points;
}
inline const std::vector<V3>& path(Route r) {
    static const auto curves=[] {
        std::array<std::vector<V3>,routes.size()> data;
        for (auto route:routes) data[unsigned(route)]=build(route);
        return data;
    }();
    return curves[unsigned(r)];
}
// Reject whole groups of segments before evaluating the closest point. Tire
// samples never need to walk the entire infield spline.
inline float edge(V3 p,Route r) {
    if (r==Route::Oval) return std::abs(std::hypot(std::max(0.f,std::abs(p.x-origin.x)-90.f),p.z-origin.z)-260.f)-halfWidth(r);
    struct Block { V3 lo,hi; unsigned first,end; };
    static const auto blocks=[] {
        std::array<std::vector<Block>,routes.size()> result;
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
    if (p.z<origin.z-75.f) gap=std::min(gap,edge(p,Route::South));
    if (p.x<origin.x-118.f) gap=std::min(gap,edge(p,Route::East));
    if (p.x<origin.x-330.f) gap=std::min(gap,edge(p,Route::Shore));
    return gap;
}

inline float ovalOpening(V3 p) {
    float gap=edge(p,Route::Access);
    for (auto route:exterior) gap=std::min(gap,edge(p,route));
    return gap;
}

// Replace a run between two shared stations. The closing point is retained
// here for sampling but omitted from Track's closed-loop spatial index.
inline std::vector<V3> racingLoop(Venue venue) {
    const bool south=venue==Venue::NorthstarSouth || venue==Venue::NorthstarGP ||
                     venue==Venue::NorthstarEndurance;
    const bool riverside=venue==Venue::NorthstarShore || venue==Venue::NorthstarEndurance;
    const bool east=riverside || venue==Venue::NorthstarEast || venue==Venue::NorthstarGP;
    auto lap=path(Route::Oval);
    const auto splice=[](std::vector<V3>& base,unsigned first,unsigned last,const std::vector<V3>& branch) {
        if (first>=last || last>=base.size() || rf::distance(base[first],branch.front())>.01f ||
            rf::distance(base[last],branch.back())>.01f) throw std::logic_error("Disconnected Northstar branch");
        base.erase(base.begin()+first+1,base.begin()+last);
        base.insert(base.begin()+first+1,branch.begin()+1,branch.end()-1);
    };
    // Splice backwards so every earlier oval station keeps its survey index.
    if (east) {
        auto leg=path(Route::East);
        if (riverside) {
            const auto station=[&](V3 p) {
                return unsigned(std::ranges::find_if(leg,[&](V3 q){return rf::distance(origin+p,q)<.01f;})-leg.begin());
            };
            splice(leg,station(fork),station(merge),path(Route::Shore));
        }
        splice(lap,eastOut,eastIn,leg);
    }
    if (south) splice(lap,southOut,southIn,path(Route::South));
    if (venue==Venue::NorthstarInfield) splice(lap,infieldOut,infieldIn,path(Route::Course));
    return lap;
}
} // namespace relay::northstar
