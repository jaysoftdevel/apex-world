#include "roads.hpp"

namespace relay::scenery {

void waterways(Art& art,const CityLayout& city) {
    const auto& river=city.river();
    const auto bank=[&](std::size_t i,float across) {
        const V3 p=city.riverBank(i,across);
        const float bed=smooth((std::abs(across)-.54f)/.46f);
        return surfaceVertex(p,{rf::mix(.50f,.91f,bed),rf::mix(.68f,.85f,bed),rf::mix(.79f,.64f,bed),1},.124f);
    };
    auto& mesh=art.bucket[HarborWater];
    for (std::size_t i=1;i<river.size();++i) {
        for (int j=0;j<12;++j) {
            const float a=-1.f+float(j)/6.f,b=-1.f+float(j+1)/6.f;
            mesh.smoothQuad(bank(i-1,a),bank(i,a),bank(i,b),bank(i-1,b));
        }
        if (i%5u==0u) art.flush();
    }
    art.flush();
    const auto& lake=city.lake();
    V3 center{};
    for (V3 p:lake) center+=p;
    center=center/float(lake.size());
    for (std::size_t i=0;i<lake.size();++i) {
        const auto a=lake[i], b=lake[(i+1)%lake.size()];
        const int slices=int(std::ceil(rf::flatDistance(a,b)/5.8f));
        const auto ring=[&](int along,int radial) {
            constexpr int rings=22;
            const V3 p=rf::mix(center,rf::mix(a,b,float(along)/float(slices)),float(radial)/rings);
            const float fade=smooth((float(radial)/rings-.74f)/.26f);
            return surfaceVertex(p,{.48f+.23f*fade,.71f+.08f*fade,.77f-.10f*fade,1},.124f);
        };
        for (int radius=0;radius<22;++radius)
            for (int slice=0;slice<slices;++slice)
                mesh.smoothQuad(ring(slice,radius),ring(slice,radius+1),ring(slice+1,radius+1),ring(slice+1,radius));
        art.flush();
    }

    for (const auto& pool:city.pools()) {
        const auto at=[&](float arc,float radius) {
            auto p=pool.position+pool.forward*(std::cos(arc)*radius*pool.length)+pool.side*(std::sin(arc)*radius*pool.width);
            p.y=art.pavingGrid.elevation(city,p)+.032f+pool.depth*(1.f-radius)*.40f;
            return surfaceVertex(p,{.68f+radius*.18f,.73f+radius*.13f,.77f+radius*.086f,1.f},.44f);
        };
        for (int i=0;i<10;++i) {
            const float a=float(i)*.2f*rf::pi,b=float(i+1)*.2f*rf::pi;
            auto& m=art.bucket[StandingWater];
            m.smoothQuad(at(a,0.f),at(a,.54f),at(b,.54f),at(b,0.f));
            m.smoothQuad(at(a,.54f),at(a,1.f),at(b,1.f),at(b,.54f));
        }
        art.flush();
    }
}

} // namespace relay::scenery
