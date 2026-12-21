#include "coastal_landscape.hpp"

namespace relay::scenery {

bool coastalPalm(Art& art,V3 base,float height,unsigned seed) {
    if (art.elevatedRoads && art.elevatedRoads->reserves(base,height*.64f+.45f)) return false;
    // Keep both parts on the same spatial key and LOD bounds. A tree must
    // never switch its crown independently of the trunk beneath it.
    constexpr float cell=53.f;

    constexpr V3 up{0,1,0};
    const float bearing=random01(seed)*rf::pi*2.f;
    const V3 lean{std::cos(bearing),0,std::sin(bearing)};
    const float bend=rf::mix(.045f,.135f,random01(seed+89u));
    const auto spine=[&](float t) { return base+(up*t+lean*bend*t*t)*height; };
    // Mature trunks lengthen much more than they widen. Keep an avenue
    // palm's footprint in its existing tree grate.
    const float girth=std::min(height,6.1f);
    const auto crownBase=spine(1.f)-up*(height*.31f);
    const float trunkRadius=girth*.06f+height*bend*.25f;
    if (!art.spanFits(base,spine(1.f),trunkRadius) ||
        !art.fixtureFits(crownBase,height*.45f,height*.62f)) return false;
    art.reserveSpan(base,spine(1.f),trunkRadius);
    art.reserveFixture(crownBase,height*.45f,height*.62f);
    auto& trees=art.palms[{int(std::floor(base.x/cell)),int(std::floor(base.z/cell))}];
    const auto radial=[](float turn) { return V3{std::cos(turn),0,std::sin(turn)}; };
    const auto trunk=[&](unsigned ring,unsigned side) {
        const float t=float(ring)/14.f,azimuth=float(side)/10.f*rf::pi*2.f;
        const auto n=radial(azimuth);
        const float root=.064f*(1.f-t)*(1.f-t);
        const float radius=girth*(.041f+root*.22f)*(1.f-.52f*t)+.011f*float(ring%2u);
        const float tint=rf::mix(.65f,.91f,random01(seed+ring*991u))*(.72f+.28f*smooth(t*4.f));
        const auto normal=rf::normalized(n-up*(2.f*bend*t*rf::dot(n,lean)));
        return gfx::Vertex{spine(t)+n*radius,normal,colored({.77f,.68f,.53f,1},tint),float(side)/5.f,t*height*.38f};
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
    art.obstacle(spine(.27f),{girth*.084f,height*.54f,girth*.084f});

    const auto crown=spine(1.f);
    trees.bark.box(art.bevel,crown-up*girth*.025f,{girth*.079f,girth*.137f,girth*.079f},
        {.66f,.59f,.39f,1});
    auto& canopy=trees.leaves;
    const unsigned count=13u+seed%5u;
    for (unsigned frond=0;frond<count;++frond) {
        const float around=bearing+float(frond)*2.399963f+.31f*(random01(seed+frond*69u)-.5f);
        const V3 outward=radial(around),side=rf::cross(outward,up);
        const float age=1.f-float(frond)/float(count-1u);
        // Vertical new leaves open out into long arches. Older hanging
        // leaves can be more than half brown close to the break point.
        const float length=std::min(height,6.45f)*rf::mix(.31f,.49f,random01(seed+117u+frond*613u))*
            (.62f+.38f*smooth(age/.39f));
        const float droop=rf::mix(.80f,1.52f,random01(seed+681u+frond*157u));
        // A crown carries a skirt of old leaves and taller new growth.
        // The near mesh and the skyline ribbon share every rib sample.
        const float lift=rf::mix(1.34f,.19f,smooth(age))+.11f*(random01(seed+frond*223u)-.5f);
        const float twist=.36f*(random01(seed+frond*97u)-.5f);
        const auto rib=[&](float t) {
            return crown+(outward*t+side*(twist*t*t)+up*(lift*t-droop*t*t*t*.67f))*length;
        };
        const float dry=smooth((age-.72f)/.28f)*random01(seed+frond*1571u);
        const Color green=colored({.36f+.18f*age+.33f*dry,.70f-.18f*age-.21f*dry,.18f-.08f*dry,1},
            .73f+random01(seed+frond*41u)*.36f);
        // All seeded fronds survive at distance. Replace individual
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
        const unsigned leaflets=17u+(seed+frond)%6u;
        for (unsigned segment=0;segment<leaflets;++segment) {
            const float s=float(segment)/float(leaflets),t=float(segment+1u)/float(leaflets);
            const float fan=std::sin((s+t)*.5f*rf::pi)*length*.242f*(1.f-s*.34f);
            const auto inner=rib(s),outer=rib(t);
            for (float polarity:{-1.f,1.f}) {
                const unsigned key=seed+frond*911u+segment*127u+(polarity>0?53u:0u);
                // Occasional snapped leaflets open gaps in the older skirt.
                const bool broken=random01(key+41u)<.13f*age;
                const float span=fan*rf::mix(.74f,1.10f,random01(key))*(broken?.29f:1.f);
                const float fall=rf::mix(.27f,.67f,random01(key+5u))+.23f*age;
                const float lean=.12f+.17f*random01(key+12u);
                const auto tip=outer+(side*polarity-up*fall+outward*lean)*span;
                const auto split=rf::mix(inner,tip,.61f)-outward*(length*.015f)+up*(span*.099f);
                const auto normal=rf::normalized(rf::cross(side-up*(fall*polarity),outer-inner));
                const auto draw=[&](V3 p,V3 q,V3 r,Color tint) {
                    if (rf::dot(rf::cross(q-p,r-p),normal)<0.f) std::swap(q,r);
                    canopy.triangle(p,q,r,tint,normal,{.0f,s},{.48f,t},{1.f,t});
                };
                const float exposure=.72f+.28f*smooth(t*2.7f);
                draw(inner,split,tip,colored(green,exposure*(.82f+.15f*random01(key+17u))));
                draw(inner,tip,outer,colored(green,exposure*(.92f+.20f*random01(key+31u))));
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
            if (slot==Foliage) {
                material.doubleSided=true;
                material.sheen=.038f;
                material.subsurface=.097f;
                material.thinTransmission=.075f;
            }
            art.batches.push_back({fine,material,(low+high)*.5f,(high-low)*.5f,coarse,
                0.f,SceneryLayer::Main,ReflectiveSurface::None,165.f});
        };
        publish(Bark,trees.bark,trees.farBark);
        publish(Foliage,trees.leaves,trees.farLeaves);
    }
}

} // namespace relay::scenery
