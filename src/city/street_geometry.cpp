#include "city_layout.hpp"
#include "layout_math.hpp"

#include <algorithm>

namespace relay {

using namespace city_detail;

std::array<float,3> CityStreet::curve(float distance) const {
    if (approachSlope!=0.f || departureSlope!=0.f) {
        if (distance<=0.f) return {distance*approachSlope,approachSlope,0.f};
        if (distance>=chord) return {(distance-chord)*departureSlope,departureSlope,0.f};
        // A quintic Hermite curve holds the adjoining tangents with zero
        // lateral curvature where each alignment meets the next road.
        const float t=distance/chord,t2=t*t,t3=t2*t,t4=t3*t,t5=t4*t;
        const float a=approachSlope,b=departureSlope;
        return {chord*(a*(t-6.f*t3+8.f*t4-3.f*t5)+b*(-4.f*t3+7.f*t4-3.f*t5)),
            a*(1.f-18.f*t2+32.f*t3-15.f*t4)+b*(-12.f*t2+28.f*t3-15.f*t4),
            (a*(-36.f*t+96.f*t2-60.f*t3)+b*(-24.f*t+84.f*t2-60.f*t3))/chord};
    }
    if (distance<=curveStart || distance>=curveStart+curveSpan) return {};
    const float t=(distance-curveStart)/curveSpan, u=t*(1.f-t), d=1.f-2.f*t;
    const float p=64.f*u*u*u, first=192.f*u*u*d, second=384.f*u*(d*d-u);
    const float lateral=bow+meander*(t-.5f)*6.4f, slope=meander*6.4f;
    return {p*lateral,(first*lateral+p*slope)/curveSpan,(second*lateral+2.f*first*slope)/(curveSpan*curveSpan)};
}

void CityStreet::bend(float startTrim,float endTrim,float sweep,float sBend) {
    curveStations.clear();
    length=chord;
    curveStart=startTrim;
    curveSpan=chord-startTrim-endTrim;
    bow=sweep;
    meander=sBend;
    approachSlope=departureSlope=0.f;
    if (curveSpan<44.f || std::max(std::abs(bow),std::abs(meander))<1.f) return;
    sampleCurve();
}

void CityStreet::align(V3 from,V3 to) {
    approachSlope=rf::dot(from,side)/std::max(.08f,rf::dot(from,V3{direction.x,0.f,direction.z}));
    departureSlope=rf::dot(to,side)/std::max(.08f,rf::dot(to,V3{direction.x,0.f,direction.z}));
    meander=0.f;
    sampleCurve();
    bow=0.f;
    for (unsigned i=1;i<=16u;++i)
        bow=std::max(bow,std::abs(curve(chord*float(i)/16.f)[0]));
}

void CityStreet::sampleCurve() {
    curveStations.clear();
    const auto count=unsigned(std::ceil(chord/2.f));
    curveStations.reserve(count+1);
    curveStations.push_back(0.f);
    const float step=chord/float(count);
    float previous=0.f;
    double total=0.;
    for (unsigned i=1;i<=count;++i) {
        const float next=curve(float(i)*step)[0];
        total+=std::hypot(double(chord)/count,double(next-previous));
        curveStations.push_back(float(total));
        previous=next;
    }
    length=curveStations.back();
}

float CityStreet::chordAt(float along) const {
    if (!curved()) return along;
    if (along<=0.f) return along/std::hypot(1.f,approachSlope);
    if (along>=length) return chord+(along-length)/std::hypot(1.f,departureSlope);
    const auto next=std::upper_bound(curveStations.begin(),curveStations.end(),along);
    const auto previous=std::prev(next);
    const float fraction=(along-*previous)/(*next-*previous);
    return chord*(float(previous-curveStations.begin())+fraction)/float(curveStations.size()-1);
}

float CityStreet::alongAt(float chordPosition) const {
    if (!curved()) return chordPosition;
    if (chordPosition<=0.f) return chordPosition*std::hypot(1.f,approachSlope);
    if (chordPosition>=chord) return length+(chordPosition-chord)*std::hypot(1.f,departureSlope);
    const float index=chordPosition*float(curveStations.size()-1)/chord;
    const auto low=std::min(std::size_t(index),curveStations.size()-2);
    return rf::mix(curveStations[low],curveStations[low+1],index-float(low));
}

V3 CityStreet::tangent(float distance) const {
    if (circleRadius>0.f) {
        const float angle=circleBearing-distance/circleRadius;
        return {std::sin(angle),direction.y,-std::cos(angle)};
    }
    if (!curved()) return direction;
    return direction+side*curve(chordAt(distance))[1];
}

V3 CityStreet::lateral(float distance) const {
    if (!curved()) return side;
    const V3 forward=tangent(distance);
    return rf::normalized({-forward.z,0.f,forward.x});
}

V3 CityStreet::at(float distance,float offset) const {
    if (circleRadius>0.f) {
        const float angle=circleBearing-distance/circleRadius,radius=circleRadius+offset;
        return {circle.x+radius*std::cos(angle),start.y+direction.y*distance,circle.z+radius*std::sin(angle)};
    }
    if (!curved()) return start+direction*distance+side*offset;
    const float station=chordAt(distance);
    const auto shape=curve(station);
    const V3 forward=direction+side*shape[1];
    const V3 across=rf::normalized({-forward.z,0.f,forward.x});
    return start+direction*station+side*shape[0]+across*offset;
}

StreetProjection CityStreet::project(V3 position) const {
    if (circleRadius>0.f) {
        const auto relative=position-circle;
        const float angle=std::atan2(relative.z,relative.x);
        const float distance=std::remainder(circleBearing-angle,2.f*rf::pi)*circleRadius;
        return {distance,std::hypot(relative.x,relative.z)-circleRadius};
    }
    const V3 delta=position-start;
    const float longitudinal=delta.x*direction.x+delta.z*direction.z;
    const float transverse=rf::dot(delta,side);
    if (!curved() || ((approachSlope==0.f && departureSlope==0.f) && (longitudinal<=0.f || longitudinal>=chord)))
        return {alongAt(longitudinal),transverse};
    float station=longitudinal;
    const float lower=approachSlope==0.f?0.f:-halfWidth;
    const float upper=departureSlope==0.f?chord:chord+halfWidth;
    for (int i=0;i<5;++i) {
        const auto [center,slope,curvature]=curve(station);
        const float error=station-longitudinal+(center-transverse)*slope;
        if (std::abs(error)<.0004f) break;
        station=std::clamp(station-error/std::max(.40f,1.f+slope*slope+(center-transverse)*curvature),lower,upper);
    }
    const auto shape=curve(station);
    const float offset=(transverse-shape[0]-(longitudinal-station)*shape[1])/std::hypot(1.f,shape[1]);
    return {alongAt(station),offset};
}

float CityStreet::circuitWeight(float along) const {
    if (circuit==CircuitSection::None) return 0.f;
    const float startMargin=circuit==CircuitSection::PaddockStraight?43.f:26.f;
    const float end=circuit==CircuitSection::PaddockStraight?35.f:25.f;
    return smooth((along-startMargin)/17.f)*smooth((length-end-along)/17.f);
}

float CityStreet::vergeWidth(float along,float offset) const {
    if (rampDirection) return sidewalk*smooth((length-along)/Highway::rampGroundBlendLength);
    if (circuit==CircuitSection::None) return sidewalk;
    const float full=circuit==CircuitSection::PaddockStraight?(offset>0.f?12.1f:5.3f):5.6f;
    return rf::mix(sidewalk,full,circuitWeight(along));
}

} // namespace relay
