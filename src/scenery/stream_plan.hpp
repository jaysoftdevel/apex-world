#pragma once

#include "city_queue.hpp"
#include "route_corridor.hpp"

#include <algorithm>
#include <span>
#include <vector>

namespace relay::scenery {

// Keep keys, never iterators, across publishes, terrain uploads and district warmups.
class StreamPlan {
    using Grid=CityVisuals::Grid;
    struct Request {
        float rank;
        Grid::key_type key;
    };
    struct Queue {
        std::vector<Request> entries;
        std::size_t next{};
        bool truncated{};
        void finish() {
            const auto used=std::min<std::size_t>(entries.size(),24);
            truncated=used<entries.size();
            std::partial_sort(entries.begin(),entries.begin()+used,entries.end(),[](auto a,auto b) {
                return a.rank!=b.rank?a.rank<b.rank:a.key<b.key;
            });
            entries.resize(used);
            next=0;
        }
        bool drained() const { return truncated && next==entries.size(); }
        Grid::iterator current(Grid& cells,bool ground) {
            // A cell may contain several terrain tiles. Keep it until they all launch.
            while (next<entries.size()) {
                auto i=cells.find(entries[next].key);
                if (i!=cells.end() && (ground?!i->second.terrain.empty():!i->second.jobs.empty())) return i;
                ++next;
            }
            return cells.end();
        }
    };
    Queue terrain_,geometry_;
    std::vector<scene_detail::ForecastSegment> segments_;
    V3 origin_{},turn_{},target_{};
    std::size_t exits_{};
    float speed_{},remaining_{};
public:
    void invalidate() { remaining_=0.f; }
    Grid::iterator nextGeometry(Grid& cells) { return geometry_.current(cells,false); }
    Grid::iterator nextTerrain(Grid& cells) { return terrain_.current(cells,true); }

    bool refresh(const Grid& cells,V3 eye,std::span<const V3> points,
                 std::span<const scene_detail::StreamBranch> branches,float speed,
                 const rf::CullingFrustum* guard,float dt) {
        remaining_-=std::clamp(dt,0.f,.1f);
        const auto turn=points.empty()?eye:points[points.size()/4];
        const auto target=points.empty()?eye:points.back();
        if (remaining_>0.f && !terrain_.drained() && !geometry_.drained() &&
            exits_==branches.size() && std::abs(speed-speed_)<10.f &&
            rf::flatDistance(eye,origin_)<24.f && rf::flatDistance(turn,turn_)<32.f &&
            rf::flatDistance(target,target_)<54.f) return false;
        remaining_=speed>0.f?.32f:.82f;
        origin_=eye;
        turn_=turn;
        target_=target;
        speed_=speed;
        exits_=branches.size();
        terrain_.entries.clear();
        geometry_.entries.clear();
        segments_.resize(points.size());
        const auto path=scene_detail::forecastSegments(points,segments_);
        // The coverage tier keeps a distant view warm independently of the direction
        // of travel. The route tier follows the actual bends, including side streets.
        constexpr float viewReach=3000.f,local=1500.f;
        // Exact coarse terrain coverage is already resident. Keep a turning
        // buffer on every side, with more time for refinement at motorway
        // speed. Long-range trees and skyline geometry keep their own reach.
        const float localGround=360.f+std::clamp(speed,0.f,110.f)*2.5f;
        const float forwardGround=localGround+260.f;
        constexpr float half=CityVisuals::cellSize*.5f;
        const float corridor=std::clamp(94.f+.72f*speed,94.f,177.f);
        const scene_detail::ForecastBounds envelope(points,corridor);
        const float weight=std::clamp(.24f-speed*.00084f,.14f,.24f);
        const auto lo=CityVisuals::cellAt(eye-V3{viewReach,0,viewReach});
        const auto hi=CityVisuals::cellAt(eye+V3{viewReach,0,viewReach});
        for (auto it=cells.lower_bound({lo.first-1,lo.second-1});it!=cells.end() && it->first.first<=hi.first;++it) {
            const auto [x,z]=it->first;
            if (z<lo.second-1 || z>hi.second) continue;
            const auto& cell=it->second;
            if (cell.terrain.empty() && cell.jobs.empty()) continue;
            const float distance=CityVisuals::distance(it->first,eye);
            if (distance>viewReach) continue;
            const bool visible=guard && CityVisuals::intersects(it->first,eye.y,*guard);
            const V3 center{(float(x)+.5f)*CityVisuals::cellSize,eye.y,(float(z)+.5f)*CityVisuals::cellSize};
            const V3 extent{half,0,half};
            float cost=distance+(guard && !visible && distance>140.f?72.f:0.f);
            if (!path.empty() && envelope.overlaps(center,extent)) {
                if (auto t=scene_detail::forecastArrival(path,center,extent,corridor,0.f)) {
                    // Prefer pavement on the trajectory to the second row of lots.
                    const auto onRoad=scene_detail::forecastArrival(path,center,extent,27.f,0.f);
                    cost=std::min(cost,onRoad?33.f+weight*(*onRoad):88.f+weight*(*t));
                }
            }
            if (!branches.empty() && distance<820.f) {
                const auto arrival=scene_detail::branchArrival(branches,center,extent);
                cost=std::min(cost,58.f+arrival*.27f);
            }
            if (distance>local && !visible && cost>local) continue;
            const Request request{cost-(cell.critical?24.f:0.f),it->first};
            if (!cell.jobs.empty()) geometry_.entries.push_back(request);
            // Cost includes the actual curved trajectory and junction exits.
            // A distant forecasted road may outrank a nearer off-route tile.
            if (!cell.terrain.empty() &&
                (distance<=localGround || (visible && distance<=forwardGround) || cost<=localGround))
                terrain_.entries.push_back(request);
        }
        geometry_.finish();
        terrain_.finish();
        return true;
    }
};

} // namespace relay::scenery
