#include "paving_material.hpp"
#include <jsd/texture_build_cache.hpp>
#include "city_layout.hpp"
#include "art.hpp"

#include <algorithm>
#include <cmath>
#include <frontier/jobs.hpp>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace relay::scenery {
namespace {
struct Grain {
    float cover{},mineral{},tilt{};
};

// A stone spans many texels. Compute its seed-dependent values once per
// lattice cell and share this read-only table for the duration of this bake.
struct StoneField {
    struct Stone { float offsetX,offsetY,tilt,radius,aspect,mineral; };
    int cells;
    std::vector<Stone> data;

    StoneField(int size,uint32_t seed) : cells(size) {
        data.reserve(std::size_t(size)*size);
        for (int j=0;j<size;++j) for (int i=0;i<size;++i) {
            const auto key=seed+uint32_t(i)*747796405u+uint32_t(j)*2891336453u;
            data.push_back({.54f*random01(key),.54f*random01(key+41u),random01(key+71u)-.5f,
                .19f+.27f*random01(key+137u),.83f+random01(key+79u),random01(key+173u)});
        }
    }

    Grain sample(float u,float v) const {
        const float x=u*float(cells),y=v*float(cells);
        const int ix=int(std::floor(x-.5f)),iy=int(std::floor(y-.5f));
        Grain nearest;
        // Search both sides of each cell boundary and preserve the original
        // subtraction order so the texture stays identical at the seams.
        for (int j=iy;j<=iy+1;++j) for (int i=ix;i<=ix+1;++i) {
            const auto& stone=data[((j+cells)%cells)*cells+(i+cells)%cells];
            const float dx=x-float(i)-.23f-stone.offsetX;
            const float dy=y-float(j)-.23f-stone.offsetY;
            const float ax=dx+stone.tilt*dy,ay=dy-stone.tilt*dx;
            const float q=(ax*ax+ay*ay*stone.aspect+.52f*std::abs(ax*ay))/(stone.radius*stone.radius);
            const float cover=1.f-smooth((q-.26f)*1.32f);
            if (cover>nearest.cover) nearest={cover,stone.mineral,stone.tilt};
        }
        return nearest;
    }
};

struct Aggregate {
    StoneField chips,grit,ballast;
    explicit Aggregate(bool asphalt) :
        chips(asphalt?198:119,asphalt?1787u:19801u),grit(asphalt?383:0,7109u),ballast(asphalt?107:0,37819u) {}
};

struct MixSample {
    V3 srgb;
    float height,roughness,occlusion,retention;
};

MixSample materialSample(const Aggregate& field,PavingMix mix,float u,float v,float grit,float footprint) {
    const bool asphalt=mix==PavingMix::Asphalt;
    const auto mineral=field.chips.sample(u,v);
    const float sand=tileNoise(u,v,433,467,33113u)-.5f;
    const float fines=tileNoise(u,v,93,127,7211u)-.5f;
    const float pore=smooth((tileNoise(u,v,271,249,371u)-.72f)*4.5f);
    if (asphalt) {
        // Fill the voids around the 10–16 mm stones with smaller chips.
        // Each stone carries its own mineral tint and surface response.
        // Both pitches close at the tile edge, including the offset course.
        const auto gritStone=field.grit.sample(u+.193f,v+.087f);
        const float cluster=tileNoise(u,v,37,43,6217u)-.5f;
        // Slightly larger angular fragments collect in open-graded
        // patches. Reuse the slow binder field for all three maps, so
        // the roughness, exposed mineral colour and drainage coincide.
        const auto ballast=field.ballast.sample(u+.409f,v+.263f);
        // Warp the binder distribution at a slower, periodic scale. The
        // aggregate itself stays fixed, so its physical size is unchanged.
        const float weather=tileNoise(u,v,3,4,16273u)-.5f;
        const float bed=tileNoise(u+.072f*weather,v-.046f*weather,8,11,41017u);
        const float quarry=smooth((bed+.36f*cluster-.31f)*1.78f);
        const float coarse=ballast.cover*quarry*(.81f+.25f*fines);
        const float chip=mineral.cover*(.90f+.14f*fines+.12f*cluster)*(1.f-coarse);
        const float small=gritStone.cover*(1.f-chip-coarse);
        const float matrix=std::max(0.f,1.f-chip-small-coarse);
        const float tar=matrix*smooth((.41f-bed-.32f*cluster)*3.9f);
        const float fleck=coarse*(ballast.mineral-.34f);
        const float edge=coarse*(1.f-ballast.cover);
        const float pit=pore*(1.f-.8f*chip-.48f*small-.75f*coarse)*(1.f-.72f*tar);
        const float polish=chip*(.35f+.65f*mineral.mineral)+small*(.24f+.46f*gritStone.mineral);
        // Exposed crowns are smoother and drier than recesses in the binder.
        // Derive them from the same stone field without another noise lookup.
        const float crown=chip*chip*(.52f+.48f*mineral.mineral);
        const float value=69.f+1.5f*grit+8.f*sand+12.f*fines+8.f*cluster-30.f*pit+
            chip*(mineral.mineral*64.f-11.f)+small*(gritStone.mineral*47.f-7.f)+4.f*crown+
            52.f*fleck-12.f*edge-8.f*tar+4.f*(quarry-.5f);
        const float warmth=mineral.tilt*chip*16.f+gritStone.tilt*small*12.f+fines*2.f+cluster*3.f+17.f*ballast.tilt*coarse+1.5f*tar;
        const float h=.00116f*chip+.00049f*small-.00096f*pit+.00028f*sand+.000064f*grit+
            .00049f*fines+.00098f*cluster+.00148f*coarse-.00078f*edge-.00032f*tar;
        return {{value+warmth,value,value+1.f-warmth},h,
            .849f-.272f*polish-.052f*crown+.064f*sand+.15f*pit-.114f*cluster-.19f*coarse-.09f*tar,
            .982f-.36f*pit-.047f*matrix-.14f*edge,
            .779f-.17f*fines-.18f*cluster-.239f*chip-.057f*crown-.138f*small+.22f*pit-.23f*coarse+.19f*edge+.08f*tar};
    }

    const float voids=std::max(.58f*pore,mineral.cover*smooth((mineral.mineral-.84f)*6.25f));
    if (mix==PavingMix::Sidewalk || mix==PavingMix::Kerb) {
        // Four staggered courses of 650 x 400 mm slabs, or two dressed
        // granite lengths. Half-cell offsets keep the tile seam inside stone.
        const bool kerb=mix==PavingMix::Kerb;
        const float columns=kerb?2.f:4.f;
        const float row=4.f*v+.5f;
        const unsigned course=kerb?0u:unsigned(std::floor(row))%4u;
        const float column=columns*u+.25f+.5f*float(course%2u);
        const auto key=4831u+course*101u+unsigned(std::floor(column))%unsigned(columns);
        const float tone=random01(key)-.5f;
        const float end=std::abs(column-std::round(column))*CityPaving::tileAlong/columns;
        const float bed=std::abs(row-std::round(row))*CityPaving::tileAcross*.25f;
        const float joint=kerb?end:std::min(end,bed);
        // Keep the integrated width of the joint stable at the lowest source resolution.
        const float radius=kerb?.011f:.009f;
        const float width=std::max(radius,footprint);
        const float score=(1.f-smooth(joint/width))*radius/width;
        const float lip=1.f-smooth(joint/.029f);
        const float rake=tileNoise(u,v,17,321,4103u)-.5f;
        const float chips=mineral.cover*(mineral.mineral-.48f);
        const float grain=kerb?41.f*chips+9.f*grit:12.f*rake+14.f*chips+5.f*grit;
        const float warmth=(kerb?-1.f:3.f)+4.f*tone+2.f*fines;
        const float value=(kerb?161.f:157.f)+grain+tone*14.f+12.f*sand+10.f*fines-28.f*voids-48.f*score-10.f*lip;
        const float h=.00062f*sand+.00038f*rake+(kerb?.0015f:.0006f)*chips-.0012f*voids
                     -.0021f*score-.0013f*lip;
        return {{value+warmth,value,value-1.6f*warmth},h,
            (kerb?.75f:.82f)+.102f*fines+.09f*sand+.12f*score+.045f*lip-.064f*chips,
            .98f-.25f*voids-.33f*score-.06f*lip,
            .61f+.135f*rake+.20f*score+.085f*lip+.20f*voids+.075f*tone};
    }
    const float rake=tileNoise(u,v,87,9,7919u)-.5f;
    const float value=145.f+8.f*grit+13.f*sand+11.f*fines+12.f*rake-37.f*voids;
    const float stain=smooth((tileNoise(u,v,44,5,9019u)+.25f*rake-.59f)*2.8f);
    const float h=.00060f*sand+.00041f*rake-.0014f*voids;
    return {{value+2.f-12.f*stain,value-10.f*stain,value-3.f-8.f*stain},h,
        .83f+.11f*fines+.04f*rake-.042f*stain,.97f-.21f*voids,.68f+.18f*rake+.16f*voids+.09f*stain};
}
}

PavingMaps makePavingMaps(PavingMix mix,int edge,const std::function<void()>& heartbeat) {
    if (edge<64 || edge>2048 || (edge&(edge-1))!=0) throw std::invalid_argument("Invalid pavement resolution");
    const auto count=std::size_t(edge)*edge;
    const auto image=[&] { return jsd::Image{edge,edge,4,std::vector<unsigned char>(count*4)}; };
    PavingMaps maps{image(),image(),image()};
    std::vector<float> height(count);
    const float step=1.f/float(edge);
    // Leave room for the loading scene and asset worker. The calling
    // thread takes one lane and remains the only caller of heartbeat.
    std::optional<rf::Jobs> workers;
    const unsigned cores=rf::availableHardwareThreads();
    if (edge>=512 && cores>=4u) {
        try { workers.emplace(std::min(3u,cores-3u)); }
        catch (const std::system_error&) { /* Thread exhaustion: run locally. */ }
    }
    const auto rows=[&](auto row) {
        for (int start=0;start<edge;start+=128) {
            if (heartbeat) heartbeat();
            const auto run=[&](std::size_t first,std::size_t last) {
                for (auto y=first;y<last;++y) row(start+int(y));
            };
            const int countRows=std::min(128,edge-start);
            if (workers) workers->parallelFor(countRows,16,run);
            else run(0,countRows);
        }
    };
    const Aggregate field(mix==PavingMix::Asphalt);
    rows([&](int y) {
        for (int x=0;x<edge;++x) {
            const auto i=std::size_t(y)*edge+x;
            const auto q=materialSample(field,mix,(float(x)+.5f)*step,(float(y)+.5f)*step,random01(uint32_t(i)+48539u)-.5f,step*CityPaving::tileAlong);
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
    });
    // All height rows, including the wraparound neighbours, are complete.
    const bool flags=mix==PavingMix::Sidewalk || mix==PavingMix::Kerb;
    const float metres=mix==PavingMix::Asphalt?aggregateMetres:3.54f;
    const float scale=.5f/((flags?CityPaving::tileAlong:metres)*step);
    const float crossScale=.5f/((flags?CityPaving::tileAcross:metres)*step);
    const auto mask=unsigned(edge-1);
    const auto at=[&](int x,int y) {
        return height[std::size_t(unsigned(y)&mask)*edge+(unsigned(x)&mask)];
    };
    rows([&](int y) {
        for (int x=0;x<edge;++x) {
            const auto i=std::size_t(y)*edge+x;
            const float l=at(x-1,y),r=at(x+1,y),t=at(x,y-1),b=at(x,y+1);
            const float nw=at(x-1,y-1),ne=at(x+1,y-1),sw=at(x-1,y+1),se=at(x+1,y+1);
            // Scharr slopes, independently scaled for rectangular paving slabs.
            const float dx=(10.f*(l-r)+3.f*(nw-ne+sw-se))*(scale/16.f);
            const float dy=(10.f*(t-b)+3.f*(nw-sw+ne-se))*(crossScale/16.f);
            const V3 n=rf::normalized(V3{dx,dy,1.f});
            auto* p=maps.normal.rgba.data()+4*i;
            p[0]=surfaceByte(.5f+.5f*n.x);
            p[1]=surfaceByte(.5f+.5f*n.y);
            p[2]=surfaceByte(.5f+.5f*n.z);
            p[3]=255;

            // Opposing slopes cancel on a plane. Sample both the immediate
            // pore and its wider lip. Use metres per texel so unresolved
            // aggregate contributes less occlusion at lower preset limits.
            const float center=2.f*height[i];
            const float nearSlope=(l+r-center)*scale+(t+b-center)*crossScale;
            const float farSlope=((at(x-3,y)+at(x+3,y)-center)*scale+
                                  (at(x,y-3)+at(x,y+3)-center)*crossScale)/3.f;
            const float relief=std::clamp(.65f*nearSlope+.35f*farSlope,-1.f,1.f);
            auto* orm=maps.orm.rgba.data()+4*i;
            const float cavity=std::max(0.f,relief);
            orm[0]=surfaceByte((float(orm[0])/255.f)*(1.f-.21f*cavity));
            orm[1]=surfaceByte(float(orm[1])/255.f+.072f*relief);
            orm[3]=surfaceByte(float(orm[3])/255.f+.12f*relief);
        }
    });
    return maps;
}

// One slot per material at production resolution. Increment this revision
// whenever the procedural recipe, tile scale or surface encoding changes.
static PavingMaps loadPaving(PavingMix mix,int edge,const std::function<void()>& heartbeat) {
    if (edge!=(mix==PavingMix::Asphalt?2048:1024)) return makePavingMaps(mix,edge,heartbeat);
    const auto dir=jsd::texture_build::directory();
    if (dir.empty()) return makePavingMaps(mix,edge,heartbeat);
    const jsd::texture_build::Slot slot(dir,"paving-"+std::to_string(unsigned(mix)),
        {0x4150455850415601ull,unsigned(mix),unsigned(edge),4});
    const auto channels=[](PavingMaps& maps) {
        using Channel=std::span<unsigned char>;
        return std::array<Channel,3>{maps.color.rgba,maps.normal.rgba,maps.orm.rgba};
    };
    if (heartbeat) heartbeat();
    if (slot.present()) {
        const auto map=[&] { return jsd::Image{edge,edge,4,std::vector<unsigned char>(std::size_t(edge)*edge*4)}; };
        PavingMaps result{map(),map(),map()};
        if (slot.load(channels(result))) return result;
    }
    auto maps=makePavingMaps(mix,edge,heartbeat);
    if (heartbeat) heartbeat();
    slot.save(channels(maps));
    return maps;
}

SurfaceMaps stagePaving(Art& art,PavingMix mix) {
    const int edge=std::min(art.textureSourceLimit,mix==PavingMix::Asphalt?2048:1024);
    auto maps=loadPaving(mix,edge,art.loadHeartbeat);
    // The projected aggregate repeats obliquely on both city and motorway
    // meshes. Keep the three channels at the same preset-capped resolution.
    // In particular a BC5 edge or a late normal mip can cut a dark line
    // through an otherwise continuous grazing-angle highlight.
    const bool asphalt=mix==PavingMix::Asphalt;
    const int resident=asphalt?edge:std::min(edge,128);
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
        if (mix==PavingMix::Cast || asphalt) return renderer.createTexture(edge,edge,maps.color.rgba,true);
        return stageSurfaceMap(renderer,std::move(maps.color),SurfaceMapChannel::Albedo,resident);
    });
    auto mips=prepareSurfaceRelief(std::move(maps.normal),std::move(maps.orm));
    const auto normal=stage([&](auto& renderer) {
        return renderer.stageTextureMips(edge,edge,std::move(mips.normal),false,
            asphalt?gfx::TextureBlocks::None:gfx::TextureBlocks::BC5Normal,resident);
    });
    const auto orm=stage([&](auto& renderer) {
        return renderer.stageTextureMips(edge,edge,std::move(mips.orm),false,false,resident);
    });
    return {color,normal,orm};
}
}
