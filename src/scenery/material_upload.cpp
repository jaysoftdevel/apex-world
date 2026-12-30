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

void integrateLight(gfx::PreparedMipChain& levels,int edge) {
    if (levels.size()==1u) return;
    auto& top=levels.front();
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
        // A 768-wide source ends with a 3x3 mip before the final texel.
        if (edge==3) {
            for (unsigned c=0;c<3u;++c) {
                unsigned sum=0;
                for (unsigned p=0;p<9u;++p) sum+=lightAt(p,c);
                target[c]=static_cast<unsigned char>((sum+sampleCount*9u/2u)/(sampleCount*9u));
            }
            break;
        }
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
    integrateLight(levels,edge);
}

struct FinishUpload {
    jsd::MaterialMipmaps primary;
    gfx::PreparedMipChain alternateDay,alternateNight,dayBlocks;
    int lightEdge{};
};

// A facade uses one immutable linear night map. Resolve the same authored
// level as before, integrating only as far as the upload will read. The
// independently streamed room textures still need every level.
void finishFacadeLight(gfx::PreparedMipChain& night,const gfx::PreparedMipChain& day,
                       int edge,FacadeOccupancy layout,int lightCap) {
    const auto level=static_cast<std::size_t>(facadeLightLevel(edge,layout.rows,lightCap));
    if (night.size()<=level) throw std::runtime_error("Missing night facade mip");
    night.resize(level+1u);
    maskFacadeLighting(night,edge,layout);
    bakeFacadeBounce(night.back(),day.at(level));
    if (level) night.erase(night.begin(),night.end()-1);
}

// Read effective settings on the render thread once for the whole atlas
// set, so both tenants in every facade use the same quality limit.
int facadeLightCap(Art& art) {
    return art.uploadToRenderer([](auto& renderer) {
        return gfx::textureEdgeLimit(renderer.settings().effective.textureQuality);
    });
}

// Paint a second tenant in the same openings. Keep changes inside authored
// glazing, including for arched masonry. A room backdrop fills its own bay.
// The same silhouette attenuates transmitted light and tints the daylight view.
void furnishWindows(FinishUpload& upload,FinishTexture request,int lightCap) {
    auto& primary=upload.primary;
    const int edge=primary.edge;
    const bool room=request.roomId!=0;
    auto layout=request.occupancy;
    const int cols=room?1:layout.columns,rows=room?1:layout.rows;
    if (cols<1 || rows<1 || cols>12 || rows>18)
        throw std::invalid_argument("Invalid second window grid");
    layout.seed+=0x37bc592du+request.roomId*49663u;
    auto& day=upload.alternateDay;
    auto& night=upload.alternateNight;
    day=primary.maps.at(0);
    const auto& sourceNight=primary.maps.at(3);
    if (room) night=sourceNight;
    else {
        const int level=facadeLightLevel(edge,layout.rows,lightCap);
        if (int(sourceNight.size())<=level) throw std::runtime_error("Missing night facade mip");
        night.assign(sourceNight.begin(),sourceNight.begin()+level+1);
    }
    if (day.empty() || night.empty() || day.front().size()!=4ull*edge*edge ||
        night.front().size()!=day.front().size()) throw std::runtime_error("Missing window planes");
    auto& color=day.front();
    auto& light=night.front();
    struct Dressing { float curtain,shade,divider,desk; bool left,slats; };
    std::array<Dressing,12*18> dressing{};
    for (int k=0;k<rows*cols;++k) {
        const unsigned seed=layout.seed+unsigned(k)*11071u;
        dressing[k]={.08f+.23f*random01(seed),.06f+.40f*random01(seed+1),
            .29f+.43f*random01(seed+2),.12f+.25f*random01(seed+3),
            random01(seed+4)<.5f,random01(seed+5)<.5f};
    }
    for (int y=0;y<edge;++y) {
        const float h=(float(y)+.5f)*float(rows)/float(edge);
        const int row=int(h);
        const float v=h-float(row);
        for (int x=0;x<edge;++x) {
            const auto o=(std::size_t(y)*edge+x)*4u;
            const unsigned aperture=std::max({light[o],light[o+1],light[o+2]});
            if (!room && !aperture) continue;
            const float across=(float(x)+.5f)*float(cols)/float(edge);
            const auto& d=dressing[row*cols+int(across)];
            const float u=d.left?across-float(int(across)):1.f-(across-float(int(across)));
            const bool curtain=u<d.curtain || u>1.f-d.curtain*.39f;
            const bool shade=v>1.f-d.shade;
            const float span=std::abs(u-d.divider);
            const bool cabinet=(span<.10f && v<d.desk) || (span<.024f && v<.64f);
            const bool plant=std::abs(u-.79f)<.072f && v<.19f+.065f*std::cos(u*89.f);
            const float folds=edge>=36*cols && int(u*36.f)%2?.24f:0.f;
            const float transmission=curtain?.21f+folds:shade?
                (d.slats && edge>=30*rows && int(28.f*v)%2?.73f:.39f):cabinet || plant?.16f:1.f;
            const float coverage=room?1.f:std::min(1.f,float(aperture)/64.f);
            const float weight=coverage*(1.f-transmission);
            const std::array<float,3> cloth=curtain?std::array{90.f,100.f,110.f}:
                shade?std::array{156.f,142.f,121.f}:std::array{41.f,47.f,53.f};
            for (unsigned c=0;c<3u;++c) {
                color[o+c]=static_cast<unsigned char>(rf::mix(float(color[o+c]),cloth[c],weight*.80f)+.5f);
                light[o+c]=static_cast<unsigned char>(float(light[o+c])*transmission+.5f);
            }
        }
    }
    // Regenerate filtered day levels in approximately linear space and
    // compress only the independent colour channel. Normals and ORM are shared.
    int n=edge,sourceWidth=edge;
    for (std::size_t i=0;i<day.size();++i) {
        auto& dst=day[i];
        if (i) {
            const auto& src=day[i-1];
            for (int y=0;y<n;++y) for (int x=0;x<n;++x) {
                const auto k=std::size_t(y*n+x)*4;
                const auto j=std::size_t(y*2*sourceWidth+x*2)*4;
                for (int c=0;c<3;++c) {
                    const auto square=[&](std::size_t px){ return unsigned(src[px+c])*src[px+c]; };
                    const auto below=j+sourceWidth*4;
                    unsigned sum=square(j)+square(j+4)+square(below)+square(below+4);
                    if (sourceWidth==3)
                        sum+=square(8)+square(20)+square(24)+square(28)+square(32);
                    dst[k+c]=static_cast<unsigned char>(std::sqrt(float(sum)/(sourceWidth==3?9.f:4.f))+.5f);
                }
            }
        }
        upload.dayBlocks.push_back(gfx::compressBc1(n,n,dst));
        sourceWidth=n;
        n=std::max(1,n/2);
    }
    if (room) integrateLight(night,edge);
    else finishFacadeLight(night,day,edge,layout,lightCap);
}

FinishUpload loadFinish(const std::filesystem::path& materials,FinishTexture texture,int sourceLimit,int lightCap) {
    // These finishes repeat across roads and façades. Keep their authored
    // compressed mip chains available for look-ahead on both renderers.
    const bool compress=texture.compressColor && !residentTurf(texture.name);
    // Compact archives may only retain BC7 albedo. Request its pixel
    // counterpart for the night bake while keeping the original BC7 for drawing.
    const auto storage=compress && !texture.occupancy.columns && !texture.roomId?
        jsd::MaterialAlbedoStorage::PreferBlocks:jsd::MaterialAlbedoStorage::Pixels;
    FinishUpload upload;
    auto& prepared=upload.primary;
    prepared=jsd::loadMaterialMipmaps(materials/(std::string(texture.name)+".png"),
        texture.emissive?4u:3u,sourceLimit,storage);
    auto& levels=prepared.maps;
    // BC5 reconstructs normal length.
    if (!prepared.compressedNormal.empty())
        preserveCompressedNormalRoughness(levels[2],levels[1],prepared.edge);
    if (texture.occupancy.columns || texture.roomId) furnishWindows(upload,texture,lightCap);
    if (texture.emissive && texture.occupancy.columns) {
        finishFacadeLight(levels[3],levels[0],prepared.edge,texture.occupancy,lightCap);
        upload.lightEdge=prepared.edge>>facadeLightLevel(prepared.edge,texture.occupancy.rows,lightCap);
    }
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
    return upload;
}

PreparedFinish registerFinish(Art& art,FinishTexture request,FinishUpload data) {
    auto& prepared=data.primary;
    auto& levels=prepared.maps;
    const int edge=prepared.edge;
    PreparedFinish result;
    const auto publish=[&](gfx::Renderer& renderer,unsigned slot) {
        const unsigned channel=slot==4u?0u:slot==5u?3u:slot;
        const bool resident=channel==0u && residentTurf(request.name);
        auto& pixels=slot==4u?data.alternateDay:slot==5u?data.alternateNight:levels[slot];
        if (channel==3u && data.lightEdge)
            return renderer.createTexture(data.lightEdge,data.lightEdge,pixels.front(),false);
        if (resident) {
            if (pixels.empty() || pixels.front().size()!=4ull*edge*edge)
                throw std::runtime_error("Incomplete turf colour map");
            return renderer.createTexture(edge,edge,pixels.front(),true);
        }
        auto format=gfx::TextureBlocks::None;
        gfx::PreparedMipChain blocks;
        if (channel==0u && request.compressColor) {
            format=slot==4u?gfx::TextureBlocks::BC1:prepared.albedoBlocks;
            if (format!=gfx::TextureBlocks::None)
                blocks=std::move(slot==4u?data.dayBlocks:prepared.compressedAlbedo);
        } else if (channel==1u && !prepared.compressedNormal.empty()) {
            format=gfx::TextureBlocks::BC5Normal;
            blocks=std::move(prepared.compressedNormal);
        }
        const int base=facadeResidentEdge(request.coarseEdge,request.occupancy.rows,channel);
        return renderer.stageTextureMips(edge,edge,std::move(pixels),channel==0u,format,base,std::move(blocks));
    };
    // Small paired transfers avoid an extra loader/renderer rendezvous.
    // Keep larger maps separate so a loading frame can intervene at any
    // expensive upload. Limit fixed light pairs to 128 px, as the driver
    // builds the mip chain. Room textures already have all their mips.
    const std::array outputs{&result.surface.color,&result.surface.normal,&result.surface.orm,
        &result.emission,&result.alternateColor,&result.alternateLight};
    const unsigned slots=!data.alternateDay.empty()?6u:request.emissive?4u:3u;
    const unsigned group=slots==6u && edge<=(data.lightEdge?128:256)?2u:1u;
    for (unsigned first=0;first<slots;first+=group) {
        art.uploadToRenderer([&](auto& renderer) {
            for (unsigned slot=first;slot<first+group;++slot) {
                *outputs[slot]=publish(renderer,slot);
                art.art.preparedTextures.push_back(*outputs[slot]);
            }
        });
    }
    return result;
}
} // namespace

PreparedFinish preparedFinish(Art& art,const std::filesystem::path& materials,std::string_view name,
                              bool emissive,int coarseEdge,bool compressColor,
                              FacadeOccupancy occupancy) {
    if (art.loadHeartbeat) art.loadHeartbeat();
    const FinishTexture texture{name,emissive,coarseEdge,compressColor,occupancy};
    return registerFinish(art,texture,loadFinish(materials,texture,art.textureSourceLimit,
        occupancy.columns?facadeLightCap(art):0));
}

std::vector<PreparedFinish> preparedFinishes(Art& art,const std::filesystem::path& materials,
                                             std::span<const FinishTexture> textures) {
    const int sourceLimit=art.textureSourceLimit;
    const bool facades=std::ranges::any_of(textures,[](auto& t) { return t.occupancy.columns!=0; });
    const int lightCap=facades?facadeLightCap(art):0;
    const auto prepare=[&](FinishTexture texture) { return loadFinish(materials,texture,sourceLimit,lightCap); };
    std::vector<PreparedFinish> results;
    results.reserve(textures.size());

    // Keep room for rendering and city construction. Bound decoded assets in RAM
    // by refilling large slots only after registration.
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
    std::array<std::future<FinishUpload>,maxWorkers> pending;
    const auto schedule=[&](std::size_t index) {
        pending[index%count]=workers.submit([prepare,texture=textures[index]] { return prepare(texture); });
    };
    for (std::size_t i=0;i<count;++i) schedule(i);
    for (std::size_t i=0;i<textures.size();++i) {
        if (art.loadHeartbeat) art.loadHeartbeat();
        auto ready=pending[i%count].get();
        const bool overlap=ready.primary.edge<=(ready.lightEdge?128:256) && !ready.alternateDay.empty();
        if (overlap && i+count<textures.size()) schedule(i+count);
        results.push_back(registerFinish(art,textures[i],std::move(ready)));
        if (!overlap && i+count<textures.size()) schedule(i+count);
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
