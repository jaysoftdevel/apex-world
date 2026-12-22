#include "city_layout.hpp"
#include "layout_math.hpp"
#include <algorithm>
#include <cmath>

namespace relay {
namespace {
constexpr float turn=rf::pi*2.f;
constexpr float degree=rf::pi/180.f;
V3 outward(const CityStreet& road,unsigned node) {
    const bool first=road.junctions[0]==node;
    return road.heading(first?0.f:road.length,first);
}

float bearing(V3 v) { return std::atan2(v.z,v.x); }
V3 radial(float angle) { return {std::cos(angle),0.f,std::sin(angle)}; }
}

// The same signed arc drives the racing spline, civilian lane links and GPS.
// Decreasing XZ bearing puts the island on the driver's left in Glassport.
std::vector<V3> CityJunction::circulation(V3 entry,V3 exit,int track) const {
    const float start=bearing(entry-position);
    float sweep=start-bearing(exit-position);
    if (sweep<0.f) sweep+=turn;
    const float lane=circulatingRadius(track);
    const float in=rf::flatDistance(entry,position),out=rf::flatDistance(exit,position);
    const float transition=std::min(.65f,sweep*.48f);
    const auto count=std::max(10u,unsigned(std::ceil((sweep*lane+std::abs(in-lane)+std::abs(out-lane))/.82f)));
    std::vector<V3> points;
    points.reserve(count+1);
    points.push_back(entry);
    for (unsigned i=1;i<count;++i) {
        const float t=float(i)/float(count);
        float angle=t*sweep, radius=lane;
        // A radial tangent at the mouth, easing into a tangential circular run.
        const bool entering=t<.5f;
        const float gap=(entering?t:1.f-t)*sweep;
        if (gap<transition) {
            const float u=gap/transition;
            const float amount=u*u*(2.f-u);
            radius=rf::mix(entering?in:out,lane,u*(2.f-u));
            angle=entering?amount*transition:sweep-amount*transition;
        }
        auto p=position+radial(start-angle)*radius;
        p.y=rf::mix(entry.y,exit.y,t);
        points.push_back(p);
    }
    points.push_back(exit);
    return points;
}

void CityLayout::planIntersections() {
    // Keep driveways, ramp feet, water crossings and commissioned curves fixed.
    // Small rotations are absorbed by the street's quintic Hermite alignment.
    std::vector<bool> fixed(streets_.size());
    for (const auto& g:garages_) fixed[g.approach.street]=true;
    for (const auto& f:fuelSites_) if (!f.name.empty()) fixed[f.approach.street]=true;
    for (const auto& d:destinationSites()) if (d.approach.street<fixed.size()) fixed[d.approach.street]=true;
    // A race grid needs an uninterrupted straight for its two columns of cars.
    for (unsigned index=0;index<venueCount;++index) {
        const auto course=route(Venue(index));
        if (course.size()<2) continue;
        const auto& road=streetBetween(course[0],course[1]);
        fixed[std::size_t(&road-streets_.data())]=true;
    }
    // Move the junction itself first. Approaches inherit straight parcel
    // boundaries instead of getting an S bend just before the stop line.
    const auto anchor=[&](unsigned s) {
        const auto& r=streets_[s];
        return fixed[s] || r.curved() || r.travelDirection() || r.airportAccess || r.dividedParkway() ||
            r.circuit!=CircuitSection::None || r.kind==StreetKind::Bridge || r.kind==StreetKind::Drag;
    };
    const auto otherEnd=[&](unsigned road,unsigned end) {
        const auto& e=streets_[road].junctions;
        return e[e[0]==end?1:0];
    };
    const auto flat=[](V3 p){return rf::normalized(V3{p.x,0.f,p.z});};
    const auto clear=[&](const CityStreet& trial,const CityStreet& old) {
        const float edge=trial.halfWidth+trial.sidewalk;
        for (float station=0.f;station<trial.length;station+=4.f) {
            const auto p=trial.at(station);
            const auto previous=old.at(old.length*(station/trial.length));
            if (waterDistance(p.x,p.z)<std::min(edge+1.f,waterDistance(previous.x,previous.z))-.06f ||
                highway_.reserves(p,edge+1.6f) || occupiesService(p,edge+.8f) ||
                (old.plannedNeighborhood && insideBeltway(p)==old.outskirts)) return false;
            const auto cell=cellIndex(p.x,p.z);
            if (cell<0) return false;
            for (auto index:cells_[std::size_t(cell)].roads) {
                const auto& nearby=streets_[index];
                if (&nearby==&old) continue;
                const auto shares=[&](unsigned n) {
                    return nearby.junctions[0]==n || nearby.junctions[1]==n;
                };
                if ((shares(old.junctions[0]) && station<42.f) ||
                    (shares(old.junctions[1]) && trial.length-station<42.f)) continue;
                const auto distance=[&](V3 point) {
                    return rf::flatDistance(point,nearby.at(std::clamp(nearby.project(point).along,0.f,nearby.length)));
                };
                const float preserve=edge+nearby.halfWidth+nearby.sidewalk+1.7f;
                if (const float gap=distance(p);gap<preserve && gap+.08f<distance(previous)) return false;
            }
        }
        return true;
    };
    struct Drain { float fraction,offset; };
    std::vector<Drain> drains(pools_.size());
    for (const auto& r:streets_) for (auto j=r.poolBegin;j<r.poolEnd;++j) {
        const auto p=r.project(pools_[j].position);
        drains[j]={p.along/r.length,p.offset};
    }
    std::vector<bool> changed(streets_.size());
    for (unsigned id=0;id<junctions_.size();++id) {
        auto& node=junctions_[id];
        if (node.motorwayFork || node.streets.size()<3u || node.streets.size()>5u ||
            !insideBeltway(node.position) || std::ranges::any_of(node.streets,anchor)) continue;
        const auto cost=[&](V3 p) {
            const float distance=rf::flatDistance(p,node.position);
            float score=distance*distance*.007f;
            for (const auto i:node.streets) {
                const auto& far=junctions_[otherEnd(i,id)];
                const auto v=flat(far.position-p);
                const float length=rf::flatDistance(p,far.position);
                if (length<node.radius+far.radius+28.f || std::abs(p.y-far.position.y)>length*.083f)
                    return 1.e8f;
                for (const auto j:node.streets) if (j>i) {
                    const auto w=flat(junctions_[otherEnd(j,id)].position-p);
                    const float dot=rf::dot(v,w);
                    // Promote opposite approaches and orthogonal corners.
                    const float error=std::min(std::abs(dot),1.f+dot);
                    const float acute=std::max(0.f,dot-.39f);
                    score+=error*error*31.f+acute*acute*710.f;
                }
                for (const auto j:far.streets) if (j!=i) {
                    const auto w=outward(streets_[j],otherEnd(i,id));
                    const float before=rf::dot(w,flat(node.position-far.position));
                    if (rf::dot(w,v*-1.f)>std::max(.491f,before+.00001f)) return 1.e8f;
                }
            }
            return score;
        };
        auto best=node.position;
        float score=cost(best);
        if (score<2.f || score>=1.e8f) continue;
        const float initial=score;
        for (const float radius:{3.5f,7.f,11.f,15.f}) for (unsigned b=0;b<16;++b) {
            auto candidate=node.position+radial(float(b)*turn/16.f)*radius;
            candidate.y=city_detail::terrainProfile(candidate.x,candidate.z);
            const float test=cost(candidate);
            if (test+.15f>=score || landUse(candidate)!=landUse(node.position)) continue;
            best=candidate;
            score=test;
        }
        if (score>initial*.84f) continue;
        std::vector<CityStreet> tracks;
        for (const auto i:node.streets) {
            auto r=streets_[i];
            const auto start=r.junctions[0]==id?best:junctions_[r.junctions[0]].position;
            const auto end=r.junctions[1]==id?best:junctions_[r.junctions[1]].position;
            r.length=r.chord=rf::flatDistance(start,end);
            r.start=start;
            r.direction=(end-start)/r.length;
            r.side={-r.direction.z,0.f,r.direction.x};
            if (!clear(r,streets_[i])) break;
            tracks.push_back(std::move(r));
        }
        if (tracks.size()!=node.streets.size()) continue;
        node.position=best;
        for (std::size_t k=0;k<tracks.size();++k) {
            auto index=node.streets[k];
            streets_[index]=std::move(tracks[k]);
            changed[index]=true;
        }
    }
    const auto rebuildIndex=[&] {
        for (auto& cell:cells_) { cell.roads.clear(); cell.junctions.clear(); }
        for (unsigned id=0;id<junctions_.size();++id) indexJunction(id);
        for (unsigned i=0;i<streets_.size();++i) indexStreet(i);
    };
    rebuildIndex();
    std::vector<bool> adjustable(streets_.size());
    for (unsigned i=0;i<streets_.size();++i) adjustable[i]=!anchor(i);
    for (unsigned id=0;id<junctions_.size();++id) {
        auto& node=junctions_[id];
        if (node.streets.size()<3u || node.motorwayFork) continue;
        if (std::ranges::any_of(node.streets,[&](unsigned s){return streets_[s].circleRadius>0.f;})) continue;
        struct Arm { unsigned road; float angle,original,freedom; };
        std::vector<Arm> arms;
        for (auto s:node.streets) {
            const auto& r=streets_[s];
            const float a=bearing(outward(r,id));
            const bool movable=adjustable[s] && r.chord>62.f && r.chord<390.f;
            const float cap=std::min(19.f*degree,34.f/r.chord);
            arms.push_back({s,a,a,movable?cap:0.f});
        }
        std::ranges::sort(arms,{},&Arm::angle);
        const auto gap=[&](std::size_t k) {
            return arms[(k+1)%arms.size()].angle-arms[k].angle+(k+1==arms.size()?turn:0.f);
        };
        const auto compliant=[&] {
            for (std::size_t k=0;k<arms.size();++k) if (gap(k)<60.f*degree-.00001f) return false;
            return true;
        };
        if (compliant()) continue;
        for (unsigned pass=0;pass<14 && arms.size()<=6u;++pass) {
            for (std::size_t k=0;k<arms.size();++k) {
                auto& left=arms[k];
                auto& right=arms[(k+1)%arms.size()];
                const float need=(arms.size()==6u?60.f:63.f)*degree-gap(k);
                if (need<=0.f) continue;
                const float a=left.angle-left.original+left.freedom;
                const float b=right.original+right.freedom-right.angle;
                const float adjust=std::clamp(need*.5f,std::max(0.f,std::min(a,need-b)),std::max(a,0.f));
                left.angle-=adjust;
                right.angle+=std::clamp(need-adjust,0.f,std::max(b,0.f));
            }
        }
        for (auto& arm:arms) if (std::abs(arm.angle-arm.original)>.00001f) {
            const auto& r=streets_[arm.road];
            auto trial=r;
            const bool first=r.junctions[0]==id;
            const auto tangent=radial(arm.angle);
            trial.align(first?tangent:r.heading(0.f,true),first?r.heading(r.length,true):tangent*-1.f);
            if (trial.length<=trial.chord || trial.bow>9.f || !clear(trial,r)) arm.angle=arm.original;
        }
        bool improved=true;
        for (std::size_t k=0;k<arms.size();++k) {
            const auto original=arms[(k+1)%arms.size()].original-arms[k].original+(k+1==arms.size()?turn:0.f);
            if (gap(k)<std::min(60.f*degree,original)-.0001f) improved=false;
        }
        if (!improved) continue;
        // Retain a constrained junction's original connections where the
        // terrain or an active driveway precludes realignment.
        for (const auto& arm:arms) {
            if (std::abs(arm.original-arm.angle)<.00001f) continue;
            auto& current=streets_[arm.road];
            auto trial=current;
            const bool first=current.junctions[0]==id;
            const auto tangent=radial(arm.angle);
            trial.align(first?tangent:current.heading(0.f,true),
                        first?current.heading(current.length,true):tangent*-1.f);
            current=std::move(trial);
            changed[arm.road]=true;
        }
    }
    rebuildIndex();

    // Drainage follows the new centreline. Retain the original bank and
    // relative station even when both ends of a road have been moved.
    for (unsigned i=0;i<streets_.size();++i) if (changed[i]) {
        const auto& r=streets_[i];
        for (auto j=r.poolBegin;j<r.poolEnd;++j) {
            auto& pool=pools_[j];
            const float offset=drains[j].offset;
            const float along=std::clamp(drains[j].fraction*r.length,11.f,r.length-11.f);
            pool.position=r.at(along,offset);
            pool.position.y=streetElevation(r,along,offset)+.008f;
            pool.forward=rf::normalized(r.tangent(along));
            pool.side=r.lateral(along);
        }
    }

    // Circles are for independent converging routes. A normal crossroads or
    // a T on a through avenue retains the direct path and a signal or yield.
    struct Site { unsigned id; float score; bool dual; };
    std::vector<Site> sites;
    for (unsigned id=0;id<junctions_.size();++id) {
        const auto& node=junctions_[id];
        const auto arms=node.streets.size();
        if (arms<3 || arms>5 || node.motorwayFork || landUse(node.position)!=LandUse::City ||
            waterDistance(node.position.x,node.position.z)<23.f || highway_.reserves(node.position,25.f) ||
            occupiesService(node.position,22.f)) continue;
        unsigned broad=0,opposing=0;
        float closest=-1.f;
        bool eligible=true;
        for (auto index:node.streets) {
            const auto& road=streets_[index];
            const auto& next=junctions_[otherEnd(index,id)];
            if (road.length<next.radius+66.f || road.travelDirection() || road.airportAccess ||
                road.dividedParkway() || road.circuit!=CircuitSection::None || road.kind==StreetKind::Drag ||
                road.kind==StreetKind::Bridge || fixed[index] || std::abs(road.direction.y)>.044f)
                eligible=false;
            broad+=road.lanesPerDirection()>1u;
            for (auto j:node.streets) if (index<j) {
                const float dot=rf::dot(outward(road,id),outward(streets_[j],id));
                opposing+=dot<-.94f;
                closest=std::max(closest,dot);
            }
        }
        if (!eligible || closest>.64f || broad>=4 || (arms==3 && opposing) ||
            (arms==4 && (opposing>=2 || closest<.38f)) || (arms<5 && !broad && closest<.32f)) continue;
        sites.push_back({id,float(arms)+float(broad)*.28f+closest,broad>=2});
    }
    std::stable_sort(sites.begin(),sites.end(),[](auto a,auto b){return a.score>b.score;});
    for (const auto& site:sites) {
        auto& node=junctions_[site.id];
        const auto p=node.position;
        if (std::ranges::any_of(roundabouts_,[&](const auto& r){return rf::flatDistance(p,r.first)<265.f;})) continue;
        const float radius=std::max(node.radius,site.dual?15.6f:11.2f);
        const float island=std::clamp(radius-(site.dual?9.38f:7.55f),3.35f,7.85f);
        const auto& cell=cells_[std::size_t(cellIndex(p.x,p.z))];
        if (std::ranges::any_of(cell.roads,[&](unsigned i) {
            const auto& r=streets_[i];
            if (r.junctions[0]==site.id || r.junctions[1]==site.id) return false;
            const auto q=r.at(std::clamp(r.project(p).along,0.f,r.length));
            return rf::flatDistance(q,p)<radius+node.sidewalk+r.halfWidth+r.sidewalk+1.5f;
        })) continue;
        node.radius=radius;
        node.islandRadius=island;
        roundabouts_.emplace_back(node.position,island);
    }
}
} // namespace relay
