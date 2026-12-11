#include "geometry.hpp"

namespace relay {
Color colored(Color a,float shade) { return {a.r*shade,a.g*shade,a.b*shade,a.a}; }
Color tint(Color a,Color b) { return {a.r*b.r,a.g*b.g,a.b*b.b,a.a*b.a}; }
float random01(uint32_t seed) {
    seed^=seed>>16;
    seed*=0x7feb352du;
    seed^=seed>>15;
    seed*=0x846ca68bu;
    seed^=seed>>16;
    return float(seed>>8)/16777216.f;
}
Mat4 objectBasis(V3 center,float yaw) { return rf::compose(center,{0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)}); }
void MeshBuilder::triangle(V3 a,V3 b,V3 c,Color color,V3 face,UV u,UV v,UV w) {
    auto n=rf::cross(b-a,c-a);
    const float area=rf::length(n);
    if (area<1e-8f)
        return;
    if (rf::dot(n,face)<0) {
        std::swap(b,c);
        std::swap(v,w);
        n=n*(-1);
    }
    n=n/area;
    vertices.insert(vertices.end(),{{a,n,color,u.u,u.v},{b,n,color,v.u,v.v},{c,n,color,w.u,w.v}});
}
void MeshBuilder::quad(V3 a,V3 b,V3 c,V3 d,Color color,V3 face,float u,float v) {
    triangle(a,b,c,color,face,{0,0},{u,0},{u,v});
    triangle(a,c,d,color,face,{0,0},{u,v},{0,v});
}
void MeshBuilder::smoothQuad(gfx::Vertex a,gfx::Vertex b,gfx::Vertex c,gfx::Vertex d) {
    const auto face=[this](gfx::Vertex p,gfx::Vertex q,gfx::Vertex r) {
        V3 area=rf::cross(q.p-p.p,r.p-p.p);
        const float magnitude=rf::length(area);
        if (magnitude<1e-8f) return;
        if (rf::dot(area,p.n+q.n+r.n)<0) {
            std::swap(q,r);
            area=area*(-1.f);
        }
        for (auto v:{&p,&q,&r}) {
            if (rf::dot(v->n,v->n)<1e-12f) v->n=area/magnitude;
        }
        vertices.insert(vertices.end(),{p,q,r});
    };
    face(a,b,c);
    face(a,c,d);
}
void MeshBuilder::add(const Mesh& unit,const Mat4& basis,Color color) {
    const auto normal=rf::inverse(basis);
    for (auto v:unit) {
        v.p=rf::transformPoint(basis,v.p);
        const auto n=v.n;
        v.n=rf::normalized({rf::dot(n,{normal.m[0],normal.m[1],normal.m[2]}),
                            rf::dot(n,{normal.m[4],normal.m[5],normal.m[6]}),
                            rf::dot(n,{normal.m[8],normal.m[9],normal.m[10]})});
        v.c=tint(v.c,color);
        vertices.push_back(v);
    }
}
void MeshBuilder::box(const Mesh& unit,V3 center,V3 size,Color color,float yaw) {
    add(unit,objectBasis(center,yaw)*rf::compose({}, {}, size),color);
}
void MeshBuilder::beam(const Mesh& unit,V3 a,V3 b,float width,float depth,Color color) {
    const V3 up=rf::normalized(b-a);
    const V3 right=rf::normalized(rf::cross(std::abs(up.z)>.94f?V3{0,1,0}:V3{0,0,1},up));
    const V3 front=rf::cross(right,up);
    const V3 pos=(a+b)*.5f;
    const V3 y=b-a;
    Mat4 basis;
    basis.m={right.x*width,right.y*width,right.z*width,0,y.x,y.y,y.z,0,
             front.x*depth,front.y*depth,front.z*depth,0,pos.x,pos.y,pos.z,1};
    add(unit,basis,color);
}
}
