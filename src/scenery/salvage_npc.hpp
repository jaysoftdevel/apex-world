#pragma once
#include "salvage_catalog.hpp"
#include "salvage_wreck.hpp"
#include <vector>

namespace relay::scenery::salvage {

// Spatial panels survive material batching and work with one-piece NPC shells.
// x and z are signed fractions of the half extents, y of the whole height.
enum class Surface : unsigned { Paint,Trim,Glass,Cabin,Alloy,Head,Tail,Tire,Rim,Other };
struct Damage {
    enum Parts : unsigned { Hood=1, Boot=2, Nose=4, Tail=8, Left=16, Right=32,
                            LF=64, RF=128, LR=256, RR=512, Wings=1024 };
    unsigned seed,missing,impact;
    float side,end,power,age,offset;
    Color paint;
    float pick(unsigned n) const { return random01(seed+n*0x85ebca6bu); }
    explicit Damage(unsigned value):seed(value) {
        impact=unsigned(4.f*pick(1)); // head-on, rear-end, broadside, rollover
        side=pick(2)<.5f?-1.f:1.f;
        end=impact==0?1.f:impact==1?-1.f:(pick(3)<.5f?-1.f:1.f);
        power=.51f+.49f*pick(4);
        age=.19f+.69f*pick(5);
        offset=pick(6)*.52f-.26f;
        paint=colored(shells::enamel[unsigned(pick(7)*12.f)],.74f+.22f*pick(8));
        constexpr unsigned panels[]{Hood,Boot,Nose,Tail,Left,Right,Wings};
        missing=panels[unsigned(pick(9)*7.f)];
        if (pick(10)<.39f) missing|=side>0?Left:Right;
        if (pick(11)<.36f) missing|=end>0?Nose:Tail;
        if (pick(12)<.29f) missing|=Hood;
        if (pick(13)<.59f) missing|=wheel(side,end);
        if (pick(14)<.21f) missing|=wheel(-side,end);
        if (pick(15)<.17f) missing|=wheel(side,-end);
    }
    static unsigned wheel(float x,float z) {
        return z>0?(x>0?LF:RF):(x>0?LR:RR);
    }
    static float ease(float x) { x=rf::clamp(x); return x*x*(3.f-2.f*x); }
    float intensity(V3 v) const {
        const float sideHit=side*v.x;
        const float endHit=end*v.z;
        if (impact==2) return power*ease((sideHit+.17f)*1.12f)*ease(1.11f-1.6f*std::abs(v.z-offset));
        if (impact==3) return power*ease((v.y-.47f)*1.94f)*(.62f+.36f*sideHit)*
                              ease(1.21f-1.26f*std::abs(v.z-offset));
        return power*ease((endHit-.31f)*1.41f)*(.68f+.31f*sideHit);
    }
    bool removed(Surface kind,V3 v) const {
        if (kind==Surface::Tire || kind==Surface::Rim) return missing&wheel(v.x,v.z);
        if (kind==Surface::Cabin) return false;
        const float x=std::abs(v.x);
        const bool door=(missing&(v.x>0?Left:Right)) && x>.53f && v.y>.196f &&
            v.y<.874f && v.z>-.12f+.064f*v.y && v.z<.40f-.34f*std::max(0.f,v.y-.53f);
        if (door) return true;
        if (kind==Surface::Glass) {
            if (intensity(v)>.22f || (impact==3 && v.y>.60f)) return true;
            if (v.z<-.38f && (missing&Boot)) return true;
            return pick((v.z>0?21u:23u)+(v.x>0?1u:0u))<.32f;
        }
        if ((missing&Hood) && v.z>.431f && v.z<.947f && x<.636f && v.y>.394f) return true;
        if ((missing&Boot) && v.z<-.602f && x<.62f && v.y>.40f && v.y<.875f) return true;
        if ((missing&Wings) && side*v.x>.57f && end*v.z>.393f && v.y<.652f) return true;
        if ((missing&(v.z>0?Nose:Tail)) && std::abs(v.z)>.819f && v.y<.412f) return true;
        if ((kind==Surface::Head || kind==Surface::Tail) && intensity(v)>.32f) return true;
        return false;
    }
    V3 deform(V3 v,const V3 size) const {
        const float k=intensity(v);
        const float fold=std::sin(21.f*v.z+10.f*v.y+offset*9.f)*.046f+
                         std::sin(18.f*v.x-16.f*v.y+offset*6.f)*.026f;
        V3 p{v.x*.5f*size.x,v.y*size.y,v.z*.5f*size.z};
        if (impact<2) {
            p.z-=end*k*(.269f*size.z+.079f*std::cos(v.y*14.f));
            p.x-=side*k*(.172f+fold);
            p.y+=k*(.165f-.18f*v.y+fold*2.15f);
        } else if (impact==2) {
            p.x-=side*k*(.283f+.21f*std::sin(v.y*rf::pi)+fold*1.63f);
            p.y-=k*(.264f*v.y+fold);
            p.z-=k*end*(.074f+fold);
        } else {
            p.x-=side*k*.23f;
            p.y-=k*(.548f+fold*1.80f);
            p.z+=end*k*(.17f+fold);
        }
        // A stripped corner settles onto the sill. Axle and shell share the
        // displacement so an attached wheel cannot float out of the arch.
        if (missing&wheel(v.x,v.z))
            p.y-=.194f*ease(std::abs(v.z)*1.47f)*ease(std::abs(v.x)*1.38f);
        return {std::clamp(p.x,-.97f,.97f),std::clamp(p.y,0.f,size.y),
                std::clamp(p.z,-size.z*.5f,size.z*.5f)};
    }
    // Continuous value noise keeps oxidation in patches across neighbouring
    // triangles, with an independent second scale for runoff and pitting.
    float noise(V3 p) const {
        const auto i=int(std::floor(p.x)),j=int(std::floor(p.y)),l=int(std::floor(p.z));
        const float u=ease(p.x-float(i)),v=ease(p.y-float(j)),w=ease(p.z-float(l));
        const unsigned n=unsigned(i)*733u+unsigned(j)*1223u+unsigned(l)*2719u;
        const auto line=[&](unsigned a) { return pick(a)*(1.f-u)+pick(a+733u)*u; };
        const auto sheet=[&](unsigned a) { return line(a)*(1.f-v)+line(a+1223u)*v; };
        return sheet(n)*(1.f-w)+sheet(n+2719u)*w;
    }
    float corrosion(V3 v) const {
        const float wet=std::max(0.f,.48f-v.y);
        return .63f*noise({v.x*3.1f,v.y*3.45f,v.z*6.8f})+
               .37f*noise({v.x*12.f,v.y*5.2f,v.z*18.f})+
               .23f*age+.199f*intensity(v)+.34f*wet;
    }
    static Color blend(Color a,Color b,float t) {
        return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};
    }
    Color weather(const PackedFace& f,V3 v,float rust) const {
        const float dirt=.77f+.21f*rf::clamp(v.y*1.48f);
        const Color source{float(f.r)/255.f,float(f.g)/255.f,float(f.b)/255.f};
        const auto kind=Surface(f.kind);
        using namespace shells;
        if (kind==Surface::Glass) return colored(glass,.74f+.54f*rust+.23f*v.y);
        if (kind==Surface::Cabin) return blend(soot,source,.135f);
        if (kind==Surface::Tire) return colored(rubber,1.f+.51f*age);
        if (kind==Surface::Tail) return {.265f,.046f,.029f};
        if (kind==Surface::Head) return colored(shard,1.08f-.56f*age);
        if (kind==Surface::Other) return colored(source,.55f);
        Color base=kind==Surface::Paint?blend(paint,chalk,.29f*age):
            kind==Surface::Trim?blend(soot,source,.12f):blend(rim,source,.28f);
        const float stain=ease((rust-(kind==Surface::Trim?.885f:.67f)) * 8.2f);
        Color scale=blend(colored(oxide,.78f),rot,ease((rust-.756f)*5.95f));
        return colored(blend(base,scale,stain),dirt);
    }
};

// Pieces exposed by stripping. Use the same deformation field as the outer
// skin, including axle centres measured from each model's actual wheels.
struct Exposed {
    MeshBuilder& out;
    const NpcModel& car;
    const Damage& hit;
    V3 base,right,front;
    V3 unit(V3 p) const { return {2.f*p.x/car.size.x,p.y/car.size.y,2.f*p.z/car.size.z}; }
    V3 world(V3 p) const {
        const auto q=hit.deform(p,car.size);
        return base+right*q.x+shells::up*q.y+front*q.z;
    }
    void panel(V3 a,V3 b,V3 c,V3 d,Color color) const {
        out.quad(world(a),world(b),world(c),world(d),color);
    }
    void block(V3 a,V3 b,Color color) const {
        const V3 c{a.x,b.y,a.z},d{b.x,b.y,a.z},e{b.x,a.y,a.z},
                 f{a.x,a.y,b.z},g{a.x,b.y,b.z},h{b.x,a.y,b.z};
        panel(c,g,b,d,color);
        panel(a,c,d,e,colored(color,.84f));
        panel(f,h,b,g,colored(color,.74f));
        panel(a,f,g,c,colored(color,.69f));
        panel(e,d,b,h,colored(color,.71f));
    }
    void hub(float s,const Axle& axle,int lod) const {
        using namespace shells;
        const auto at=[&](int i,float radius,float depth) {
            const float a=rf::pi*float(i)*.2f;
            return unit({s*(axle.side+depth),axle.height+radius*std::sin(a),axle.z+radius*std::cos(a)});
        };
        const float r=axle.radius;
        for (int i=0;i<10;++i) {
            const auto face=[&](float radius,float depth,Color col) {
                out.triangle(world(at(0,0,depth)),world(at(i,radius,depth)),
                             world(at(i+1,radius,depth)),col,right*s);
            };
            face(r*.94f,-.132f,voidBlack);
            if (lod) continue;
            panel(at(i,r*.46f,-.144f),at(i+1,r*.46f,-.144f),at(i+1,r*.46f,.028f),at(i,r*.46f,.028f),iron);
            face(r*.46f,.028f,i%3==0?oxide:rot);
            face(r*.25f,.04f,iron);
            if (i%2==0)
                out.triangle(world(at(i,r*.196f,.053f)),world(at(i,r*.119f,.053f)),
                             world(at(i+1,r*.15f,.053f)),rim,right*s);
        }
    }
    void draw(int lod) const {
        using namespace shells;
        for (const float s:{-1.f,1.f}) {
            if (hit.missing&Damage::wheel(s,1.f)) hub(s,car.front,lod);
            if (hit.missing&Damage::wheel(s,-1.f)) hub(s,car.rear,lod);
            if (hit.missing&(s>0?Damage::Left:Damage::Right)) {
                // Dark footwell, sill, jambs and a diagonal intrusion bar.
                panel({0,.16f,-.15f},{s*.83f,.16f,-.15f},{s*.83f,.16f,.38f},{0,.16f,.38f},voidBlack);
                if (lod) continue;
                block({s*.71f,.174f,-.14f},{s*.86f,.22f,.382f},iron);
                block({s*.65f,.17f,-.119f},{s*.796f,.55f,-.092f},rot);
                block({s*.65f,.17f,.344f},{s*.796f,.512f,.365f},iron);
                panel({s*.706f,.235f,-.103f},{s*.706f,.26f,-.103f},
                      {s*.706f,.469f,.356f},{s*.706f,.445f,.356f},iron);
            }
        }
        for (const float e:{-1.f,1.f}) {
            if (hit.missing&(e>0?Damage::Hood:Damage::Boot)) {
                block({-.611f,.147f,e*.47f},{.611f,.24f,e*.838f},voidBlack);
                if (!lod) {
                    for (const float s:{-1.f,1.f})
                        block({s*.53f,.21f,e*.445f},{s*.606f,.391f,e*.811f},iron);
                    if (e>0) {
                        block({-.34f,.23f,.527f},{.251f,.409f,.747f},iron);
                        block({.302f,.238f,.492f},{.49f,.342f,.61f},rubber);
                        for (int i=0;i<6;++i) {
                            const float x=-.278f+.085f*float(i);
                            block({x,.406f,.561f},{x+.042f,.426f,.716f},i==1?rot:rim);
                        }
                    } else {
                        for (int i=-2;i<=2;++i) {
                            const float x=.172f*float(i);
                            block({x,.237f,-.82f},{x+.026f,.253f,-.54f},iron);
                        }
                    }
                }
            }
            if (hit.missing&(e>0?Damage::Nose:Damage::Tail)) {
                block({-.754f,.219f,e*.793f},{.754f,.292f,e*.881f},iron);
                if (!lod) {
                    block({-.443f,.204f,e*.786f},{.443f,.422f,e*.834f},soot);
                    for (const float s:{-1.f,1.f})
                        block({s*.53f,.193f,e*.814f},{s*.593f,.31f,e*.922f},rot);
                    for (int i=-5;i<=5;++i) {
                        const float x=.074f*float(i);
                        panel({x,.296f,e*.835f},{x+.009f,.296f,e*.835f},
                              {x+.009f,.417f,e*.835f},{x,.417f,e*.835f},iron);
                    }
                }
            }
        }
    }
};

inline void storedCar(MeshBuilder& m,V3 base,float yaw,unsigned seed,int lod) {
    const auto* car=npcFor(seed);
    if (!car) { wreck(m,base,yaw,seed,lod); return; }
    const auto& mesh=lod?car->farMesh:car->nearMesh;
    const Damage hit(seed);
    const float s=std::sin(yaw),c=std::cos(yaw);
    const Exposed rig{m,*car,hit,base,{c,0,-s},{s,0,c}};
    struct Corner { V3 unit,p,n; float rust; };
    std::vector<Corner> corners;
    corners.reserve(mesh.points.size());
    const auto start=m.vertices.size();
    for (const auto& point:mesh.points) {
        const auto local=rig.unit(point.unpack());
        corners.push_back({local,rig.world(local),{},hit.corrosion(local)});
    }
    struct Cut { const PackedFace* face; unsigned off; };
    std::vector<Cut> kept;
    kept.reserve(mesh.faces.size());
    for (const auto& f:mesh.faces) {
        auto &a=corners[f.i],&b=corners[f.j],&d=corners[f.k];
        const auto kind=Surface(f.kind);
        unsigned off=0;
        if (lod || kind==Surface::Tire || kind==Surface::Rim) {
            if (hit.removed(kind,(a.unit+b.unit+d.unit)/3.f)) continue;
        } else {
            off=unsigned(hit.removed(kind,a.unit)) | (unsigned(hit.removed(kind,b.unit))<<1u)
                | (unsigned(hit.removed(kind,d.unit))<<2u);
            if (off==7u) continue;
        }
        const auto n=rf::cross(b.p-a.p,d.p-a.p);
        if (rf::dot(n,n)<1.e-14f) continue;
        a.n=a.n+n; b.n=b.n+n; d.n=d.n+n;
        kept.push_back({&f,off});
    }
    for (auto& vertex:corners)
        if (rf::dot(vertex.n,vertex.n)>1.e-12f) vertex.n=rf::normalized(vertex.n);
    unsigned chips=0;
    float closest=.35f;
    V3 tag{},tagNormal{};
    unsigned shatters=0;
    for (const auto& cut:kept) {
        const auto& f=*cut.face;
        const auto &a=corners[f.i],&b=corners[f.j],&d=corners[f.k];
        const auto plane=rf::cross(b.p-a.p,d.p-a.p);
        const float area=rf::length(plane);
        const auto normal=plane/area;
        const auto kind=Surface(f.kind);
        if (cut.off) {
            // Clip only the boundary triangles. Bisection in the rest pose
            // keeps adjacent faces joined even across a bent door opening.
            const Corner* pts[]{&a,&b,&d};
            V3 poly[4]{},edge[2]{};
            unsigned count=0,line=0;
            for (unsigned j=0;j<3;++j) {
                const auto& from=*pts[j];
                const auto& to=*pts[(j+1u)%3u];
                const bool lost=(cut.off & (1u<<j))!=0;
                if (!lost) poly[count++]=from.p;
                if (lost==bool(cut.off & (1u<<((j+1u)%3u)))) continue;
                float lo=0,hi=1;
                for (int step=0;step<9;++step) {
                    const float u=(lo+hi)*.5f;
                    if (hit.removed(kind,rf::mix(from.unit,to.unit,u))==lost) lo=u;
                    else hi=u;
                }
                edge[line++]=poly[count++]=rf::mix(from.p,to.p,(lo+hi)*.5f);
            }
            const auto tint=hit.weather(f,(a.unit+b.unit+d.unit)/3.f,(a.rust+b.rust+d.rust)/3.f);
            for (unsigned j=2;j<count;++j) m.triangle(poly[0],poly[j-1],poly[j],tint,normal);
            if (kind!=Surface::Glass) {
                const auto inward=normal*.021f;
                m.quad(edge[0],edge[1],edge[1]-inward,edge[0]-inward,hit.pick(522u+f.j)>.62f?shells::rot:shells::iron);
            }
            continue;
        }
        for (const auto* t:{&a,&b,&d}) {
            const auto n=rf::dot(normal,t->n)>.718f?t->n:normal;
            m.vertices.push_back({t->p,n,hit.weather(f,t->unit,t->rust),0.f,0.f});
        }
        if (!lod && kind==Surface::Glass) {
            // Seat the lot ticket against a surviving sloped front pane.
            const auto v=(a.unit+b.unit+d.unit)/3.f;
            const auto n=rf::dot(normal,rig.front)>0?normal:normal*(-1.f);
            const float distance=rf::length(v-V3{.30f,.747f,.335f});
            if (distance<closest && rf::dot(n,rig.front)>.43f && n.y>.15f && std::abs(rf::dot(n,rig.right))<.38f) {
                closest=distance; tag=(a.p+b.p+d.p)/3.f; tagNormal=n;
            }
            if (area>.012f && shatters<4 && hit.pick(239u+f.i)<.057f) {
                ++shatters;
                const auto middle=(a.p+b.p+d.p)/3.f+normal*.003f;
                for (V3 target:{a.p,b.p,d.p,(a.p+b.p)*.5f,(b.p+d.p)*.5f,(d.p+a.p)*.5f}) {
                    const auto e=target+normal*.003f;
                    const auto w=rf::cross(normal,e-middle)*.022f;
                    const auto kink=rf::mix(middle,e,.55f)+w*3.f;
                    m.quad(middle,middle+w,kink+w,kink,shells::shard,normal);
                    m.triangle(kink,kink+w,e,shells::shard,normal);
                }
            }
        }
        if (lod || kind!=Surface::Paint || area<.0055f || chips>=106u) continue;
        const auto rust=(a.rust+b.rust+d.rust)/3.f;
        if (rust<.561f || hit.pick(321u+f.i)>.79f) continue;
        ++chips;
        const auto mid=(a.p+b.p+d.p)/3.f+normal*.0027f;
        const auto delta=b.p-a.p, run=d.p-a.p;
        const auto at=[&](float x,float y){return mid+delta*x+run*y;};
        const float span=.39f+.61f*hit.pick(f.j+1319u);
        const auto spot=[&](float x,float y){return at(x*span,y*span);};
        m.quad(spot(-.215f,-.033f),spot(.133f,-.137f),spot(.197f,.019f),spot(-.18f,.095f),
               shells::rot,normal);
        m.triangle(spot(-.215f,-.033f),spot(.133f,-.137f),spot(-.125f,-.123f),shells::oxide,normal);
        m.triangle(spot(-.18f,.095f),spot(.155f,.03f),spot(-.09f,.179f),shells::oxide,normal);
        m.triangle(at(.213f,-.21f),at(.294f,-.155f),at(.352f,-.211f),shells::rot,normal);
        m.triangle(at(-.211f,.211f),at(-.147f,.261f),at(-.239f,.252f),shells::iron,normal);
    }
    if (closest<.35f && hit.pick(139)<.76f) {
        const auto x=rf::normalized(rf::cross(shells::up,tagNormal));
        const auto y=rf::cross(tagNormal,x);
        const auto t=tag+tagNormal*.012f;
        const auto label=[&](float u,float v){return t+x*u+y*v;};
        m.quad(label(-.103f,-.056f),label(.103f,-.056f),label(.103f,.056f),label(-.103f,.056f),
               hit.pick(267)>.4f?Color{.815f,.545f,.089f}:shells::chalk,tagNormal);
        const shells::Build mark{m,{},{1,0,0},{0,0,1},seed,lod,shells::shapes[0],{},0,0,0,0};
        mark.lotTag(label(-.084f,-.039f)+tagNormal*.002f,x*.063f,y*.078f,tagNormal,shells::soot);
    }
    rig.draw(lod);
    // Settle after removal, even when every wheel on one axle is gone.
    float floor=base.y+car->size.y;
    for (auto i=start;i<m.vertices.size();++i) floor=std::min(floor,m.vertices[i].p.y);
    for (auto i=start;i<m.vertices.size();++i) m.vertices[i].p.y+=base.y-floor;
}
} // namespace relay::scenery::salvage
