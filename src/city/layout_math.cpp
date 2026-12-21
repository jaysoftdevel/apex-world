#include "northstar.hpp"
#include <iterator>
#include <string>
#include "city_layout.hpp"
#include "city_survey.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>
#include "city/layout_math.hpp"
#include "city/southern_ridge.hpp"

namespace relay::city_detail {

float terrainProfile(float x,float z) {
    const auto local=airport::toLocal({x,0.f,z});
    const float distance=airport::siteGradeDistance(local);
    if (distance==0.f) return airport::grade;
    const float hills=smooth((std::abs(x)-1020.f)/780.f);
    const float southernRise=smooth((-z-440.f)/870.f);
    const float radiusSquared=x*x+z*z;
    const float radius=radiusSquared>1350.f*1350.f?std::sqrt(radiusSquared):1350.f;
    const float foothills=1.f-smooth((radius-1350.f)/650.f);
    const float upland=smooth((radius-1570.f)/1570.f);
    const float countryHills=17.f+12.f*std::sin(x*.0014f-z*.0011f)+7.f*std::cos(z*.0017f+x*.0008f);
    float terrain=1.9f+.88f*std::sin(x*.0037f+z*.0033f)+.73f*std::cos(z*.0043f-x*.0028f)+
        southernRise*(5.2f+2.8f*std::sin(x*.006f)*foothills)+
        hills*(13.f+9.f*std::sin(z*.006f+x*.003f)*foothills)+upland*countryHills;
    // Keep the existing ramp feet at their surveyed levels as the parkway
    // leaves the interchange and heads to the airport's new location.
    const float interchange=std::hypot(x-1240.f,z-2160.f);
    if (interchange<360.f) {
        const float distanceFromFormation=std::clamp(std::max(1120.f-x,2250.f-z),0.f,190.f);
        const float grading=(1.f-smooth((interchange-140.f)/220.f))*(1.f-smooth(distanceFromFormation/190.f));
        terrain=rf::mix(terrain,airport::grade,grading);
    }
    if (distance<300.f) {
        const float transition=232.f+38.f*std::sin(x*.0041f+z*.0033f);
        terrain=rf::mix(airport::grade,terrain,smooth(distance/transition));
    }
    return northstar::grade({x,0,z},terrain);
}

float districtDensity(V3 position,survey::Point site,float width,float length) {
    const V3 delta=position-survey::worldPosition(site);
    if (std::abs(delta.x)>=width || std::abs(delta.z)>=length) return 0.f;
    return 1.f-smooth((std::hypot(delta.x/width,delta.z/length)-.25f)/.75f);
}

float centralDensity(V3 position) {
    return std::max({districtDensity(position,{286,356},490.f,481.f),
        districtDensity(position,{343,404},320.f,451.f)*.92f,districtDensity(position,{526,226},500.f,588.f),
        districtDensity(position,{555,306},335.f,290.f),districtDensity(position,{610,380},418.f,390.f)*.81f});
}

float segmentDistance(V3 point,V3 a,V3 b) {
    const V3 ab=b-a;
    const float t=rf::clamp(rf::dot(point-a,ab)/rf::dot(ab,ab));
    return rf::flatDistance(point,a+ab*t);
}

bool nearRampRunway(V3 a,V3 b,std::span<const std::vector<V3>> runways,float clearance) {
    a.y=b.y=0.f;
    const auto road=b-a;
    const float roadLengthSquared=rf::dot(road,road);
    for (const auto& runway:runways) for (std::size_t i=1;i<runway.size();++i) {
        auto c=runway[i-1],d=runway[i];
        c.y=d.y=0.f;
        if (std::max(a.x,b.x)+clearance<std::min(c.x,d.x) || std::max(c.x,d.x)+clearance<std::min(a.x,b.x) ||
            std::max(a.z,b.z)+clearance<std::min(c.z,d.z) || std::max(c.z,d.z)+clearance<std::min(a.z,b.z)) continue;
        if (std::min(segmentDistance(a,c,d),segmentDistance(b,c,d))<=clearance) return true;
        if (roadLengthSquared<=.0001f) continue;
        if (std::min(segmentDistance(c,a,b),segmentDistance(d,a,b))<=clearance) return true;
        const auto ramp=d-c;
        const float determinant=rf::cross(road,ramp).y;
        if (std::abs(determinant)<=.0001f) continue;
        const float onRoad=rf::cross(c-a,ramp).y/determinant;
        const float onRamp=rf::cross(c-a,road).y/determinant;
        if (onRoad>=0.f && onRoad<=1.f && onRamp>=0.f && onRamp<=1.f) return true;
    }
    return false;
}

bool inside(V3 point,std::span<const V3> shape) {
    bool result=false;
    for (std::size_t i=0,j=shape.size()-1;i<shape.size();j=i++) {
        const V3 a=shape[i],b=shape[j];
        if ((a.z>point.z)!=(b.z>point.z) && point.x<(b.x-a.x)*(point.z-a.z)/(b.z-a.z)+a.x)
            result=!result;
    }
    return result;
}

V3 riverSpline(V3 a,V3 b,V3 c,V3 d,float t) {
    return b+((c-a)+(a*2.f-b*5.f+c*4.f-d)*t+(b*3.f-a-c*3.f+d)*t*t)*(.5f*t);
}

float random01(unsigned n) {
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return float((n^(n>>16))>>8)*(1.f/16777216.f);
}

SurfaceContact baseContact(Surface surface) {
    const auto& spec=surfaceSpec(surface);
    return {surface,spec.grip,spec.rolling,spec.loose,spec.peakRatio,spec.peakAngle,spec.slidingGrip};
}

SurfaceContact blend(const SurfaceContact& a,const SurfaceContact& b,float t) {
    const auto mix=[&](float SurfaceContact::*field) { return rf::mix(a.*field,b.*field,t); };
    return {t>.5f?b.surface:a.surface,mix(&SurfaceContact::grip),mix(&SurfaceContact::rolling),
        mix(&SurfaceContact::loose),mix(&SurfaceContact::peakRatio),mix(&SurfaceContact::peakAngle),
        mix(&SurfaceContact::slidingGrip),mix(&SurfaceContact::waterDepth),mix(&SurfaceContact::roughness),
        mix(&SurfaceContact::compaction)};
}

} // namespace relay::city_detail


namespace relay::southern {

using city_detail::smooth;

// Broad folds rise from the plain, clear of the motorway, river and service
// sites. Limit the rise towards the outer boundary, leaving a lower back slope.
float grade(float x,float z,float original) {
    if (!inHills(x,z)) return original;
    const float run=std::min({(-x-1500.f)*.692f,-z-1730.f,(-x-z-4310.f)*.707107f,
        1660.f-.62f*std::hypot(x+3420.f,z+3310.f)});
    const float rise=run<220.f?run*run/440.f:run-110.f;
    return original+.078f*rise;
}

float uplands(float x,float z,float original) {
    const float road=grade(x,z,original);
    if (!inHills(x,z)) return road;
    // The crags flank Bracken Way. Keep the outcrops inside the surveyed
    // blocks, leaving the traversing roads on their engineered grades.
    const float dx=x-summitX,dz=z-summitZ;
    if (std::abs(dx)<185.f && std::abs(dz)<320.f) {
        const float u=(dx-.13f*dz)/130.f,v=dz/(dz>0.f?314.f:257.f);
        const float radius=std::sqrt(u*u+v*v);
        if (radius<1.f) {
            const float ribs=.14f*std::sin(.036f*dz+.016f*dx)+.095f*std::sin(.091f*dz-.032f*dx);
            return rf::mix(road,258.f,smooth((1.f-radius)*(1.f+radius*ribs)));
        }
    }
    const float east=x-signX,north=z-signZ;
    if (std::abs(east)>250.f || std::abs(north)>200.f) return road;
    const float forward=.68f*east+.73f*north;
    const float along=.73f*east-.68f*north;
    const float edge=std::min({(197.f-std::abs(east))/102.f,(135.f+north+.08f*east)/53.f,
        (133.f-north+.36f*east)/std::clamp(113.f+.90f*along,22.f,114.f),
        (142.f-north-.14f*east)/108.f});
    const float ribs=std::sin(.073f*along-.013f*forward)+.54f*std::sin(.17f*along+.026f*forward);
    const float face=smooth(edge)*smooth((191.f-std::abs(along))/69.f);
    const float terrace=175.f-.33f*forward-.00012f*along*along;
    return rf::mix(road,terrace+4.f*ribs*smooth((std::abs(forward)-12.f)/58.f),face);
}

} // namespace relay::southern
