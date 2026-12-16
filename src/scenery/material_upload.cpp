#include "materials.hpp"
#include "art.hpp"
#include "road_surface.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <frontier/jobs.hpp>
#include <vector>
#include <jsd/assets.hpp>
#include <jsd/compiled_texture.hpp>

namespace relay::scenery {
namespace {

void maskFacadeLighting(gfx::PreparedMipChain& levels,int edge,FacadeOccupancy layout) {
    std::array<float,12u*18u> brightness{};
    for (int row=0;row<layout.rows;++row) {
        const unsigned floor=layout.seed+unsigned(row)*34871u;
        const float usage=layout.probability+(random01(floor)*2.f-1.f)*layout.floorVariation;
        const int offset=int(floor%3u);
        for (int column=0;column<layout.columns;++column) {
            const int bay=row*layout.columns+column;
            const unsigned suite=floor+unsigned((column+offset)/3)*17539u;
            const unsigned room=layout.seed+unsigned(bay)*11939u;
            const float occupied=std::clamp(usage+(random01(suite+4999u)-.5f)*layout.floorVariation,.025f,.98f);
            if (random01(room)<occupied)
                brightness[std::size_t(bay)]=rf::mix(.54f,1.f,random01(room+9413u));
        }
    }
    auto& top=levels.front();
    for (int y=0;y<edge;++y) {
        const int row=((2*y+1)*layout.rows)/(edge*2);
        for (int x=0;x<edge;++x) {
            const int column=((2*x+1)*layout.columns)/(edge*2);
            const float light=brightness[std::size_t(row*layout.columns+column)];
            const auto offset=(std::size_t(y)*edge+x)*4u;
            for (std::size_t ch=0;ch<3u;++ch)
                top[offset+ch]=static_cast<unsigned char>(float(top[offset+ch])*light+.5f);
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

struct FinishMipmaps {
    jsd::MaterialMipmaps resident;
    std::array<gfx::PreparedMipChain,3> virtualMaps;
    int surfaceEdge{};
};

FinishMipmaps loadFinish(const std::filesystem::path& materials,FinishTexture texture,int sourceLimit,
                         bool virtualTextures) {
    const auto storage=texture.compressColor && !texture.virtualize?
        jsd::MaterialAlbedoStorage::PreferBlocks:jsd::MaterialAlbedoStorage::Pixels;
    FinishMipmaps result;
    auto& prepared=result.resident;
    prepared=jsd::loadMaterialMipmaps(materials/(std::string(texture.name)+".png"),
        texture.emissive?4u:3u,sourceLimit,storage);
    result.surfaceEdge=prepared.edge;
    auto& levels=prepared.maps;
    if (texture.virtualize && virtualTextures && std::has_single_bit(unsigned(prepared.edge))) {
        result.surfaceEdge=std::min(prepared.edge,64);
        const auto count=std::bit_width(unsigned(result.surfaceEdge));
        const auto tail=[count](const gfx::PreparedMipChain& map) {
            return map.empty()?gfx::PreparedMipChain{}:gfx::PreparedMipChain(map.end()-count,map.end());
        };
        for (std::size_t channel=0;channel<result.virtualMaps.size();++channel) {
            result.virtualMaps[channel]=std::move(levels[channel]);
            levels[channel]=tail(result.virtualMaps[channel]);
        }
        prepared.compressedAlbedo=tail(prepared.compressedAlbedo);
        prepared.compressedNormal=tail(prepared.compressedNormal);
    }
    // BC5 reconstructs normal length. Apply its roughness compensation to
    // the physical maps, keeping the authored virtual maps intact.
    if (!prepared.compressedNormal.empty())
        preserveCompressedNormalRoughness(levels[2],levels[1],result.surfaceEdge);
    if (texture.emissive && texture.occupancy.columns)
        maskFacadeLighting(levels[3],prepared.edge,texture.occupancy);
    if (texture.compressColor && prepared.compressedAlbedo.empty()) {
        prepared.albedoBlocks=gfx::TextureBlocks::BC1;
        int edge=result.surfaceEdge;
        for (const auto& pixels:levels.front()) {
            for (std::size_t alpha=3;alpha<pixels.size();alpha+=4)
                if (pixels[alpha]!=255) throw std::invalid_argument("BC1 staged textures require opaque texels");
            prepared.compressedAlbedo.push_back(gfx::compressBc1(edge,edge,pixels));
            edge=std::max(1,edge/2);
        }
    }
    return result;
}

PreparedFinish registerFinish(Art& art,FinishTexture request,FinishMipmaps source) {
    auto& prepared=source.resident;
    const auto upload=[&](int edge,gfx::PreparedMipChain levels,unsigned channel,gfx::PreparedMipChain blocks={}) {
        auto format=gfx::TextureBlocks::None;
        if (channel==0 && request.compressColor) format=prepared.albedoBlocks;
        if (channel==1 && !blocks.empty()) format=gfx::TextureBlocks::BC5Normal;
        if (format==gfx::TextureBlocks::None) blocks.clear();
        // Share a readable window layout across the city before driving starts. The renderer
        // still caps the base mip to the selected quality and streams finer material detail.
        const int baseEdge=request.occupancy.columns && channel==0?std::max(request.coarseEdge,512):
            request.occupancy.columns && channel==3?std::max(request.coarseEdge,128):request.coarseEdge;
        const auto texture=art.uploadToRenderer([&](auto& renderer) {
            return renderer.stageTextureMips(edge,edge,std::move(levels),channel==0,format,
                baseEdge,std::move(blocks));
        });
        art.art.preparedTextures.push_back(texture);
        return texture;
    };
    auto& levels=prepared.maps;
    PreparedFinish result;
    const int edge=source.surfaceEdge;
    result.surface={upload(edge,std::move(levels[0]),0,std::move(prepared.compressedAlbedo)),
        upload(edge,std::move(levels[1]),1,std::move(prepared.compressedNormal)),upload(edge,std::move(levels[2]),2)};
    if (!source.virtualMaps.front().empty()) {
        result.surface.virtualTexture=art.uploadToRenderer([&](auto& renderer) {
            return renderer.stageVirtualTexture(prepared.edge,std::move(source.virtualMaps));
        });
        art.art.virtualMaterials.push_back(result.surface.virtualTexture);
    }
    if (request.emissive) result.emission=upload(prepared.edge,std::move(levels[3]),3);
    return result;
}
} // namespace

PreparedFinish preparedFinish(Art& art,const std::filesystem::path& materials,std::string_view name,
                              bool virtualize,bool emissive,int coarseEdge,bool compressColor,
                              FacadeOccupancy occupancy) {
    if (art.loadHeartbeat) art.loadHeartbeat();
    const FinishTexture texture{name,virtualize,emissive,coarseEdge,compressColor,occupancy};
    return registerFinish(art,texture,loadFinish(materials,texture,art.textureSourceLimit,
        art.capabilities().gpuVirtualTexturing));
}

std::vector<PreparedFinish> preparedFinishes(Art& art,const std::filesystem::path& materials,
                                             std::span<const FinishTexture> textures) {
    const int sourceLimit=art.textureSourceLimit;
    const bool virtualTextures=art.capabilities().gpuVirtualTexturing;
    const auto prepare=[&](FinishTexture texture) { return loadFinish(materials,texture,sourceLimit,virtualTextures); };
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
    std::array<std::future<FinishMipmaps>,maxWorkers> pending;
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
