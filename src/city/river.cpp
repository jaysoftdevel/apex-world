#include "city_layout.hpp"
#include "city_survey.hpp"
#include "city/layout_math.hpp"
#include "city/spatial_index.hpp"

namespace relay {

void CityLayout::buildRiver() {
    constexpr int stationCount=int(std::size(survey::river));
    std::vector<RiverStation> channel;
    const auto at=[](int i) { return survey::worldPosition(survey::river[std::clamp(i,0,stationCount-1)]); };
    for (int i=0;i<stationCount-1;++i) {
        const auto a=at(i-1),b=at(i),c=at(i+1),d=at(i+2);
        const int steps=int(std::ceil(rf::flatDistance(b,c)/9.f));
        for (int j=0;j<steps;++j) {
            const float t=float(j)/float(steps);
            auto center=city_detail::riverSpline(a,b,c,d,t);
            center.y=waterLevel;
            const float phase=float(i)+t;
            channel.push_back({center,25.2f+2.3f*std::sin(phase*.56f)+1.6f*std::cos(phase*.92f)});
        }
    }
    auto end=at(stationCount-1);
    end.y=waterLevel;
    channel.push_back({end,channel.back().halfWidth});

    // Keep the surveyed channel and bridge crossings. Constrain the new reaches
    // to the end tangents and carry them past both the terrain and map viewport.
    const auto reach=[&](RiverStation base,V3 adjacent,float x,float z,float endSlope) {
        const float span=z-base.position.z;
        const float tangent=(base.position.x-adjacent.x)/(base.position.z-adjacent.z)*span;
        const float farTangent=endSlope*span;
        const int steps=int(std::ceil(std::hypot(span,x-base.position.x)/9.f));
        std::vector<RiverStation> extension;
        extension.reserve(std::size_t(steps));
        for (int i=1;i<=steps;++i) {
            const float t=float(i)/float(steps),square=t*t,cube=square*t;
            const float west=base.position.x*(2*cube-3*square+1.f)+tangent*(cube-2*square+t)+
                x*(3*square-2*cube)+farTangent*(cube-square);
            extension.push_back({{west,waterLevel,rf::mix(base.position.z,z,t)},
                rf::mix(base.halfWidth,29.f,city_detail::smooth(t))});
        }
        return extension;
    };
    auto north=reach(channel.front(),channel[1].position,-2910.f,bounds_.hi.z+760.f,-.29f);
    auto south=reach(channel.back(),channel[channel.size()-2].position,-1420.f,bounds_.lo.z-760.f,.25f);
    river_.reserve(north.size()+channel.size()+south.size());
    river_.insert(river_.end(),north.rbegin(),north.rend());
    river_.insert(river_.end(),channel.begin(),channel.end());
    river_.insert(river_.end(),south.begin(),south.end());
    for (std::size_t i=0;i<river_.size();++i) {
        const auto forward=rf::normalized(river_[std::min(i+1,river_.size()-1)].position-river_[i?i-1:0].position);
        river_[i].bankNormal=rf::cross({0,1,0},forward);
    }
    constexpr float padding=112.f;
    const auto indexReach=[&](RiverReach& reach,unsigned index,V3 a,V3 b) {
        const float west=std::min(a.x,b.x)-padding,east=std::max(a.x,b.x)+padding;
        reach.west=reach.spans.empty()?west:std::min(reach.west,west);
        reach.east=reach.spans.empty()?east:std::max(reach.east,east);
        reach.spans.push_back(index);
    };
    for (unsigned i=0;i+1<river_.size();++i) {
        const auto a=river_[i].position,b=river_[i+1].position;
        index(a,b,padding,[&](Cell& cell) { cell.riverSpans.push_back(i); });
        if (std::max(a.z,b.z)>bounds_.hi.z-padding) indexReach(outerRiver_[0],i,a,b);
        if (std::min(a.z,b.z)<bounds_.lo.z+padding) indexReach(outerRiver_[1],i,a,b);
    }
}

std::span<const unsigned> CityLayout::riverSpans(float x,float z) const {
    if (z>bounds_.hi.z || z<bounds_.lo.z) {
        const auto& reach=outerRiver_[z>bounds_.hi.z?0u:1u];
        if (x>=reach.west && x<=reach.east) return reach.spans;
        return {};
    }
    const int cell=cellIndex(x,z);
    if (cell>=0) return cells_[std::size_t(cell)].riverSpans;
    return {};
}

} // namespace relay
