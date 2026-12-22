#pragma once

#include "geometry.hpp"
#include <jsd/assets.hpp>
#include <functional>

namespace relay {
struct SurfacePixel {
    V3 color{1,1,1};
    float height{}, roughness=1.f, occlusion=1.f, metalness=1.f, waterRetention=1.f;
};
struct SurfaceMaps {
    gfx::TextureId color{}, normal{}, orm{};
    gfx::VirtualTextureId virtualTexture{};
    void bind(gfx::Material& material) const {
        material.albedoTexture=color;
        material.normalTexture=normal;
        material.ormTexture=orm;
        material.virtualTexture=virtualTexture;
    }
};
enum class SurfaceMapChannel { Albedo, Normal, Orm, Cutout };
void softenSurfaceWrap(jsd::Image&,SurfaceMapChannel);
struct SurfaceReliefMips {
    gfx::PreparedMipChain normal,orm;
};
SurfaceReliefMips prepareSurfaceRelief(jsd::Image normal,jsd::Image orm);
void preserveCompressedNormalRoughness(gfx::PreparedMipChain& orm,const gfx::PreparedMipChain& normal,int edge);
gfx::TextureId stageSurfaceMap(gfx::Renderer&,jsd::Image,SurfaceMapChannel,int coarseEdge=256,float alphaCutoff=.5f);
using SurfaceSampler=std::function<SurfacePixel(float u,float v,uint32_t index)>;
// Generate relief on the city builder. Only GPU resource registration
// has to run on the thread that owns the graphics context.
struct BakedSurface {
    int size;
    std::vector<unsigned char> albedo,normal,roughness;
    SurfaceMaps upload(gfx::Renderer&,bool stream=false) &&;
};
BakedSurface shadeSurface(int size,float bump,const SurfaceSampler&,const std::function<void()>& heartbeat={});
SurfaceMaps bakeSurfaceMaps(gfx::Renderer&,int size,float bump,const SurfaceSampler&,bool stream=false,
                            const std::function<void()>& heartbeat={});
float tileNoise(float u,float v,int columns,int rows,uint32_t seed);
unsigned char surfaceByte(float);
}
