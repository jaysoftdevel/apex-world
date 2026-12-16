#include "railway.hpp"
#include "city_layout.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace relay {
namespace {
constexpr V3 up{0,1,0};
constexpr float stepLength=6.f;

struct Anchor {
    V3 point;
    float trim;
    std::optional<RailStop> station{};
};

std::vector<Anchor> alignment() {
    std::vector<Anchor> plan;
    plan.reserve(36u);
    const auto bend=[&](float x,float z,float trim=134.f) { plan.push_back({{x,0,z},trim}); };
    const auto station=[&](V3 center,V3 axis,RailStop id) {
        axis=rf::normalized(axis);
        plan.push_back({center-axis*124.f,60.f});
        plan.push_back({center,0.f,id});
        plan.push_back({center+axis*124.f,60.f});
    };
    station({-211,0,600},{.91f,0,.41f},RailStop::Central);
    bend(130,835);
    station({289,0,1481},{.67f,0,.74f},RailStop::North);
    bend(938,1970,172.f);
    bend(1705,2432,176.f);
    bend(2180,2580,155.f);
    station(airport::toWorld({2518,0,2157}),airport::worldDirection({1,0,0}),RailStop::Airport);
    bend(3006,2216,174.f);
    bend(3016,1802,193.f);
    bend(2680,1380,151.f);
    bend(1913,1087,141.f);
    station({1452,0,689},{-.55f,0,-.83f},RailStop::East);
    bend(1300,-164,171.f);
    bend(1140,-620,143.f);
    bend(770,-1084,135.f);
    station({329,0,-1276},{-1,0,-.13f},RailStop::South);
    bend(-547,-1354,176.f);
    bend(-1117,-1022,158.f);
    station({-1314,0,-276},{-.06f,0,1},RailStop::West);
    bend(-1284,382,183.f);
    bend(-892,619,155.f);
    bend(-537,548,123.f);
    // Keep chainage zero at the centre of Central Station.
    std::rotate(plan.begin(),plan.begin()+1,plan.end());
    return plan;
}

void findEntrance(const CityLayout& city,RailStation& station,const RailPoint& platform,bool airportStop) {
    float best=std::numeric_limits<float>::max();
    for (float longitudinal:{0.f,22.f,-22.f,43.f,-43.f,64.f,-64.f}) {
        for (float side:{-1.f,1.f}) for (float radius:{14.f,22.f,32.f,46.f}) {
            auto candidate=platform.center+platform.forward*longitudinal+platform.right*(side*radius);
            if (!airportStop && !city.insideBeltway(candidate)) continue;
            if (city.roadClearance(candidate)<7.8f || city.waterDistance(candidate.x,candidate.z)<9.f ||
                city.occupiesService(candidate,7.f)) continue;
            const auto road=city.nearestRoad(candidate,true);
            const auto& street=city.streets()[road.street];
            if (street.rampDirection || street.airportExpress) continue;
            const auto approach=city.roadPosition(road);
            const float distance=rf::flatDistance(approach,candidate);
            if (distance>92.f || !airport::vehicleAccess(approach,false)) continue;
            bool clear=true;
            for (float t:{.25f,.50f,.75f}) {
                const auto point=rf::mix(candidate,approach,t);
                clear&=city.waterDistance(point.x,point.z)>3.f;
            }
            if (!clear) continue;
            const float score=distance+radius*.53f+std::abs(longitudinal)*.25f;
            if (score>=best) continue;
            best=score;
            candidate.y=city.elevation(candidate.x,candidate.z);
            station.entrance=candidate;
            station.approach=approach;
        }
    }
    if (!std::isfinite(best) || best==std::numeric_limits<float>::max())
        throw std::logic_error(std::string(station.name)+" is missing a public street entrance");
}

double wrap(double value,double period) {
    const double cycle=std::fmod(value,period);
    return cycle<0.?cycle+period:cycle;
}

unsigned stopAt(unsigned index,bool reverse) {
    const unsigned stop=index%railStopCount;
    return reverse?(railStopCount-stop)%railStopCount:stop;
}

double travelFraction(double time,double duration) {
    const double ramp=std::min(16.,duration*.24);
    const double constant=2.*ramp*(duration-ramp);
    if (time<ramp) return time*time/constant;
    const double remaining=std::max(0.,duration-time);
    if (remaining<ramp) return 1.-remaining*remaining/constant;
    return (time-.5*ramp)/(duration-ramp);
}
}

int Railway::cell(float coordinate) { return int(std::floor(coordinate/80.f)); }

void Railway::build(const CityLayout& city) {
    const auto plan=alignment();
    std::vector<V3> flat;
    std::array<std::size_t,railStopCount> stopIndex{};
    const auto push=[&](V3 position) {
        if (flat.empty() || rf::flatDistance(flat.back(),position)>.003f) flat.push_back(position);
    };
    const auto straight=[&](V3 to) {
        const auto from=flat.back();
        const unsigned steps=std::max(1u,unsigned(std::ceil(rf::flatDistance(from,to)/stepLength)));
        for (unsigned i=1;i<=steps;++i) push(rf::mix(from,to,float(i)/float(steps)));
    };
    push(plan.front().point);
    for (std::size_t i=1;i<plan.size();++i) {
        const auto& control=plan[i];
        if (control.station) {
            straight(control.point);
            stopIndex[unsigned(*control.station)]=flat.size()-1u;
            continue;
        }
        const auto prev=plan[i-1u].point,next=plan[(i+1u)%plan.size()].point;
        const float trim=std::min({control.trim,rf::flatDistance(prev,control.point)*.44f,
            rf::flatDistance(next,control.point)*.44f});
        const auto begin=control.point+rf::normalized(prev-control.point)*trim;
        const auto end=control.point+rf::normalized(next-control.point)*trim;
        straight(begin);
        const unsigned steps=std::max(3u,unsigned(std::ceil(trim*2.f/stepLength)));
        for (unsigned part=1;part<=steps;++part) {
            const float fraction=float(part)/float(steps);
            push(rf::mix(rf::mix(begin,control.point,fraction),rf::mix(control.point,end,fraction),fraction));
        }
    }
    straight(flat.front());
    const std::size_t count=flat.size()-1u;
    points_.reserve(count+1u);
    bounds_.lo=bounds_.hi=flat.front();
    float distance=0.f;
    for (std::size_t i=0;i<count;++i) {
        const auto prev=flat[(i+count-1u)%count],next=flat[i+1u];
        const auto forward=rf::normalized(rf::normalized(flat[i]-prev)+rf::normalized(next-flat[i]));
        auto center=flat[i];
        if (i) distance+=rf::flatDistance(prev,center);
        const auto right=rf::cross(up,forward);
        for (float across:{-8.f,-4.f,0.f,4.f,8.f}) {
            auto probe=flat[i]+right*across;
            center.y=std::max(center.y,city.elevation(probe.x,probe.z)+10.8f);
            probe.y=450.f;
            if (const auto deck=city.highway().contact(probe))
                center.y=std::max(center.y,deck->height+11.8f);
        }
        points_.push_back({center,forward,right,distance});
        bounds_.lo.x=std::min(bounds_.lo.x,center.x);
        bounds_.lo.z=std::min(bounds_.lo.z,center.z);
        bounds_.hi.x=std::max(bounds_.hi.x,center.x);
        bounds_.hi.z=std::max(bounds_.hi.z,center.z);
    }
    length_=distance+rf::flatDistance(flat[count-1u],flat.front());
    constexpr std::array names{"Glassport Central","Northfields Station","Glassport Airport Station",
        "Eastbank Station","Southgate Station","Westbank Station"};
    for (unsigned i=0;i<railStopCount;++i) {
        auto& station=stations_[i];
        const auto& stop=points_[stopIndex[i]];
        station.name=names[i];
        station.distance=stop.distance;
        station.center=stop.center;
        station.forward=stop.forward;
        findEntrance(city,station,stop,i==unsigned(RailStop::Airport));
    }
    const auto platform=[&](const RailPoint& p,const RailStation& station) {
        return std::abs(std::remainder(p.distance-station.distance,length_))<platformHalfLength+9.f;
    };
    const auto grade=[&] {
        for (const int direction:{1,-1}) for (std::size_t i=0;i<count*2u;++i) {
            const std::size_t first=direction>0?i%count:count-1u-i%count;
            const std::size_t last=(first+count+direction)%count;
            auto& target=points_[last].center;
            const auto source=points_[first].center;
            target.y=std::max(target.y,source.y-maximumGrade*rf::flatDistance(target,source));
        }
    };
    for (unsigned pass=0;pass<3u;++pass) {
        grade();
        for (const auto& station:stations_) {
            float high=0.f;
            for (const auto& p:points_)
                if (platform(p,station)) high=std::max(high,p.center.y);
            for (auto& p:points_)
                if (platform(p,station)) p.center.y=high;
        }
    }
    grade();
    for (std::size_t i=0;i<count;++i) {
        const auto prev=points_[(i+count-1u)%count].center,next=points_[(i+1u)%count].center;
        points_[i].forward=rf::normalized(next-prev);
        points_[i].right=rf::normalized(rf::cross(up,points_[i].forward));
    }
    auto seam=points_.front();
    seam.distance=length_;
    points_.push_back(seam);
    for (auto& station:stations_) station.center=at(station.distance).center;

    constexpr float mapStep=34.f;
    const auto mapCount=unsigned(std::ceil(length_/mapStep));
    for (unsigned i=0;i<=mapCount;++i) mapLine_.push_back(at(length_*float(i)/float(mapCount)).center);
    for (unsigned i=0;i<count;++i) {
        const auto a=points_[i].center,b=points_[i+1u].center;
        for (int x=cell(std::min(a.x,b.x));x<=cell(std::max(a.x,b.x));++x)
            for (int z=cell(std::min(a.z,b.z));z<=cell(std::max(a.z,b.z));++z)
                footprint_[{x,z}].push_back(i);
    }

    double minimumPeriod=dwell*railStopCount;
    for (unsigned stop=0;stop<railStopCount;++stop) {
        const double finish=stop+1u<railStopCount?stations_[stop+1u].distance:length_;
        runTime_[stop]=(finish-stations_[stop].distance)/19.+16.;
        minimumPeriod+=runTime_[stop];
    }
    trainsPerTrack_=unsigned(std::ceil(minimumPeriod/headway));
    if (2u*trainsPerTrack_>maximumTrains) throw std::logic_error("Metro timetable has too many simultaneous trains");
    period_=double(trainsPerTrack_)*headway;
    const double moving=period_-dwell*railStopCount;
    for (auto& duration:runTime_) duration*=moving/(minimumPeriod-dwell*railStopCount);
    for (unsigned index=1;index<railStopCount;++index) {
        arrivalTime_[0][index]=arrivalTime_[0][index-1u]+dwell+runTime_[index-1u];
        arrivalTime_[1][index]=arrivalTime_[1][index-1u]+dwell+runTime_[railStopCount-index];
    }
}

const RailStation* Railway::findStation(std::string_view name) const {
    const auto stop=std::ranges::find(stations_,name,&RailStation::name);
    return stop==stations_.end()?nullptr:&*stop;
}

RailPoint Railway::at(float distance) const {
    const float wrapped=float(wrap(distance,length_));
    const float local=wrapped<length_?wrapped:0.f;
    const auto next=std::upper_bound(points_.begin(),points_.end(),local,
        [](float value,const RailPoint& p) { return value<p.distance; });
    const auto& prev=*(next-1);
    const auto t=(local-prev.distance)/(next->distance-prev.distance);
    const auto forward=rf::normalized(rf::mix(prev.forward,next->forward,t));
    return {rf::mix(prev.center,next->center,t),forward,rf::normalized(rf::cross(up,forward)),local};
}

V3 Railway::trackPoint(float distance,bool reverse) const {
    const auto p=at(distance);
    return p.center+p.right*(reverse?trackOffset:-trackOffset);
}

bool Railway::reserves(V3 p,float radius) const {
    if (footprint_.empty()) return false;
    for (const auto& station:stations_) {
        const auto offset=p-station.center;
        if (std::abs(offset.x)>118.f+radius || std::abs(offset.z)>118.f+radius) continue;
        if (rf::flatDistance(p,station.entrance)<9.f+radius) return true;
        if (std::abs(rf::dot(offset,rf::cross(up,station.forward)))<11.f+radius &&
            std::abs(rf::dot(offset,station.forward))<platformHalfLength+radius) return true;
        const V3 access=station.approach-station.entrance;
        const V3 axis{access.x,0.f,access.z};
        const float fraction=rf::clamp(rf::dot(p-station.entrance,axis)/rf::dot(axis,axis));
        if (rf::flatDistance(p,station.entrance+axis*fraction)<2.1f+radius) return true;
    }
    const float range=deckHalfWidth+1.5f+radius;
    if (p.x<bounds_.lo.x-range || p.x>bounds_.hi.x+range || p.z<bounds_.lo.z-range || p.z>bounds_.hi.z+range)
        return false;
    for (int x=cell(p.x-range);x<=cell(p.x+range);++x)
        for (int z=cell(p.z-range);z<=cell(p.z+range);++z) {
            const auto found=footprint_.find({x,z});
            if (found==footprint_.end()) continue;
            for (const unsigned index:found->second) {
                const auto a=points_[index].center,b=points_[index+1u].center;
                const V3 axis{b.x-a.x,0.f,b.z-a.z},delta{p.x-a.x,0.f,p.z-a.z};
                const float along=rf::clamp(rf::dot(delta,axis)/rf::dot(axis,axis));
                if (rf::flatDistance(p,a+axis*along)<range) return true;
            }
        }
    return false;
}

Railway::Service Railway::service(double seconds) const {
    Service answer;
    for (unsigned direction=0;direction<2u;++direction) {
        const bool reverse=direction!=0u;
        const auto& times=arrivalTime_[direction];
        for (unsigned index=0;index<trainsPerTrack_;++index) {
            const double time=wrap(seconds+headway*(double(index)+double(direction)*.5),period_);
            const unsigned run=unsigned(std::upper_bound(times.begin(),times.end(),time)-times.begin()-1);
            const auto here=stopAt(run,reverse),there=stopAt(run+1u,reverse);
            const float from=reverse && !here?length_:stations_[here].distance;
            const float to=!reverse && !there?length_:stations_[there].distance;
            const double moved=std::max(0.,time-times[run]-dwell);
            const double duration=runTime_[reverse?there:here];
            const float fraction=float(travelFraction(moved,duration));
            answer.units[answer.count++]={direction*trainsPerTrack_+index,rf::mix(from,to,fraction),reverse};
        }
    }
    return answer;
}

double Railway::untilDeparture(RailStop station,bool reverse,double seconds) const {
    const unsigned order=stopAt(unsigned(station),reverse);
    return wrap(arrivalTime_[unsigned(reverse)][order]+dwell-seconds-(reverse?.5*headway:0.),headway);
}
}
