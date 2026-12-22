#include "districts.hpp"
#include "city_layout.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace relay {
float DistrictBorder::xAt(float z) const {
    if (z==a.z) return a.x;
    if (z==b.z) return b.x;
    return rf::mix(a.x,b.x,(z-a.z)/(b.z-a.z));
}

namespace {
using Source=DistrictSource;
struct Route {
    Source source;
    unsigned road,left,right;
    V3 first{},last{};
};
constexpr Route routes[]{
#include "district_routes.inc"
};

// A centimetre grid also collapses coincident latitudes rounded differently on two roads.
V3 flat(V3 p) { return {std::round(p.x*100.f)*.01f,0,std::round(p.z*100.f)*.01f}; }
float alongSegment(V3 p,V3 a,V3 b) {
    const auto d=b-a;
    return rf::clamp(rf::dot(p-a,d)/std::max(.000001f,rf::dot(d,d)));
}
float separation(V3 p,V3 a,V3 b) {
    const auto v=p-rf::mix(a,b,alongSegment(p,a,b));
    return rf::dot(v,v);
}

// Interchange cuts are survey coordinates. Snap sub-centimetre rounding at shared
// street nodes to the very same vertex used by the adjacent whole street.
V3 snap(const CityLayout& city,V3 p) {
    for (const auto& j:city.junctions())
        if (std::abs(p.x-j.position.x)<.01f && std::abs(p.z-j.position.z)<.01f)
            return flat(j.position);
    return flat(p);
}

std::size_t sectionSegment(const HighwaySection& road,V3 p) {
    float best=std::numeric_limits<float>::max();
    std::size_t index=0;
    for (std::size_t i=1;i<road.stations.size();++i) {
        const auto d=separation(p,flat(road.stations[i-1].center),flat(road.stations[i].center));
        if (d<best) { best=d; index=i-1; }
    }
    return index;
}

std::vector<V3> trace(const CityLayout& city,const Route& route) {
    auto a=snap(city,route.first),b=snap(city,route.last);
    std::vector<V3> path;
    if (route.source==Source::Street) {
        const auto& road=city.streets().at(route.road);
        const bool whole=rf::flatDistance(a,b)<.01f;
        if (whole) {
            a=flat(city.junctions()[road.junctions[0]].position);
            b=flat(city.junctions()[road.junctions[1]].position);
        }
        path.push_back(a);
        if (road.curved()) {
            const float first=whole?0.f:road.project(a).along;
            const float last=whole?road.length:road.project(b).along;
            const auto steps=unsigned(std::ceil(road.length/5.f));
            for (unsigned i=1;i<steps;++i) {
                const float t=road.length*(float(i)/float(steps));
                if (t>first && t<last) path.push_back(flat(road.at(t)));
            }
        }
    } else {
        path.push_back(a);
        if (route.source==Source::Motorway) {
            const auto& road=city.highway().sections().at(route.road);
            const auto first=sectionSegment(road,a),last=sectionSegment(road,b);
            for (auto k=first+1;k<=last;++k) path.push_back(flat(road.stations[k].center));
        }
    }
    path.push_back(b);
    return path;
}

// Keep shared junctions exact. A chord can deviate by at most 35 cm from the
// surveyed centreline, including in the tightest parts of the motorway ring.
void simplify(std::vector<DistrictBorder>& edges,const Route& route,std::span<const V3> path) {
    V3 a=path.front(),b=path.back();
    float error=.35f*.35f;
    std::size_t split=0;
    for (std::size_t i=1;i+1<path.size();++i) {
        const auto d=separation(path[i],a,b);
        if (d>error) { error=d; split=i; }
    }
    if (split) {
        simplify(edges,route,path.first(split+1));
        simplify(edges,route,path.subspan(split));
        return;
    }
    auto left=route.left,right=route.right;
    if (a.z>b.z) { std::swap(a,b); std::swap(left,right); }
    edges.push_back({a,b,left,right,route.source,route.road});
}

struct Row {
    float top;
    std::vector<unsigned> crossings;
};
struct Atlas {
    std::vector<DistrictBorder> edges;
    std::vector<DistrictStrip> strips;
    std::vector<Row> rows;

    explicit Atlas(const CityLayout& city) {
        const auto& bounds=city.bounds();
        for (const auto& route:routes) simplify(edges,route,trace(city,route));
        std::vector<float> levels{bounds.lo.z,bounds.hi.z};
        for (const auto& edge:edges) {
            levels.push_back(edge.a.z);
            levels.push_back(edge.b.z);
        }
        std::ranges::sort(levels);
        levels.erase(std::unique(levels.begin(),levels.end()),levels.end());

        // Sweep across the network once. Reuse an existing trapezoid until
        // either side changes. A bend elsewhere in town costs no local quads.
        const auto end=unsigned(edges.size());
        std::vector<unsigned> previous(end+1,end+1),slot(end+1);
        for (std::size_t i=1;i<levels.size();++i) {
            const float low=levels[i-1],high=levels[i];
            auto& row=rows.emplace_back(Row{high,{}});
            for (unsigned j=0;j<end;++j)
                if (edges[j].a.z<=low && edges[j].b.z>=high) row.crossings.push_back(j);
            const auto mid=[&](unsigned j) { return edges[j].xAt(low)+edges[j].xAt(high); };
            std::ranges::sort(row.crossings,[&](unsigned l,unsigned r) { return mid(l)<mid(r); });
            if (row.crossings.empty()) throw std::logic_error("District survey has an empty latitude");
            unsigned left=end,id=edges[row.crossings.front()].left;
            for (std::size_t j=0;j<=row.crossings.size();++j) {
                const unsigned right=j<row.crossings.size()?row.crossings[j]:end;
                if (right!=end && edges[right].left!=id)
                    throw std::logic_error("Inconsistent Glassport road boundary");
                const auto lo=[&](float z) { return V3{left==end?bounds.lo.x:edges[left].xAt(z),0,z}; };
                const auto hi=[&](float z) { return V3{right==end?bounds.hi.x:edges[right].xAt(z),0,z}; };
                if (previous[left]==right && !strips.empty() &&
                    strips[slot[left]].points[2].z==low && strips[slot[left]].district==id) {
                    auto& points=strips[slot[left]].points;
                    points[2]=hi(high);
                    points[3]=lo(high);
                } else {
                    slot[left]=unsigned(strips.size());
                    previous[left]=right;
                    strips.push_back({{lo(low),hi(low),hi(high),lo(high)},id});
                }
                if (right==end) break;
                id=edges[right].right;
                left=right;
            }
        }
    }
};
const Atlas& atlas() {
    static const Atlas data(cityLayout());
    return data;
}
} // namespace

std::span<const DistrictBorder> districtBorders() { return atlas().edges; }
std::span<const DistrictStrip> districtStrips() { return atlas().strips; }

unsigned districtAt(V3 p) {
    const auto& data=atlas();
    const auto& bounds=cityLayout().bounds();
    const float z=std::clamp(p.z,bounds.lo.z,bounds.hi.z);
    const auto row=std::lower_bound(data.rows.begin(),data.rows.end(),z,
        [](const Row& r,float value){ return r.top<value; });
    for (const auto k:row->crossings)
        if (p.x<data.edges[k].xAt(z)) return data.edges[k].left;
    return data.edges[row->crossings.back()].right;
}

bool nearDistrict(V3 p,unsigned id,float margin) {
    for (const auto& e:districtBorders()) {
        if (p.z<e.a.z-margin || p.z>e.b.z+margin || (id!=e.left && id!=e.right)) continue;
        if (separation({p.x,0,p.z},e.a,e.b)<margin*margin) return true;
    }
    return false;
}
} // namespace relay
