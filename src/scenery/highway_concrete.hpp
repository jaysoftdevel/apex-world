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

inline Color highwayConcreteColor(V3 p,Color cement,float drainage) {
    const float pour=concreteWeatherField(p,.037f,1651u);
    const float runoff=concreteWeatherField(p,.138f,6577u);
    const float darkening=drainage*(.07f+.25f*runoff);
    const float shade=.86f+.31f*pour+.12f*runoff-darkening;
    return {cement.r*shade*(.97f+.07f*pour),cement.g*shade,
        cement.b*shade*(1.04f-.10f*pour),cement.a};
}

inline void highwayConcreteQuad(MeshBuilder& mesh,const std::array<V3,4>& positions,V3 normal,Color cement,
                               const std::array<UV,4>& coordinates,const std::array<float,4>& drainage,
                               const std::array<V3,4>& normals={}) {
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
    triangle(vertex(0),vertex(1),vertex(2));
    triangle(vertex(0),vertex(2),vertex(3));
}

// Match the formwork grain through bends and welded joints. Different runs have
// different offsets and lengths, with a slow, bounded change of board scale.
inline float highwayConcreteU(float distance,float runLength,float phase,bool closed) {
    const float unit=distance/runLength;
    const float wave=closed && unit==1.f?0.f:unit;
    const auto repeats=[&](float metres) {
        return closed?std::max(1.f,std::round(runLength/metres)):runLength/metres;
    };
    return unit*repeats(4.85f)+phase+.22f*std::sin((wave*repeats(43.f)+phase)*2.f*rf::pi)+
        .11f*std::sin((wave*repeats(19.f)+phase*.49f)*2.f*rf::pi);
}

} // namespace relay::scenery
