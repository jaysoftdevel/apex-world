#include "materials.hpp"
#include "art.hpp"
#include "road_surface.hpp"

#include <algorithm>
#include <array>
#include <frontier/jobs.hpp>
#include <vector>
#include <jsd/assets.hpp>
#include <jsd/compiled_texture.hpp>

namespace relay::scenery {
namespace {

void maskFacadeLighting(gfx::PreparedMipChain& levels,int edge,FacadeOccupancy layout) {
    // Group colour temperature by tenancy. Brightness and occupancy still
    // vary by room. Bake RGB energy once so all viewing distances agree.
    struct Bay {
        std::array<float,3> rgb{};
        float blind{},drape{},partition{};
        bool mirrored{};
    };
    std::array<Bay,12u*18u> brightness{};
    if (layout.columns<1 || layout.rows<1 || std::size_t(layout.rows)>brightness.size()/layout.columns)
        throw std::invalid_argument("Invalid facade lighting grid");
    for (int row=0;row<layout.rows;++row) {
        const unsigned floor=layout.seed+unsigned(row)*34871u;
        const float usage=layout.probability+(random01(floor)*2.f-1.f)*layout.floorVariation;
        const int offset=int(floor%3u);
        for (int column=0;column<layout.columns;++column) {
            const int bay=row*layout.columns+column;
            const unsigned suite=floor+unsigned((column+offset)/3)*17539u;
            const unsigned room=layout.seed+unsigned(bay)*11939u;
            const float occupied=std::clamp(usage+(random01(suite+4999u)-.5f)*layout.floorVariation,.025f,.98f);
            if (random01(room)>=occupied) continue;
            const float light=rf::mix(.57f,1.f,random01(room+9413u));
            const float warm=random01(suite+31283u);
            auto& fit=brightness[std::size_t(bay)];
            fit.rgb={light*rf::mix(.69f,1.f,warm),light*rf::mix(.98f,.84f,warm),
                     light*rf::mix(1.f,.56f,warm)};
            fit.blind=std::max(0.f,random01(room+61u)*1.17f-.53f);
            fit.drape=std::max(0.f,random01(room+3397u)*.67f-.32f);
            fit.partition=.24f+.52f*random01(suite+94u);
            fit.mirrored=random01(room+77u)>.5f;
        }
    }
    auto& top=levels.front();
    // Resolve interior silhouettes only inside the authored light mask.
    // The following energy reduction integrates slats and blinds into each
    // lower mip. Avoid stripes on a reduced source with subpixel slats.
    struct Column { int index; float u; };
    std::vector<Column> columns(edge);
    for (int x=0;x<edge;++x) {
        const float u=float((2*x+1)*layout.columns)/float(edge*2);
        columns[x]={int(u),u-float(int(u))};
    }
    for (int y=0;y<edge;++y) {
        const int row=((2*y+1)*layout.rows)/(edge*2);
        const float v=float((2*y+1)*layout.rows)/float(edge*2)-float(row);
        const float slat=edge>=32*layout.rows?(int(v*24.f)%2?.76f:.43f):.595f;
        const float falloff=.995f-.27f*(v-.41f)*(v-.41f);
        for (int x=0;x<edge;++x) {
            const auto offset=(std::size_t(y)*edge+x)*4u;
            if (!(top[offset]|top[offset+1]|top[offset+2])) continue;
            const auto& col=columns[x];
            const auto& bay=brightness[std::size_t(row*layout.columns+col.index)];
            const float u=bay.mirrored?1.f-col.u:col.u;
            float transmission=v<bay.blind?slat:falloff;
            if (u<bay.drape) transmission*=.36f+1.1f*u;
            if (v>.61f && v<.86f && std::abs(u-bay.partition)<.113f) transmission*=.39f;
            for (std::size_t ch=0;ch<3u;++ch)
                top[offset+ch]=static_cast<unsigned char>(float(top[offset+ch])*bay.rgb[ch]*transmission+.5f);
        }
    }
    // Keep exact linear sums between levels. Rounding each level into the next
    // otherwise builds up an artificial night glow across a distant facade.
    std::vector<std::array<unsigned,3>> energy(std::size_t(edge/2)*(edge/2));
    unsigned sampleCount=1;
    for (std::size_t level=1;level<levels.size();++level) {
        auto& target=levels[level];
        const int next=edge/2;
        const auto lightAt=[&](std::size_t pixel,std::size_t channel) -> unsigned {
            return level==1u?top[pixel*4u+channel]:energy[pixel][channel];
        };
        sampleCount*=4u;
        for (int y=0;y<next;++y) {
            for (int x=0;x<next;++x) {
                const auto base=std::size_t(y*2)*edge+x*2;
                const auto below=base+edge;
                const auto pixel=std::size_t(y)*next+x;
                for (std::size_t ch=0;ch<3u;++ch) {
                    const auto sum=lightAt(base,ch)+lightAt(base+1u,ch)+lightAt(below,ch)+lightAt(below+1u,ch);
                    energy[pixel][ch]=sum;
                    target[pixel*4u+ch]=static_cast<unsigned char>((sum+sampleCount/2u)/sampleCount);
                }
            }
        }
        edge=next;
    }
}

jsd::MaterialMipmaps loadFinish(const std::filesystem::path& materials,FinishTexture texture,int sourceLimit) {
    // These finishes repeat across roads and façades. Keep their authored
    // compressed mip chains available for look-ahead on both renderers.
    const bool compress=texture.compressColor && !residentTurf(texture.name);
    const auto storage=compress?
        jsd::MaterialAlbedoStorage::PreferBlocks:jsd::MaterialAlbedoStorage::Pixels;
    auto prepared=jsd::loadMaterialMipmaps(materials/(std::string(texture.name)+".png"),
        texture.emissive?4u:3u,sourceLimit,storage);
    auto& levels=prepared.maps;
    // BC5 reconstructs normal length.
    if (!prepared.compressedNormal.empty())
        preserveCompressedNormalRoughness(levels[2],levels[1],prepared.edge);
    if (texture.emissive && texture.occupancy.columns)
        maskFacadeLighting(levels[3],prepared.edge,texture.occupancy);
    if (compress && prepared.compressedAlbedo.empty()) {
        prepared.albedoBlocks=gfx::TextureBlocks::BC1;
        int edge=prepared.edge;
        for (const auto& pixels:levels.front()) {
            for (std::size_t alpha=3;alpha<pixels.size();alpha+=4)
                if (pixels[alpha]!=255) throw std::invalid_argument("BC1 staged textures require opaque texels");
            prepared.compressedAlbedo.push_back(gfx::compressBc1(edge,edge,pixels));
            edge=std::max(1,edge/2);
        }
    }
    return prepared;
}

PreparedFinish registerFinish(Art& art,FinishTexture request,jsd::MaterialMipmaps prepared) {
    const auto upload=[&](int edge,gfx::PreparedMipChain levels,unsigned channel,gfx::PreparedMipChain blocks={}) {
        auto format=gfx::TextureBlocks::None;
        const bool resident=channel==0 && residentTurf(request.name);
        if (channel==0 && !resident && request.compressColor) format=prepared.albedoBlocks;
        if (channel==1 && !blocks.empty()) format=gfx::TextureBlocks::BC5Normal;
        if (format==gfx::TextureBlocks::None) blocks.clear();
        // Keep at least ten colour texels per storey, including at the
        // skyline. Keep the integrated night mask independently of daytime
        // residency. High-frequency relief can arrive behind colour.
        const int baseEdge=facadeResidentEdge(request.coarseEdge,request.occupancy.rows,channel);
        const auto texture=art.uploadToRenderer([&](auto& renderer) {
            if (resident) {
                if (levels.empty() || levels.front().size()!=4ull*edge*edge)
                    throw std::runtime_error("Incomplete turf colour map");
                return renderer.createTexture(edge,edge,levels.front(),true);
            }
            return renderer.stageTextureMips(edge,edge,std::move(levels),channel==0,format,
                baseEdge,std::move(blocks));
        });
        art.art.preparedTextures.push_back(texture);
        return texture;
    };
    auto& levels=prepared.maps;
    PreparedFinish result;
    const int edge=prepared.edge;
    result.surface={upload(edge,std::move(levels[0]),0,std::move(prepared.compressedAlbedo)),
        upload(edge,std::move(levels[1]),1,std::move(prepared.compressedNormal)),upload(edge,std::move(levels[2]),2)};
    if (request.emissive) result.emission=upload(prepared.edge,std::move(levels[3]),3);
    return result;
}
} // namespace

PreparedFinish preparedFinish(Art& art,const std::filesystem::path& materials,std::string_view name,
                              bool emissive,int coarseEdge,bool compressColor,
                              FacadeOccupancy occupancy) {
    if (art.loadHeartbeat) art.loadHeartbeat();
    const FinishTexture texture{name,emissive,coarseEdge,compressColor,occupancy};
    return registerFinish(art,texture,loadFinish(materials,texture,art.textureSourceLimit));
}

std::vector<PreparedFinish> preparedFinishes(Art& art,const std::filesystem::path& materials,
                                             std::span<const FinishTexture> textures) {
    const int sourceLimit=art.textureSourceLimit;
    const auto prepare=[&](FinishTexture texture) { return loadFinish(materials,texture,sourceLimit); };
    std::vector<PreparedFinish> results;
    results.reserve(textures.size());

    // Keep room for rendering and city construction. Bound decoded assets in RAM
    // by feeding a worker slot only after its previous result has been registered.
    constexpr unsigned maxWorkers=4;
    const unsigned cores=rf::availableHardwareThreads();
    const auto count=std::min<std::size_t>(cores>2u?std::min(maxWorkers,cores-2u):1u,textures.size());
    if (count<2u) {
        for (const auto texture:textures) {
            if (art.loadHeartbeat) art.loadHeartbeat();
            results.push_back(registerFinish(art,texture,prepare(texture)));
        }
        return results;
    }
    rf::Jobs workers(static_cast<unsigned>(count));
    std::array<std::future<jsd::MaterialMipmaps>,maxWorkers> pending;
    const auto schedule=[&](std::size_t index) {
        pending[index%count]=workers.submit([prepare,texture=textures[index]] { return prepare(texture); });
    };
    for (std::size_t i=0;i<count;++i) schedule(i);
    for (std::size_t i=0;i<textures.size();++i) {
        if (art.loadHeartbeat) art.loadHeartbeat();
        results.push_back(registerFinish(art,textures[i],pending[i%count].get()));
        if (i+count<textures.size()) schedule(i+count);
    }
    return results;
}

void bindFinish(Art& a,Finish slot,const SurfaceMaps& maps,float tileMetres,float normalScale,gfx::MaterialDetail detail) {
    auto& finish=a.finish[slot];
    maps.bind(finish);
    finish.surface=gfx::SurfaceKind::Textured;
    finish.projection=gfx::TextureProjection::Triplanar;
    finish.textureScale=1.f/tileMetres;
    finish.normalScale=normalScale;
    finish.detail=detail;
}

SurfaceMaps textureSet(Art& a,const std::filesystem::path& color,const std::filesystem::path& normal,
                       const std::filesystem::path& orm) {
    const auto upload=[&](const std::filesystem::path& file,SurfaceMapChannel channel) {
        auto image=jsd::loadImage(file);
        softenSurfaceWrap(image,channel);
        const auto texture=a.uploadToRenderer([&](auto& renderer) {
            return stageSurfaceMap(renderer,std::move(image),channel);
        });
        a.art.preparedTextures.push_back(texture);
        return texture;
    };
    return {upload(color,SurfaceMapChannel::Albedo),upload(normal,SurfaceMapChannel::Normal),
            upload(orm,SurfaceMapChannel::Orm)};
}

SurfaceMaps scannedFinish(Art& a,const std::filesystem::path& directory,const char* orm) {
    return textureSet(a,directory/"diff.jpg",directory/"nor_gl.jpg",directory/orm);
}

} // namespace relay::scenery
