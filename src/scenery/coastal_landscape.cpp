#include "coastal_landscape.hpp"

namespace relay::scenery {

bool coastalPalm(Art& art,V3 base,float height,unsigned seed) {
    if (art.elevatedRoads && art.elevatedRoads->reserves(base,height*.64f+.45f)) return false;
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
        art.bucket[Bark].smoothQuad(trunk(ring,side),trunk(ring+1u,side),
            trunk(ring+1u,side+1u),trunk(ring,side+1u));
    art.obstacle(base+(up*.27f+lean*.019f)*height,{height*.095f,height*.54f,height*.095f});

    const auto crown=spine(1.f);
    art.rounded(Bark,crown-up*height*.025f,{height*.079f,height*.137f,height*.079f},
        {.66f,.59f,.39f,1});
    auto& canopy=art.bucket[Foliage];
    for (unsigned frond=0;frond<12u;++frond) {
        const float around=bearing+float(frond)*2.399963f;
        const V3 outward=radial(around),side=rf::cross(outward,up);
        const float length=height*rf::mix(.31f,.54f,random01(seed+117u+frond*613u));
        const float droop=rf::mix(.80f,1.52f,random01(seed+681u+frond*157u));
        const float lift=frond<5u?.46f:.64f;
        const auto rib=[&](float t) {
            return crown+(outward*t+up*(lift*t-droop*t*t*t*.67f))*length;
        };
        const Color green=colored({.48f,.65f,.34f,1},.75f+random01(seed+frond*41u)*.31f);
        for (unsigned segment=0;segment<10u;++segment) {
            const float s=float(segment)/10.f,t=float(segment+1u)/10.f;
            const float fan=std::sin((s+.065f)*rf::pi)*length*.242f*(1.f-s*.34f);
            const auto inner=rib(s),outer=rib(t);
            const auto normal=rf::normalized(rf::cross(side,outer-inner));
            for (float polarity:{-1.f,1.f}) {
                const auto tip=outer+side*(fan*polarity)-up*fan*.27f;
                const auto split=rf::mix(inner,outer,.51f)+side*(fan*.49f*polarity)-up*fan*.097f;
                const auto draw=[&](V3 p,V3 q,V3 r,Color tint) {
                    if (rf::dot(rf::cross(q-p,r-p),normal)<0.f) std::swap(q,r);
                    canopy.triangle(p,q,r,tint,normal,{.0f,s},{.48f,t},{1.f,t});
                };
                draw(inner,split,tip,colored(green,.91f));
                draw(inner,tip,outer,green);
            }
        }
    }
    return true;
}

} // namespace relay::scenery
