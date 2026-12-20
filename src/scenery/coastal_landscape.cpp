#include "coastal_landscape.hpp"

namespace relay::scenery {

bool coastalPalm(Art& art,V3 base,float height,unsigned seed) {
    if (art.elevatedRoads && art.elevatedRoads->reserves(base,height*.64f+.45f)) return false;
    // Keep both parts on the same spatial key and LOD bounds. A tree must
    // never switch its crown independently of the trunk beneath it.
    constexpr float cell=53.f;
    auto& trees=art.palms[{int(std::floor(base.x/cell)),int(std::floor(base.z/cell))}];
    constexpr V3 up{0,1,0};
    const float bearing=random01(seed)*rf::pi*2.f;
    const V3 lean{std::cos(bearing),0,std::sin(bearing)};
    const auto spine=[&](float t) { return base+(up*t+lean*.145f*t*t)*height; };
    const auto radial=[](float turn) { return V3{std::cos(turn),0,std::sin(turn)}; };
    const auto trunk=[&](unsigned ring,unsigned side) {
        const float t=float(ring)/14.f,azimuth=float(side)/10.f*rf::pi*2.f;
        const auto n=radial(azimuth);
        const float root=.064f*(1.f-t)*(1.f-t);
        const float radius=height*(.046f+root*.26f)*(1.f-.56f*t)+.014f*float(ring%2u);
        const float tint=rf::mix(.66f,.90f,random01(seed+ring*991u));
        return gfx::Vertex{spine(t)+n*radius,n,colored({.77f,.68f,.53f,1},tint),float(side)/5.f,t*height*.38f};
    };
    for (unsigned ring=0;ring<14u;++ring) for (unsigned side=0;side<10u;++side)
        trees.bark.smoothQuad(trunk(ring,side),trunk(ring+1u,side),
            trunk(ring+1u,side+1u),trunk(ring,side+1u));
    // Reuse the full-resolution ring samples, retaining the bent stem,
    // taper and colour variation at a fraction of the original face count.
    constexpr std::array rings{0u,3u,8u,14u};
    for (unsigned i=1;i<rings.size();++i) for (unsigned side=0;side<10u;side+=2u)
        trees.farBark.smoothQuad(trunk(rings[i-1u],side),trunk(rings[i],side),
            trunk(rings[i],side+2u),trunk(rings[i-1u],side+2u));
    art.obstacle(base+(up*.27f+lean*.019f)*height,{height*.095f,height*.54f,height*.095f});

    const auto crown=spine(1.f);
    trees.bark.box(art.bevel,crown-up*height*.025f,{height*.079f,height*.137f,height*.079f},
        {.66f,.59f,.39f,1});
    auto& canopy=trees.leaves;
    for (unsigned frond=0;frond<12u;++frond) {
        const float around=bearing+float(frond)*2.399963f;
        const V3 outward=radial(around),side=rf::cross(outward,up);
        const float length=height*rf::mix(.31f,.54f,random01(seed+117u+frond*613u));
        const float droop=rf::mix(.80f,1.52f,random01(seed+681u+frond*157u));
        // A crown carries a skirt of old leaves and taller new growth.
        // The near mesh and the skyline ribbon share every rib sample.
        const float age=1.f-float(frond)/11.f;
        const float lift=rf::mix(.81f,.25f,age)+.11f*(random01(seed+frond*223u)-.5f);
        const auto rib=[&](float t) {
            return crown+(outward*t+up*(lift*t-droop*t*t*t*.67f))*length;
        };
        const Color green=colored({.55f+.31f*age,.83f-.15f*age,.32f-.054f*age,1},
            .76f+random01(seed+frond*41u)*.32f);
        // All twelve seeded fronds survive at distance. Replace individual
        // leaflets with a bent ribbon through the same root, arch and tip.
        const auto ribbon=[&](float t,float sign) {
            const float width=std::sin(t*rf::pi)*length*.133f*(1.f-t*.34f);
            return rib(t)+side*(sign*width)-up*(width*.18f);
        };
        const auto l=ribbon(.33f,-1.f),r=ribbon(.33f,1.f);
        const auto u=ribbon(.70f,-1.f),v=ribbon(.70f,1.f);
        trees.farLeaves.triangle(crown,l,r,green,up,{.5f,0},{0,.33f},{1,.33f});
        trees.farLeaves.triangle(l,u,r,green,up,{0,.33f},{0,.70f},{1,.33f});
        trees.farLeaves.triangle(r,u,v,green,up,{1,.33f},{0,.70f},{1,.70f});
        trees.farLeaves.triangle(u,rib(1.f),v,green,up,{0,.70f},{.5f,1},{1,.70f});
        for (unsigned segment=0;segment<10u;++segment) {
            const float s=float(segment)/10.f,t=float(segment+1u)/10.f;
            const float fan=std::sin((s+.065f)*rf::pi)*length*.242f*(1.f-s*.34f);
            const auto inner=rib(s),outer=rib(t);
            for (float polarity:{-1.f,1.f}) {
                const unsigned key=seed+frond*911u+segment*127u+(polarity>0?53u:0u);
                const float span=fan*rf::mix(.74f,1.10f,random01(key));
                const float fall=rf::mix(.27f,.67f,random01(key+5u))+.23f*age;
                const auto tip=outer+(side*polarity-up*fall+outward*.18f)*span;
                const auto split=rf::mix(inner,tip,.61f)-outward*(length*.038f)+up*(span*.099f);
                const auto normal=rf::normalized(rf::cross(side-up*(fall*polarity),outer-inner));
                const auto draw=[&](V3 p,V3 q,V3 r,Color tint) {
                    if (rf::dot(rf::cross(q-p,r-p),normal)<0.f) std::swap(q,r);
                    canopy.triangle(p,q,r,tint,normal,{.0f,s},{.48f,t},{1.f,t});
                };
                draw(inner,split,tip,colored(green,.82f+.15f*random01(key+17u)));
                draw(inner,tip,outer,colored(green,.92f+.20f*random01(key+31u)));
            }
        }
    }
    return true;
}

void Art::finishPalms() {
    while (!palms.empty()) {
        if (loadHeartbeat) loadHeartbeat();
        auto entry=palms.extract(palms.begin());
        auto& trees=entry.mapped();
        auto [low,high]=limits(trees.bark.vertices);
        for (const auto* part:{&trees.leaves,&trees.farLeaves,&trees.farBark}) {
            const auto [a,b]=limits(part->vertices);
            low={std::min(low.x,a.x),std::min(low.y,a.y),std::min(low.z,a.z)};
            high={std::max(high.x,b.x),std::max(high.y,b.y),std::max(high.z,b.z)};
        }
        const auto publish=[&](Finish slot,MeshBuilder& detail,MeshBuilder& proxy) {
            const auto full=gfx::indexTriangleSoup(detail.vertices);
            const auto distant=gfx::indexTriangleSoup(proxy.vertices);
            const auto fine=uploadToRenderer([&](auto& device) {
                return device.createIndexedMesh(full.vertices,full.indices);
            });
            const auto coarse=uploadToRenderer([&](auto& device) {
                return device.createIndexedMesh(distant.vertices,distant.indices);
            });
            auto material=finish[slot];
            // Fronds have no thickness. Their undersides must survive
            // backface culling in the road camera and the reflection view.
            if (slot==Foliage) material.doubleSided=true;
            art.batches.push_back({fine,material,(low+high)*.5f,(high-low)*.5f,coarse,
                0.f,SceneryLayer::Main,ReflectiveSurface::None,165.f});
        };
        publish(Bark,trees.bark,trees.farBark);
        publish(Foliage,trees.leaves,trees.farLeaves);
    }
}

} // namespace relay::scenery
