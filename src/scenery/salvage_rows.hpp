#pragma once

#include "art.hpp"
#include "city/salvage_sites.hpp"
#include "salvage_npc.hpp"
#include <array>

namespace relay::scenery::salvage {
using salvage_sites::Site;

struct Slot {
    V3 base;
    float angle;
    unsigned seed;
    bool rack;
    float width() const {
        if (auto* model=npcFor(seed)) return model->size.x;
        return 1.71f;
    }
    float length() const {
        if (auto* model=npcFor(seed)) return model->size.z;
        return 4.27f*shells::silhouette(seed).lengthScale;
    }
    float height() const {
        const auto top=seed+(rack?99u:0u);
        const auto* model=npcFor(top);
        return (rack?1.87f:0.f)+(model?model->size.y:wreckHeight(top));
    }
};
inline constexpr unsigned patterns=16;
using Row=std::array<Slot,6>;
inline Row row(unsigned pattern) {
    Row cars{};
    for (unsigned i=0;i<cars.size();++i) {
        const unsigned seed=0x70f372du+pattern*247109u+i*46279u;
        const bool rack=(pattern%4u==1u && i<4u) || (pattern%4u==3u && i>=2u) ||
                        (pattern%4u==2u && (i==0u || i==5u));
        const float side=random01(seed+1u)<.47f?-1.f:1.f;
        const float angle=side*rf::pi*.5f+(random01(seed+2u)-.5f)*(rack?.046f:.21f);
        cars[i]={{(random01(seed+3u)-.5f)*(rack?.12f:.46f),0.f,
            2.85f*(float(i)-2.5f)+(random01(seed+5u)-.5f)*.16f},angle,seed,rack};
    }
    return cars;
}

// Floor debris is part of the near row, never a separate draw or physics
// object. Pieces stay within their slot so tyre paths are still predictable.
inline void debris(MeshBuilder& m,const Slot& car) {
    const auto pick=[&](unsigned i){ return random01(car.seed+6311u*i); };
    const float end=std::sin(car.angle);
    const auto p=car.base+V3{end*1.77f,.028f,.7f*pick(11)-.35f};
    // Weathered oil patches from stripped engine bays.
    if (pick(4)>.29f) {
        const auto edge=[&](int i) {
            const float a=rf::pi*float(i)*.125f;
            const float k=.43f+.56f*pick(101u+unsigned(i%16));
            return p+V3{.68f*std::cos(a)*k,0,.94f*std::sin(a)*k};
        };
        const Color oil=colored(Color{.067f,.058f,.047f},.65f+.81f*pick(8));
        for (int j=0;j<16;++j) m.triangle(p,edge(j+1),edge(j),oil,shells::up);
    }
    const float side=pick(3)<.5f?1.f:-1.f;
    for (unsigned j=0;j<14u;++j) {
        const unsigned id=181u+j*4u;
        const V3 t=car.base+V3{(pick(id)-.5f)*3.35f,.036f,side*(.91f+.25f*pick(id+1u))};
        const V3 v{.034f+.097f*pick(id+2u),.008f,.123f*pick(id+3u)-.067f};
        const V3 w{v.z,.022f,-v.x};
        m.triangle(t,t+v,t+w*.59f,j%3u==0?shells::shard:j%2u?shells::iron:shells::oxide,shells::up);
    }
    // A discarded wheel face lying in the gap between the rows.
    if (!car.rack && pick(1)>.61f) {
        const auto c=car.base+V3{-end*1.54f,0,side*1.068f};
        const auto q=[&](int j,float r,float h) {
            const float a=rf::pi*float(j)/6.f;
            return c+V3{r*std::cos(a),h,r*std::sin(a)};
        };
        for (int j=0;j<12;++j) {
            const auto v=q(j,.193f,.103f),w=q(j+1,.193f,.103f);
            m.quad(v,w,q(j+1,.194f,.012f),q(j,.194f,.012f),shells::iron,v-c);
            m.quad(v,w,q(j+1,.159f,.096f),q(j,.159f,.096f),shells::rim,shells::up);
            m.triangle(c+V3{0,.052f,0},q(j,.159f,.096f),q(j+1,.159f,.096f),
                       j%2?shells::soot:shells::iron,shells::up);
        }
    }
}

// A two-level steel cradle carries the upper car even if the lower one is
// missing a roof or wheels. Its position and silhouette stay fixed at both LODs.
inline Mesh rowMesh(const Row& cars,const Mesh& cube,int lod) {
    MeshBuilder m;
    m.vertices.reserve(npcFleet().empty()?(lod?5600:45200):(lod?28000:142000));
    constexpr Color steel{.203f,.177f,.141f},rust{.374f,.143f,.053f},safety{.872f,.442f,.043f};
    for (const auto& car:cars) {
        const V3 p=car.base;
        storedCar(m,p,car.angle,car.seed,lod);
        if (!lod) debris(m,car);
        if (!car.rack) continue;
        for (const float side:{-1.f,1.f}) {
            for (const float end:{-1.f,1.f}) {
                const auto foot=p+V3{end*1.63f,0,side*1.16f};
                m.box(cube,foot+V3{0,.965f,0},{.11f,1.93f,.11f},rust);
                if (!lod) {
                    m.box(cube,foot+V3{0,.042f,0},{.27f,.084f,.22f},steel);
                    m.box(cube,foot+V3{0,1.45f,0},{.12f,.18f,.12f},safety);
                }
            }
            if (!lod) {
                m.beam(cube,p+V3{-1.63f,.17f,side*1.16f},p+V3{1.63f,1.73f,side*1.16f},.069f,.069f,steel);
                m.box(cube,p+V3{0,1.84f,side*1.09f},{4.57f,.17f,.1f},rust);
            }
        }
        m.box(cube,p+V3{0,1.80f,0},{4.56f,.14f,2.25f},steel);
        storedCar(m,p+V3{0,1.87f,0},-car.angle,car.seed+99u,lod);
    }
    return std::move(m.vertices);
}

template<class Place>
void inventory(const Site& yard,Place place) {
    // Eight back-to-back rows, split by a broad central lane and two
    // cross aisles. Leave one pair open for the scale house and workshop.
    constexpr std::array<float,4> bands{-40.7f,-15.6f,15.6f,40.7f};
    for (unsigned band=0;band<bands.size();++band) for (unsigned i=0;i<8;++i) {
        if (band==1 && i<2) continue;
        const unsigned id=8u*band+i;
        const float shift=!yard.harbor && i>=2 ? (band%2u?-.49f:.49f) : 0.f;
        const float x=6.f+float(i/2u)*16.f+float(i%2u)*5.56f+shift;
        // The low two bits determine rack placement. Offset the other
        // bits so each site cycles through all sixteen vehicle batches.
        const unsigned pattern=(id*(yard.harbor?7u:11u)+band*(yard.harbor?3u:7u)+yard.seed)%patterns;
        const float turn=random01(yard.seed+id*173u)<.5f?0.f:rf::pi;
        place(pattern,yard.at(x,0,bands[band]),turn);
    }
}

template<class A>
void collisions(A& a,const Row& cars,V3 anchor,float yaw) {
    const auto pose=objectBasis(anchor,yaw);
    for (const auto& car:cars) {
        const float height=car.height();
        const auto center=rf::transformPoint(pose,car.base)+V3{0,height*.5f,0};
        if (car.rack) a.obstacle(center,{4.55f,height,2.39f});
        else a.obstacle(center,{car.width(),height,car.length()},yaw+car.angle);
    }
}

// Store one indexed mesh per variation and tier for the whole city. Each
// group has its own bounds so a passing driver only requests nearby rows.
inline void buildInventory(Art& a) {
    std::array<StaticBatch,patterns> rows{};
    for (const auto& yard:salvage_sites::yards) inventory(yard,[&](unsigned pattern,V3 anchor,float yaw) {
        auto& source=rows[pattern];
        const auto cars=row(pattern);
        if (!source.mesh.value) {
            const auto create=[&](int lod) {
                auto indexed=gfx::indexTriangleSoup(rowMesh(cars,a.box,lod));
                return a.uploadToRenderer([&](auto& renderer) {
                    if (a.deferred && !lod)
                        return renderer.stageIndexedMesh(std::move(indexed.vertices),std::move(indexed.indices));
                    return renderer.createIndexedMesh(indexed.vertices,indexed.indices);
                });
            };
            source.mesh=create(0);
            source.coarse=create(1);
            source.streamed=bool(a.deferred);
            source.material.roughness=.69f;
            source.material.metallic=.22f;
            source.material.doubleSided=true;
            source.halfExtent={2.75f,1.9f,8.65f};
            source.fineRange=npcFleet().empty()?61.f:36.f;
            source.detailRange=365.f;
            source.layer=SceneryLayer::Main;
        }
        auto batch=source;
        batch.model=objectBasis(anchor,yaw);
        batch.center=anchor+V3{0,1.9f,0};
        const float faded=.83f+.17f*random01(unsigned(anchor.x+4500.f)*539u+unsigned(anchor.z+4500.f));
        batch.material.albedo={faded,faded,faded,1.f};
        a.art.batches.push_back(batch);
        collisions(a,cars,anchor,yaw);
    });
}
} // namespace relay::scenery::salvage
