#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <span>

namespace relay::scene_detail {

// Geometry preparation and GPU residency use the same path and junction footprints.
struct StreamBranch {
    V3 origin,axis;
    float reach{},lead{};
};

inline float branchArrival(std::span<const StreamBranch> exits,V3 center,V3 half) {
    float nearest=std::numeric_limits<float>::max();
    for (const auto& e:exits) {
        const V3 v=center-e.origin;
        const float side=std::abs(v.x*e.axis.z-v.z*e.axis.x);
        if (side>70.f+half.x*std::abs(e.axis.z)+half.z*std::abs(e.axis.x)) continue;
        const float depth=rf::dot(e.axis,v);
        const float extent=half.x*std::abs(e.axis.x)+half.z*std::abs(e.axis.z);
        if (depth+extent<0.f || depth-extent>e.reach) continue;
        nearest=std::min(nearest,e.lead+std::max(0.f,depth-extent));
    }
    return nearest;
}

// A quick exclusion test for the exact route-segment clipping in a forecast
// refresh. Bound every bend, including approaches that double back. A little
// padding covers floating point error in the segment endpoint reconstruction.
struct ForecastBounds {
    float west{},east{},south{},north{};
    explicit ForecastBounds(std::span<const V3> points,float corridor) {
        if (points.empty()) return;
        west=east=points.front().x;
        south=north=points.front().z;
        for (auto point:points) {
            west=std::min(west,point.x);
            east=std::max(east,point.x);
            south=std::min(south,point.z);
            north=std::max(north,point.z);
        }
        const float pad=corridor+.1f;
        west-=pad;
        east+=pad;
        south-=pad;
        north+=pad;
    }
    bool overlaps(V3 center,V3 half) const {
        return center.x+half.x>=west && center.x-half.x<=east &&
            center.z+half.z>=south && center.z-half.z<=north;
    }
};

struct ForecastSegment {
    V3 origin, direction;
    float start, length;
};

inline std::span<const ForecastSegment> forecastSegments(std::span<const V3> points,std::span<ForecastSegment> segments) {
    std::size_t count=0;
    float start=0.f;
    for (std::size_t i=1;i<points.size() && count<segments.size();++i) {
        auto offset=points[i]-points[i-1u];
        offset.y=0.f;
        const float length=rf::length(offset);
        if (length<.1f) continue;
        segments[count++]={points[i-1u],offset/length,start,length};
        start+=length;
    }
    return segments.first(count);
}

// Clip against the expanded tile bounds, including wide objects intersecting a road along one edge.
inline std::optional<float> forecastArrival(std::span<const ForecastSegment> path,V3 center,V3 half,
                                     float corridor,float minimumLead) {
    for (const auto& segment:path) {
        float first=std::max(0.f,minimumLead-segment.start),last=segment.length;
        if (first>last) continue;
        const auto clip=[&](float delta,float direction,float extent) {
            const float reach=extent+corridor;
            if (std::abs(direction)<1.e-5f) return std::abs(delta)<=reach;
            const float a=(delta-reach)/direction,b=(delta+reach)/direction;
            first=std::max(first,std::min(a,b));
            last=std::min(last,std::max(a,b));
            return first<=last;
        };
        if (clip(center.x-segment.origin.x,segment.direction.x,half.x) &&
            clip(center.z-segment.origin.z,segment.direction.z,half.z)) return segment.start+first;
    }
    return {};
}
} // namespace relay::scene_detail
