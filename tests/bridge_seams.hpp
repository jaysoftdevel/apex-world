#pragma once

#include "scenery/bridge_geometry.hpp"

#include <map>
#include <set>
#include <stdexcept>

namespace relay::scenery::test {
namespace bridge_test_detail {

bool closedBridgeMesh(std::span<const gfx::Vertex> mesh) {
    using Position=std::array<float,3>;
    using Edge=std::array<Position,2>;
    using Face=std::array<Position,3>;
    struct Use { unsigned faces{}; int winding{}; };
    if (mesh.empty() || mesh.size()%3u) return false;
    std::set<Face> faces;
    std::map<Edge,Use> edges;
    for (std::size_t n=0;n<mesh.size();n+=3u) {
        Face face;
        for (std::size_t i=0;i<face.size();++i) {
            const auto p=mesh[n+i].p;
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) return false;
            face[i]={p.x,p.y,p.z};
        }
        auto sorted=face;
        std::ranges::sort(sorted);
        if (sorted[0]==sorted[1] || sorted[1]==sorted[2] || !faces.insert(sorted).second) return false;
        for (std::size_t i=0;i<face.size();++i) {
            const auto& a=face[i];
            const auto& b=face[(i+1u)%face.size()];
            const bool forward=a<b;
            auto& use=edges[forward?Edge{a,b}:Edge{b,a}];
            ++use.faces;
            use.winding+=forward?1:-1;
        }
    }
    return std::ranges::all_of(edges,[](const auto& entry) {
        const auto& use=entry.second;
        return use.faces==2u && use.winding==0;
    });
}

} // namespace bridge_test_detail

inline void bridgeSeams() {
    const auto frame=[](float station) {
        const float turn=station*.038f;
        return BridgeFrame{{-std::cos(turn),0.f,std::sin(turn)},{std::sin(turn),0.f,std::cos(turn)}};
    };
    const auto point=[&](float station,UV edge) {
        const float turn=station*.038f;
        const V3 center{2442.f+(1.f-std::cos(turn))/.038f,12.f+station*.039f,-1823.f+std::sin(turn)/.038f};
        return center+frame(station).lateral*edge.u+V3{0,edge.v,0};
    };
    const std::array stations{bridgeSweepStations(0.f,9.28f),bridgeSweepStations(9.28f,19.65f),
        bridgeSweepStations(19.65f,23.21f)};
    const std::array parapets{
        std::array{BridgeParapetSpan{true,{true,false}},BridgeParapetSpan{}},
        std::array{BridgeParapetSpan{true,{false,true}},BridgeParapetSpan{true,{true,false}}},
        std::array{BridgeParapetSpan{},BridgeParapetSpan{true,{false,true}}}
    };
    MeshBuilder deck,wall,rail,girder;
    constexpr std::array railProfile{UV{-.0675f,1.055f},UV{-.0675f,1.205f},
        UV{.0675f,1.205f},UV{.0675f,1.055f}};
    for (std::size_t i=0;i<stations.size();++i) {
        const BridgeEndCaps caps{i==0u,i+1u==stations.size()};
        bridgeDeckSpan(deck,wall,stations[i],7.18f,parapets[i],caps,{},point,frame);
        bridgeSectionSweep(rail,stations[i],railProfile,bridgeBoxCaps,caps,{},point,frame);
        bridgeSectionSweep(girder,stations[i],cityGirderProfile,cityGirderCaps,caps,{},point,frame);
    }
    deck.vertices.insert(deck.vertices.end(),wall.vertices.begin(),wall.vertices.end());
    using bridge_test_detail::closedBridgeMesh;
    if (!closedBridgeMesh(deck.vertices) || !closedBridgeMesh(rail.vertices) || !closedBridgeMesh(girder.vertices))
        throw std::runtime_error("Bridge deck, rail or girder has a duplicate face, open seam or inconsistent winding");
    const auto duplicate=std::array{deck.vertices[0],deck.vertices[1],deck.vertices[2]};
    deck.vertices.insert(deck.vertices.end(),duplicate.begin(),duplicate.end());
    if (closedBridgeMesh(deck.vertices) || closedBridgeMesh(std::span(rail.vertices).subspan(3)))
        throw std::runtime_error("Bridge geometry audit missed a duplicate or missing triangle");
    constexpr float shared=.49f;
    if (bridgeUnderDeckDepth(0.f,9.28f,9.28f,0.f,.85f,shared)!=shared ||
        bridgeUnderDeckDepth(9.28f,19.65f,9.28f,shared,shared,0.f)!=shared ||
        bridgeUnderDeckDepth(9.28f,19.65f,19.65f,shared,shared,0.f)!=0.f ||
        bridgeUnderDeckDepth(0.f,9.28f,4.64f,0.f,.85f,shared)<.84f)
        throw std::runtime_error("Motorway girder profiles do not meet at the common bearing or close into the slab");
}

} // namespace relay::scenery::test
