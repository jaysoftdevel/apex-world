#include "paving_material.hpp"
#include "art.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace relay::scenery {
namespace {
struct Grain {
    float cover{},mineral{},tilt{};
};

// Scatter irregular, slightly flattened chips. Search both sides of each
// cell boundary so stones that straddle the wrap are never cut in half.
Grain crushedStone(float u,float v,int cells,uint32_t seed) {
    const float x=u*float(cells),y=v*float(cells);
    const int ix=int(std::floor(x-.5f)),iy=int(std::floor(y-.5f));
    Grain nearest;
    for (int j=iy;j<=iy+1;++j) for (int i=ix;i<=ix+1;++i) {
        const auto key=seed+uint32_t((i+cells)%cells)*747796405u+uint32_t((j+cells)%cells)*2891336453u;
        const float dx=x-float(i)-.23f-.54f*random01(key);
        const float dy=y-float(j)-.23f-.54f*random01(key+41u);
        const float tilt=random01(key+71u)-.5f;
        const float ax=dx+tilt*dy,ay=dy-tilt*dx;
        const float radius=.19f+.27f*random01(key+137u);
        const float q=(ax*ax+ay*ay*(.83f+random01(key+79u))+.52f*std::abs(ax*ay))/(radius*radius);
        const float cover=1.f-smooth((q-.26f)*1.32f);
        if (cover>nearest.cover) nearest={cover,random01(key+173u),tilt};
    }
    return nearest;
}

struct MixSample {
    V3 srgb;
    float height,roughness,occlusion,retention;
};

MixSample materialSample(PavingMix mix,float u,float v,float grit) {
    const bool asphalt=mix==PavingMix::Asphalt;
    const auto mineral=crushedStone(u,v,asphalt?198:119,asphalt?1787u:19801u);
    const float sand=tileNoise(u,v,433,467,33113u)-.5f;
    const float fines=tileNoise(u,v,93,127,7211u)-.5f;
    const float pore=smooth((tileNoise(u,v,271,249,371u)-.72f)*4.5f);
    if (asphalt) {
        // Fill the voids around the 10–16 mm stones with smaller chips.
        // Each stone carries its own mineral tint and surface response.
        // Both pitches close at the tile edge, including the offset course.
        const auto gritStone=crushedStone(u+.193f,v+.087f,383,7109u);
        const float cluster=tileNoise(u,v,37,43,6217u)-.5f;
        const float chip=mineral.cover*(.90f+.14f*fines+.12f*cluster);
        const float small=gritStone.cover*(1.f-chip);
        const float pit=pore*(1.f-.8f*chip-.48f*small);
        const float polish=chip*(.35f+.65f*mineral.mineral)+small*(.24f+.46f*gritStone.mineral);
        // Exposed crowns are smoother and drier than recesses in the binder.
        // Derive them from the same stone field without another noise lookup.
        const float crown=chip*chip*(.52f+.48f*mineral.mineral);
        const float value=69.f+1.5f*grit+8.f*sand+12.f*fines+8.f*cluster-30.f*pit+
            chip*(mineral.mineral*64.f-11.f)+small*(gritStone.mineral*47.f-7.f)+4.f*crown;
        const float warmth=mineral.tilt*chip*16.f+gritStone.tilt*small*12.f+fines*2.f+cluster*3.f;
        const float h=.00116f*chip+.00049f*small-.00096f*pit+.00028f*sand+.000064f*grit+
            .00049f*fines+.00098f*cluster;
        return {{value+warmth,value,value+1.f-warmth},h,
            .849f-.272f*polish-.052f*crown+.064f*sand+.15f*pit-.114f*cluster,.982f-.36f*pit-.047f*(1.f-chip),
            .779f-.17f*fines-.18f*cluster-.239f*chip-.057f*crown-.138f*small+.22f*pit};
    }

    // Cast concrete has pinholes and form streaks. Sidewalk slabs have a
    // broom finish and recessed joints at a 1.4 metre pitch.
    const bool slab=mix==PavingMix::Sidewalk;
    const float rake=(slab?tileNoise(u,v,13,632,4103u):tileNoise(u,v,87,9,7919u))-.5f;
    const float voids=std::max(.58f*pore,mineral.cover*smooth((mineral.mineral-.84f)*6.25f));
    const auto joint=[](float a) { return std::abs(a*2.f-std::round(a*2.f))*1.4f; };
    const float score=slab?1.f-smooth(std::min(joint(u),joint(v))/.014f):0.f;
    // Give saw cuts a rounded lip and a wider porous halo. The edge and
    // colour, height and water channels all share the same periodic profile.
    const float lip=slab?1.f-smooth(std::min(joint(u),joint(v))/.036f):0.f;
    const float value=(slab?156.f:145.f)+8.f*grit+13.f*sand+11.f*fines+12.f*rake-37.f*voids-36.f*score-9.f*lip;
    // Fine capillary stains along the casting streaks collect around
    // pinholes. The texture stays local to the curved formwork UVs.
    const float stain=slab?0.f:smooth((tileNoise(u,v,44,5,9019u)+.25f*rake-.59f)*2.8f);
    const float h=.00060f*sand+.00041f*rake-.0014f*voids-.00255f*score-.00065f*lip;
    return {{value+2.f-12.f*stain,value-10.f*stain,value-3.f-8.f*stain},h,
        .83f+.11f*fines+.087f*score+.038f*lip+.04f*rake-.042f*stain,
        .97f-.21f*voids-.29f*score,.68f+.18f*rake+.16f*score+.071f*lip+.16f*voids+.09f*stain};
}
}

PavingMaps makePavingMaps(PavingMix mix,int edge,const std::function<void()>& heartbeat) {
    if (edge<64 || edge>2048 || (edge&(edge-1))!=0) throw std::invalid_argument("Invalid pavement resolution");
    const auto count=std::size_t(edge)*edge;
    const auto image=[&] { return jsd::Image{edge,edge,4,std::vector<unsigned char>(count*4)}; };
    PavingMaps maps{image(),image(),image()};
    std::vector<float> height(count);
    const float step=1.f/float(edge);
    for (int y=0;y<edge;++y) {
        if (heartbeat && y%128==0) heartbeat();
        for (int x=0;x<edge;++x) {
            const auto i=std::size_t(y)*edge+x;
            const auto q=materialSample(mix,(float(x)+.5f)*step,(float(y)+.5f)*step,random01(uint32_t(i)+48539u)-.5f);
            height[i]=q.height;
            auto* color=maps.color.rgba.data()+4*i;
            color[0]=surfaceByte(q.srgb.x/255.f);
            color[1]=surfaceByte(q.srgb.y/255.f);
            color[2]=surfaceByte(q.srgb.z/255.f);
            color[3]=255;
            auto* orm=maps.orm.rgba.data()+4*i;
            orm[0]=surfaceByte(q.occlusion);
            orm[1]=surfaceByte(q.roughness);
            orm[2]=0;
            orm[3]=surfaceByte(q.retention);
        }
    }
    const float metres=mix==PavingMix::Asphalt?aggregateMetres:mix==PavingMix::Cast?3.54f:2.8f;
    const float scale=.5f/(metres*step);
    const auto at=[&](int x,int y) { return height[std::size_t((y+edge)%edge)*edge+(x+edge)%edge]; };
    for (int y=0;y<edge;++y) for (int x=0;x<edge;++x) {
        const float dx=(at(x-1,y)-at(x+1,y))*scale,dy=(at(x,y-1)-at(x,y+1))*scale;
        const V3 n=rf::normalized(V3{dx,dy,1.f});
        auto* p=maps.normal.rgba.data()+4*(std::size_t(y)*edge+x);
        p[0]=surfaceByte(.5f+.5f*n.x);
        p[1]=surfaceByte(.5f+.5f*n.y);
        p[2]=surfaceByte(.5f+.5f*n.z);
        p[3]=255;
    }
    return maps;
}

SurfaceMaps stagePaving(Art& art,PavingMix mix) {
    const int edge=std::min(art.textureSourceLimit,mix==PavingMix::Asphalt?2048:1024);
    auto maps=makePavingMaps(mix,edge,art.loadHeartbeat);
    const int resident=std::min(edge,mix==PavingMix::Asphalt?512:128);
    const auto stage=[&](auto submit) {
        if (art.loadHeartbeat) art.loadHeartbeat();
        const auto id=art.uploadToRenderer(submit);
        art.art.preparedTextures.push_back(id);
        return id;
    };
    const auto color=stage([&](auto& renderer) {
        // Every median, parapet and pier shares this one tile. Keep its sRGB
        // mip chain complete from the first draw. In particular, the nearest
        // band must never sample a partially replaced BC1 block on approach.
        if (mix==PavingMix::Cast) return renderer.createTexture(edge,edge,maps.color.rgba,true);
        return stageSurfaceMap(renderer,std::move(maps.color),SurfaceMapChannel::Albedo,resident);
    });
    auto mips=prepareSurfaceRelief(std::move(maps.normal),std::move(maps.orm));
    const auto normal=stage([&](auto& renderer) {
        return renderer.stageTextureMips(edge,edge,std::move(mips.normal),false,gfx::TextureBlocks::BC5Normal,resident);
    });
    const auto orm=stage([&](auto& renderer) {
        return renderer.stageTextureMips(edge,edge,std::move(mips.orm),false,false,resident);
    });
    return {color,normal,orm};
}
}
