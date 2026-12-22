#include "city/port.hpp"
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
    // Tile the tidal basin so distant water and pier faces cull independently.
    // The overlap is buried below dry land and prevents cracks at the seawall.
    for (const auto& r:port::coast) {
        const int rows=int(std::ceil((r.north-r.south)/64.f));
        const int columns=int(std::ceil((port::westLimit-std::min(r.top,r.bottom))/86.f));
        const auto sea=[&](int row,int column) {
            const float z=rf::mix(r.north,r.south,float(row)/rows);
            const float x=rf::mix(port::edge(r,z)-5.f,port::westLimit,float(column)/columns);
            return surfaceVertex({x,CityLayout::waterLevel,z},{.57f,.83f,.89f,1},.124f);
        };
        for (int j=0;j<rows;++j) for (int i=0;i<columns;++i) {
            mesh.smoothQuad(sea(j,i),sea(j,i+1),sea(j+1,i+1),sea(j+1,i));
            if (i%4==3 || i==columns-1) art.flush();
        }
    }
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
            const float length=std::cos(arc),width=std::sin(arc);
            const float rim=radius*pool.rim(length,width);
            auto p=pool.position+pool.forward*(length*rim*pool.length)+pool.side*(width*rim*pool.width);
            const float depth=pool.basin(radius);
            p.y=art.pavingGrid.elevation(city,p)+.021f+pool.depth*depth*.46f;
            return surfaceVertex(p,{rf::mix(.93f,.67f,depth),rf::mix(.947f,.72f,depth),
                rf::mix(.965f,.772f,depth),1.f},.44f);
        };
        auto& water=art.bucket[StandingWater];
        const auto centerVertex=at(0.f,0.f);
        constexpr unsigned sides=16u;
        for (unsigned i=0;i<sides;++i) {
            const float a=float(i)*2.f*rf::pi/float(sides),b=float((i+1u)%sides)*2.f*rf::pi/float(sides);
            const auto inner=at(a,.65f),next=at(b,.65f);
            water.triangle(centerVertex.p,inner.p,next.p,inner.c,{0,1,0},
                {centerVertex.u,centerVertex.v},{inner.u,inner.v},{next.u,next.v});
            water.smoothQuad(inner,at(a,1.f),at(b,1.f),next);
        }
        art.flush();
    }
}

} // namespace relay::scenery
