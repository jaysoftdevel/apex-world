#pragma once

#include "geometry.hpp"

namespace relay::scenery {

inline float concreteWeatherField(V3 p,float scale,uint32_t seed) {
    const float x=p.x*scale,z=p.z*scale;
    const int column=int(std::floor(x)),row=int(std::floor(z));
    const auto sample=[&](int i,int j) {
        return random01(uint32_t(i)*1597334677u^uint32_t(j)*3812015801u^seed);
    };
    const auto fade=[](float t) { return t*t*(3.f-2.f*t); };
    const float u=fade(x-float(column)),v=fade(z-float(row));
    return rf::mix(rf::mix(sample(column,row),sample(column+1,row),u),
        rf::mix(sample(column,row+1),sample(column+1,row+1),u),v);
}

// All motorway faces share one aggregate. Use the same color, normal and
// roughness chain at the same physical size, even on a sloped or curved wall.
inline gfx::Material highwayCastFinish(gfx::Material cast) {
    // The driving surface is a non-casting road finish. The single deck
    // underside faces down, so the sunlight pass must see its reverse face.
    cast.castShadow=true;
    cast.doubleSided=true;
    cast.projection=gfx::TextureProjection::WeatheredUV;
    cast.textureScale=1.f;
    cast.albedo={.91f,.93f,.96f,1.f};
    cast.roughness=1.f;
    cast.normalScale=.55f;
    cast.occlusionStrength=.74f;
    cast.indirectSpecular=.69f;
    cast.macroVariation=0.f;
    cast.detail={66.f,.042f,.074f,.096f};
    cast.wetness=.26f;
    cast.wetnessVariation=.67f;
    cast.clearcoatRoughness=.46f;
    return cast;
}

// March diagonally through both texture axes so no identifiable strip
// repeats every few metres. Long, low-amplitude bends in the lookup vary
// the sampled aggregate without a second texture or any pixel-shader noise.
// Each closed route traverses a whole number of tiles in *both* directions.
class CastCoordinates {
    UV step_,origin_;
    float length_,drift_,bend_;
public:
    CastCoordinates(float length,float phase,bool closed=false,float tileMetres=3.54f)
        : length_(std::max(.01f,length)) {
        const float angle=.206f+.391f*phase;
        const float tiles=length_/tileMetres;
        step_={std::cos(angle)*tiles,std::sin(angle)*tiles};
        if (closed) {
            step_.u=std::max(1.f,std::round(step_.u));
            step_.v=std::round(step_.v);
        }
        origin_={phase*1.76f,phase*3.13f};
        drift_=std::round(length_/31.f);
        bend_=std::round(length_/13.7f);
    }
    UV operator()(float station,float across) const {
        const float t=station/length_,a=across/length_;
        const float theta=(t==1.f?0.f:t)*2.f*rf::pi;
        const float du=.124f*std::sin(theta*drift_+origin_.u);
        const float dv=.077f*std::sin(theta*bend_+origin_.v);
        return {origin_.u+du+t*step_.u-a*step_.v,origin_.v+dv+t*step_.v+a*step_.u};
    }
};

inline Color highwayConcreteColor(V3 p,Color cement,float drainage) {
    // Smooth pour changes, patchy road splash and neutral mineral deposits.
    // These are vertex attributes, stable across streaming and camera motion.
    const float pour=concreteWeatherField(p,.031f,1651u);
    const float runoff=concreteWeatherField(p,.112f,6577u);
    const float salt=concreteWeatherField(p,.317f,991u);
    const float damp=drainage*(.095f+.29f*runoff+.16f*salt*salt);
    const float shade=.86f+.19f*pour+.084f*salt+.046f*runoff-damp;
    return {cement.r*shade*(.968f+.059f*pour+.029f*drainage),cement.g*shade,
        cement.b*shade*(1.055f-.094f*pour-.037f*drainage),cement.a};
}

// A pressed reflector shoe with two inclined, flush lenses. Form each
// lens between the lips of the casting so it never overlaps the metal.
inline void barrierReflector(MeshBuilder& casting,MeshBuilder& white,MeshBuilder& amber,
                             V3 origin,V3 tangent) {
    const V3 lateral=rf::normalized(rf::cross(V3{0,1,0},tangent));
    const V3 up=rf::normalized(rf::cross(tangent,lateral));
    const auto at=[&](float side,float end,float rise) {
        return origin+lateral*(side*.078f)+tangent*(end*(.092f-.048f*rise))+up*(.128f*rise-.009f);
    };
    const float age=concreteWeatherField(origin,.51f,1987u);
    const Color zinc=colored({.64f,.69f,.72f,1},.74f+.33f*age);
    casting.quad(at(-1,-1,1),at(1,-1,1),at(1,1,1),at(-1,1,1),zinc,up);
    casting.quad(at(-1,-1,0),at(1,-1,0),at(1,1,0),at(-1,1,0),colored(zinc,.48f),up*-1.f);
    for (float sign:{-1.f,1.f}) {
        casting.quad(at(sign,-1,0),at(sign,1,0),at(sign,1,1),at(sign,-1,1),zinc,lateral*sign);
        const auto band=[&](MeshBuilder& mesh,float low,float high,Color color) {
            mesh.quad(at(-1,sign,low),at(1,sign,low),at(1,sign,high),at(-1,sign,high),color,tangent*sign);
        };
        band(casting,0,.24f,colored(zinc,.61f));
        band(sign>0.f?white:amber,.24f,.89f,colored({1,1,1,1},.86f+.14f*age));
        band(casting,.89f,1,zinc);
    }
}

inline void highwayConcreteQuad(MeshBuilder& mesh,const std::array<V3,4>& positions,V3 normal,Color cement,
                               const std::array<UV,4>& coordinates,const std::array<float,4>& drainage,
                               const std::array<V3,4>& normals={},float jointFraction=0.f) {
    std::array<Color,4> colors;
    for (unsigned i=0;i<positions.size();++i)
        colors[i]=highwayConcreteColor(positions[i],cement,drainage[i]);
    const auto vertex=[&](unsigned i) {
        return gfx::Vertex{positions[i],normals[i],colors[i],coordinates[i].u,coordinates[i].v};
    };
    const auto triangle=[&](gfx::Vertex a,gfx::Vertex b,gfx::Vertex c) {
        V3 face=rf::cross(b.p-a.p,c.p-a.p);
        const float area=rf::length(face);
        if (area<1e-8f) return;
        if (rf::dot(face,normal)<0) {
            std::swap(b,c);
            face=face*-1.f;
        }
        for (auto* vertex:{&a,&b,&c})
            if (rf::dot(vertex->n,face)<=0.f) vertex->n=face/area;
        mesh.vertices.insert(mesh.vertices.end(),{a,b,c});
    };
    auto a=vertex(0),b=vertex(1),c=vertex(2),d=vertex(3);
    if (jointFraction!=0.f) {
        // Cut the joint into the span instead of overlaying a coplanar
        // decal. Use the same fraction on every face around the crown.
        if (jointFraction<0.f) { std::swap(a,b); std::swap(c,d); }
        const auto split=[](gfx::Vertex start,const gfx::Vertex& end,float t) {
            start.p=rf::mix(start.p,end.p,t);
            start.u=rf::mix(start.u,end.u,t);
            start.v=rf::mix(start.v,end.v,t);
            start.n=rf::normalized(rf::mix(start.n,end.n,t));
            return start;
        };
        const float fraction=std::abs(jointFraction);
        auto e=split(a,b,fraction),f=split(d,c,fraction);
        a.c=colored(a.c,.48f);
        d.c=colored(d.c,.48f);
        auto lip=e;
        auto edge=f;
        lip.c=colored(lip.c,.68f);
        edge.c=colored(edge.c,.68f);
        triangle(a,lip,edge);
        triangle(a,edge,d);
        // Dark mineral runoff fans out beside older seals. Cut the stain
        // into the same face so there are no translucent/depth overlaps.
        // Match the sampling position on both sides of each folded edge.
        const auto bleed=[&](gfx::Vertex& edge,const gfx::Vertex& far) {
            const float age=concreteWeatherField(edge.p,.38f,2819u);
            const float spread=1.6f+6.f*age*age;
            const auto dry=split(edge,far,fraction*spread);
            edge.c=colored(edge.c,.92f-.32f*age);
            return dry;
        };
        const auto g=bleed(e,b),h=bleed(f,c);
        triangle(e,g,h);
        triangle(e,h,f);
        a=g;
        d=h;
        if (jointFraction<0.f) { std::swap(a,b); std::swap(c,d); }
    }
    triangle(a,b,c);
    triangle(a,c,d);
}

} // namespace relay::scenery
