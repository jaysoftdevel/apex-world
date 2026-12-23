#pragma once

#include "finishes.hpp"
#include "surface_maps.hpp"

#include <algorithm>
#include <span>
#include <stdexcept>

namespace relay::scenery {

struct Art;

struct PreparedFinish {
    SurfaceMaps surface;
    gfx::TextureId emission{};
    // Reuse the physical wall relief and specular maps for both tenants.
    gfx::TextureId alternateColor{},alternateLight{};
};

constexpr int facadeResidentEdge(int base,int rows,unsigned channel) {
    if (!rows) return base;
    if (channel==0u) return std::max(base,rows>12?256:128);
    return channel==3u?std::max(base,128):base;
}

// Permanent night maps must retain individual window bays even on a
// 256-pixel preset. Select a whole authored mip, including 768-wide strips.
constexpr int facadeLightLevel(int edge,int rows,int qualityEdge) {
    const int limit=qualityEdge>=2048?qualityEdge:std::min(qualityEdge,rows>12?512:256);
    int level=0;
    while (edge>limit && edge>1) { edge/=2; ++level; }
    return level;
}

// Encode the faint reflected city light in the existing linear night map.
// Preserve the much brighter occupied rooms. This is a minimum, never an
// additive wash. The same cladding stays visible on the distant shell.
inline void bakeFacadeBounce(std::span<unsigned char> night,std::span<const unsigned char> color) {
    if (color.size()!=night.size() || color.size()%4u)
        throw std::invalid_argument("Facade lighting and colour dimensions disagree");
    constexpr unsigned fill[]{5,6,8};
    for (std::size_t p=0;p<night.size();p+=4u) {
        for (std::size_t c=0;c<3u;++c) {
            const unsigned v=color[p+c];
            // Approximate sRGB to linear for the bottom few codes only.
            const auto light=static_cast<unsigned char>((v*v*fill[c]+32512u)/65025u);
            night[p+c]=std::max(night[p+c],light);
        }
    }
}

struct FacadeOccupancy {
    int columns{},rows{};
    float probability{},floorVariation{};
    unsigned seed{};
};

// Ground is in view at any streaming distance, including immediately after
// fast travel. Keep its sRGB colour resident from the very first frame.
constexpr bool residentTurf(std::string_view name) {
    return name=="park-soil" || name=="sandy-loam" || name=="orchard-soil" ||
           name=="riparian-silt" || name=="cut-lawn" || name=="bank-grass" ||
           name=="orchard-grass" || name=="gravel-edge";
}

struct FinishTexture {
    std::string_view name;
    bool emissive=false;
    int coarseEdge=32;
    bool compressColor=true;
    FacadeOccupancy occupancy{};
    unsigned roomId{}; // One-based interior style for a second furnished backdrop.
};

PreparedFinish preparedFinish(Art& art,const std::filesystem::path& materials,std::string_view name,
                              bool emissive=false,int coarseEdge=32,bool compressColor=true,
                              FacadeOccupancy occupancy={});
// Prepare a bounded window on worker threads and register the results in catalog order.
std::vector<PreparedFinish> preparedFinishes(Art& art,const std::filesystem::path& materials,
                                             std::span<const FinishTexture> textures);
void bindFinish(Art& a,Finish slot,const SurfaceMaps& maps,float tileMetres,float normalScale,gfx::MaterialDetail detail={});
SurfaceMaps scannedFinish(Art& a,const std::filesystem::path& directory,const char* orm="arm.png");
void landscapeTexture(Art& a,const std::filesystem::path& assets);
void workshopMaterials(Art& a,const std::filesystem::path& assets,bool indoors);
void roadTextures(Art& a,const std::filesystem::path& assets);
void streetFinishes(Art& a,const std::filesystem::path& assets);
void foundryFinishes(Art& a,const std::filesystem::path& assets);
void outdoorFinishProfiles(Art& a);
void architectureFinishes(Art& a,const std::filesystem::path& assets);
void districtFinishes(Art& a,const std::filesystem::path& root);

SurfaceMaps textureSet(Art& a,const std::filesystem::path& color,const std::filesystem::path& normal,
                       const std::filesystem::path& orm);

} // namespace relay::scenery
