#pragma once

#include "finishes.hpp"
#include "surface_maps.hpp"

namespace relay::scenery {

struct Art;

struct PreparedFinish {
    SurfaceMaps surface;
    gfx::TextureId emission{};
};

constexpr int facadeResidentEdge(int base,int rows,unsigned channel) {
    if (!rows) return base;
    if (channel==0u) return std::max(base,rows>12?256:128);
    return channel==3u?std::max(base,128):base;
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
