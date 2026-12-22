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

// Grow the grade toward the southeast. The same continuous profile sets
// road endpoints and the base terrain, with vertical easements at junctions.
float grade(float x,float z,float original) {
    if (!inHills(x,z)) return original;
    const float run=std::min({(-x-1500.f)*.692f,-z-1730.f,(-x-z-4310.f)*.707107f});
    const float rise=run<220.f?run*run/440.f:run-110.f;
    const float high=std::max(0.f,rise-380.f);
    const float spine=std::max(0.f,std::min(-x,-z)-3150.f);
    // A broad tilted shelf carries the upper roads and houses together.
    // Keep the approach to Clover Close at the terrace elevation.
    const float shoulder=std::max(0.f,-x-3310.f)*smooth((-z-2180.f)/1560.f)
        +std::max(0.f,-z-3000.f)*smooth((-x-2570.f)/1660.f);
    return original+.078f*rise+.000032f*high*high+.000047f*spine*spine+.022f*shoulder;
}

float uplands(float x,float z,float original) {
    const float road=grade(x,z,original);
    if (!inHills(x,z)) return road;
    // Compound rock ribs fit between surveyed streets. A smooth join at
    // the toe preserves the roadbed and leaves buildable shoulder terraces.
    struct Crag { float x,z,rx,rz,rise,lean; };
    static constexpr Crag range[]{
        {-3600,-2640,101,154,70,.14f}, {-3842,-2810,88,122,83,.17f},
        {-4077,-3135,80,89,82,-.08f}, {-3644,-3260,50,91,62,.04f},
        {-3790,-3665,167,95,98,.08f}, {-4214,-3740,163,99,106,-.13f},
        {-3695,-4035,142,101,116,.12f}, {-3958,-4100,109,175,132,.14f},
        {-3987,-4330,97,146,153,-.06f}, {-4290,-4020,103,103,152,.05f},
        {summitX,summitZ,122,135,212,-.09f}, {-4435,-4514,145,44,106,.05f}
    };
    float lift=0.f;
    if (x<-3480.f) for (const auto& c:range) {
        const float dz=z-c.z,dx=x-c.x-c.lean*dz;
        if (std::abs(dx)>=c.rx || std::abs(dz)>=c.rz) continue;
        const float u=dx/c.rx,v=dz/c.rz;
        const float r=std::sqrt(u*u+v*v);
        if (r>=1.f) continue;
        // Offset neighbouring spurs and cut smaller gullies across them.
        // Taper the displacement at both ends to preserve crest and road.
        const float ribs=.28f*std::sin(.051f*dz+.016f*dx)+.19f*std::sin(.091f*dz-.032f*dx)
            +.13f*std::sin(.077f*dx+.033f*dz);
        const float grit=.12f*std::sin(.14f*dx-.05f*dz)+.095f*std::sin(.19f*dz+.09f*dx)
            +.068f*std::sin(.22f*dx-.17f*dz);
        const float slope=smooth((1.f-r)*(1.f+r*ribs));
        const float shelf=slope*(1.f-.36f*r)+r*(1.f-r)*grit;
        lift=std::max(lift,c.rise*shelf);
    }
    const float dx=x-signX,dz=z-signZ;
    if (std::abs(dx)>202.f || std::abs(dz)>285.f) return road+lift;
    // The channel letters follow a narrow contour. The cliff drops toward
    // Clover Close and continues up behind the sign to a broken crest.
    const float forward=.68f*dx+.73f*dz,along=.73f*dx-.68f*dz;
    const float edge=std::min({(dx+159.f)/68.f,(151.f-dx)/69.f,
        (132.f-dz+.27f*dx)/69.f,(dz+197.f)/88.f,
        (76.f-dx+.385f*(dz+92.f))/35.f});
    const float face=smooth(edge)*smooth((158.f-std::abs(along))/77.f);
    const float ribs=std::sin(.073f*along-.013f*forward)+.54f*std::sin(.17f*along+.026f*forward);
    const float cut=std::abs(std::sin(.133f*along+.059f*forward+1.4f*ribs));
    const float ledges=3.6f*std::sin(.21f*forward+.019f*along)+
        2.7f*std::sin(.24f*along+.32f*forward)-6.f*cut;
    const float bed=228.f-.50f*forward-.95f*std::max(0.f,forward)-.00041f*along*along;
    const float shelf=bed+(13.f*ribs+ledges-3.f)*smooth((std::abs(forward)-12.f)/45.f);
    return road+std::max(lift,face*std::max(0.f,shelf-road));
}

} // namespace relay::southern
