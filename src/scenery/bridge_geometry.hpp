#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace relay::scenery {

struct BridgeEndCaps { bool first{},last{}; };
struct BridgeFrame { V3 lateral,forward; };

// Use the original surveyed endpoints at every span boundary. Re-evaluating
// the endpoint with a normalized fraction can round it into the next span.
inline std::vector<float> bridgeSweepStations(float from,float to) {
    const unsigned steps=std::max(1u,unsigned(std::ceil((to-from)/1.4f)));
    std::vector<float> result(steps+1u);
    result.front()=from;
    for (unsigned i=1;i<steps;++i) result[i]=rf::mix(from,to,float(i)/float(steps));
    result.back()=to;
    return result;
}

template<std::size_t N,class Point,class Frame>
void bridgeSectionSweep(MeshBuilder& mesh,std::span<const float> stations,const std::array<UV,N>& profile,
                        std::span<const std::array<unsigned,3>> capTriangles,BridgeEndCaps caps,Color tint,
                        Point point,Frame frame) {
    constexpr V3 up{0,1,0};
    std::array<float,N> widths;
    for (std::size_t i=0;i<N;++i) {
        const auto p=profile[i],q=profile[(i+1u)%N];
        widths[i]=std::hypot(q.u-p.u,q.v-p.v);
    }
    const auto ring=[&](float at) {
        std::array<V3,N> vertices;
        for (std::size_t i=0;i<N;++i) vertices[i]=point(at,profile[i]);
        return vertices;
    };
    const auto cap=[&](const std::array<V3,N>& vertices,V3 face) {
        for (const auto& [a,b,c]:capTriangles)
            mesh.triangle(vertices[a],vertices[b],vertices[c],tint,face,profile[a],profile[b],profile[c]);
    };
    auto a=ring(stations.front());
    if (caps.first) cap(a,frame(stations.front()).forward*-1.f);
    for (std::size_t step=1;step<stations.size();++step) {
        const float from=stations[step-1u],to=stations[step];
        const auto side=frame((from+to)*.5f).lateral;
        const auto b=ring(to);
        for (std::size_t i=0;i<N;++i) {
            const auto next=(i+1u)%N;
            const auto p=profile[i],q=profile[next];
            const auto normal=up*(q.u-p.u)-side*(q.v-p.v);
            const float width=widths[i];
            mesh.triangle(a[i],b[i],b[next],tint,normal,{from,0},{to,0},{to,width});
            mesh.triangle(a[i],b[next],a[next],tint,normal,{from,0},{to,width},{from,width});
        }
        a=b;
    }
    if (caps.last) cap(a,frame(stations.back()).forward);
}

inline constexpr std::array bridgeBoxCaps{
    std::array{0u,1u,2u},std::array{0u,2u,3u}
};

inline constexpr std::array cityGirderProfile{
    UV{-.185f,-.984f}, UV{-.185f,-.885f}, UV{-.0775f,-.885f}, UV{-.0775f,-.519f},
    UV{-.185f,-.519f}, UV{-.185f,-.420f}, UV{.185f,-.420f}, UV{.185f,-.519f},
    UV{.0775f,-.519f}, UV{.0775f,-.885f}, UV{.185f,-.885f}, UV{.185f,-.984f}
};
// Include the intermediate vertices from the flange-to-web edges. A pair of
// full-width rectangles and a web quad makes T-junctions in the end cap.
inline constexpr std::array cityGirderCaps{
    std::array{0u,1u,2u},std::array{0u,2u,9u},std::array{0u,9u,11u},std::array{9u,10u,11u},
    std::array{2u,3u,8u},std::array{2u,8u,9u},
    std::array{3u,4u,5u},std::array{3u,5u,6u},std::array{3u,6u,8u},std::array{6u,7u,8u}
};

inline float bridgeUnderDeckDepth(float start,float end,float station,float entry,float full,float exit) {
    if (station<=start) return entry;
    if (station>=end) return exit;
    const float transition=std::min((end-start)*.45f,3.8f);
    const auto fade=[](float t) {
        t=rf::clamp(t);
        return t*t*(3.f-2.f*t);
    };
    return std::min(rf::mix(entry,full,fade((station-start)/transition)),
                    rf::mix(exit,full,fade((end-station)/transition)));
}

struct BridgeParapetSpan { bool present{}; BridgeEndCaps caps; };
inline constexpr float bridgeParapetWidth=.44f;

template<class Point,class Frame>
void bridgeDeckSpan(MeshBuilder& deck,MeshBuilder& wall,std::span<const float> stations,
                    float halfWidth,std::array<BridgeParapetSpan,2> parapets,BridgeEndCaps caps,
                    Color deckTint,Point point,Frame frame) {
    constexpr V3 up{0,1,0};
    constexpr float bottom=-.622f,top=-.162f,wallTop=.38f;
    const std::array across{-halfWidth,-halfWidth+bridgeParapetWidth,halfWidth-bridgeParapetWidth,halfWidth};
    struct Section {
        std::array<V3,4> lower,upper,parapet;
    };
    const auto ring=[&](float at) {
        Section section;
        for (std::size_t i=0;i<across.size();++i) {
            section.lower[i]=point(at,{across[i],bottom});
            section.upper[i]=point(at,{across[i],top});
            if (parapets[i/2u].present) section.parapet[i]=point(at,{across[i],wallTop});
        }
        return section;
    };
    const auto cap=[&](const Section& section,V3 normal,bool first) {
        if (first?caps.first:caps.last) {
            for (std::size_t i=0;i+1u<across.size();++i)
                deck.quad(section.lower[i],section.upper[i],section.upper[i+1u],section.lower[i+1u],deckTint,normal);
        }
        for (std::size_t side=0;side<parapets.size();++side) {
            const auto& parapet=parapets[side];
            if (parapet.present && (first?parapet.caps.first:parapet.caps.last)) {
                const auto i=side*2u;
                wall.quad(section.upper[i],section.parapet[i],section.parapet[i+1u],section.upper[i+1u],{},normal);
            }
        }
    };
    const auto emit=[&](MeshBuilder& mesh,V3 a,V3 b,V3 c,V3 d,Color tint,V3 n,float from,float to,float width) {
        mesh.triangle(a,b,c,tint,n,{from,0},{to,0},{to,width});
        mesh.triangle(a,c,d,tint,n,{from,0},{to,width},{from,width});
    };
    auto a=ring(stations.front());
    cap(a,frame(stations.front()).forward*-1.f,true);
    for (std::size_t step=1;step<stations.size();++step) {
        const float from=stations[step-1u],to=stations[step];
        const auto b=ring(to);
        const auto lateral=frame((from+to)*.5f).lateral;
        for (std::size_t i=0;i+1u<across.size();++i) {
            const auto next=i+1u;
            const float width=across[next]-across[i];
            emit(deck,a.lower[i],b.lower[i],b.lower[next],a.lower[next],deckTint,up*-1.f,from,to,width);
            if (i==1u || !parapets[i/2u].present) {
                emit(deck,a.upper[i],b.upper[i],b.upper[next],a.upper[next],deckTint,up,from,to,width);
                continue;
            }
            // The parapet and slab attach along the same edge. Neither
            // emits an internal face across the concrete-to-concrete join.
            emit(wall,a.parapet[i],b.parapet[i],b.parapet[next],a.parapet[next],{},up,from,to,width);
            emit(wall,a.upper[i],b.upper[i],b.parapet[i],a.parapet[i],{},lateral*-1.f,from,to,wallTop-top);
            emit(wall,a.upper[next],b.upper[next],b.parapet[next],a.parapet[next],{},lateral,from,to,wallTop-top);
        }
        for (const auto side:{0u,3u}) {
            const auto normal=lateral*(side==0u?-1.f:1.f);
            emit(deck,a.lower[side],b.lower[side],b.upper[side],a.upper[side],deckTint,normal,from,to,top-bottom);
        }
        a=b;
    }
    cap(a,frame(stations.back()).forward,false);
}

} // namespace relay::scenery
