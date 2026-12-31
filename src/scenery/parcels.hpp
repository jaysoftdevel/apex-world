#pragma once

#include "art.hpp"
#include "building_design.hpp"
#include "parcel_light.hpp"

#include <cstdint>
#include <optional>
#include <unordered_map>

namespace relay::scenery {

struct Parcel {
    V3 center,front,right;
    float width,depth;
    V3 at(float x,float z) const { return center+right*x+front*z; }
};

struct ParcelLayout {
    Parcel main;
    std::optional<Parcel> rearWing;
};
ParcelLayout planFootprint(const Parcel& lot,BuildingKind kind,bool rural,unsigned seed);
bool overlap(const Parcel& a,const Parcel& b);

class Parcels {
public:
    bool occupied(const Parcel& parcel) const {
        const auto [left,right,bottom,top]=cells(parcel);
        for (int z=bottom;z<=top;++z) {
            for (int x=left;x<=right;++x) {
                const auto found=index_.find(key(x,z));
                if (found==index_.end()) continue;
                for (const auto i:found->second)
                    if (overlap(parcel,lots_[i])) return true;
            }
        }
        return false;
    }

    void insert(const Parcel& parcel) {
        const auto [left,right,bottom,top]=cells(parcel);
        const auto i=lots_.size();
        lots_.push_back(parcel);
        for (int z=bottom;z<=top;++z)
            for (int x=left;x<=right;++x)
                index_[key(x,z)].push_back(i);
    }

private:
    // Lookups never depend on bucket order. Preserve the original cell bounds
    // and insertion order within each cell for deterministic lot placement.
    static std::uint64_t key(int x,int z) {
        return (std::uint64_t(std::uint32_t(x))<<32) | std::uint32_t(z);
    }
    static std::array<int,4> cells(const Parcel& parcel) {
        const float x=(std::abs(parcel.right.x)*parcel.width+std::abs(parcel.front.x)*parcel.depth)*.50f+1.5f;
        const float z=(std::abs(parcel.right.z)*parcel.width+std::abs(parcel.front.z)*parcel.depth)*.50f+1.5f;
        const auto cell=[](float p) { return int(std::floor(p/44.f)); };
        return {cell(parcel.center.x-x),cell(parcel.center.x+x),cell(parcel.center.z-z),cell(parcel.center.z+z)};
    }
    std::vector<Parcel> lots_;
    std::unordered_map<std::uint64_t,std::vector<std::size_t>> index_;
};

struct Frontage {
    MapStreetAccess line;
    Parcel walk;
};
bool fitsResidentialApproach(const CityLayout& city,const PavingGrid& grid,const Frontage& access,V3 front);
void paveStreetAccess(Art& a,const CityLayout& city,const Frontage& access,Finish surface,bool levelEntrance,
                      std::optional<V3> houseFront={});
void recreationPark(Art& a,const CityLayout& city,const Parcel& plot,unsigned seed,bool urban,
                    bool visuals,bool physics);
Parcels cityBlocks(Art& a,const CityLayout& city,const LoadingProgress& progress={});

void placeParcel(Art& a,const Parcel& plot,SceneryLayer layer,const auto& build,unsigned buildingLod=~0u) {
    const float yaw=std::atan2(plot.front.x,plot.front.z);
    const auto firstObstacle=a.art.obstacles.size(),firstLight=a.art.lights.size(),firstPlume=a.art.plumes.size();
    const auto firstSign=a.art.signs.size();
    const auto firstFacade=a.art.opaqueFacades.size();
    std::array<std::size_t,Count> begin{};
    for (unsigned slot=0;slot<Count;++slot) begin[slot]=a.bucket[slot].vertices.size();
    build();
    const bool architecture=layer==SceneryLayer::Buildings || layer==SceneryLayer::ArchitectureDetail;
    const auto walls=std::span<const OpaqueFacade>(a.art.opaqueFacades).subspan(firstFacade);
    const ParcelLight daylight(architecture?walls:std::span<const OpaqueFacade>{});
    for (unsigned slot=0;slot<Count;++slot) {
        auto& vertices=a.bucket[slot].vertices;
        if (vertices.size()<=begin[slot]) continue;
        // Never bake window masks, signs, paint, glazing or light emitters.
        const bool matte=architecture && (slot==Cement || slot==Brick || slot==Stone || slot==Stucco ||
            slot==Timber || slot==Siding || slot==Roof || slot==RoofTile || slot==CorrugatedMetal ||
            (slot>=RedBrick && slot<=BattenCladding) || slot==TerracottaRoof || slot==GravelRoof);
        for (std::size_t j=begin[slot];j<vertices.size();++j) {
            auto& vertex=vertices[j];
            if (matte) vertex.c=daylight.shade(vertex.c,vertex.p,vertex.n);
            vertex.p=plot.center+rf::rotate(vertex.p,yaw);
            vertex.n=rf::rotate(vertex.n,yaw);
        }
    }
    for (std::size_t i=firstObstacle;i<a.art.obstacles.size();++i) {
        auto& shape=a.art.obstacles[i];
        shape.position=plot.center+rf::rotate(shape.position,yaw);
        shape.yaw+=yaw;
    }
    for (std::size_t i=firstLight;i<a.art.lights.size();++i) {
        auto& light=a.art.lights[i];
        light.position=plot.center+rf::rotate(light.position,yaw);
        light.direction=rf::rotate(light.direction,yaw);
        light.sourceSpan=rf::rotate(light.sourceSpan,yaw);
        light.sourceCrossSpan=rf::rotate(light.sourceCrossSpan,yaw);
    }
    for (std::size_t i=firstPlume;i<a.art.plumes.size();++i) {
        auto& plume=a.art.plumes[i];
        plume.position=plot.center+rf::rotate(plume.position,yaw);
        plume.velocity=rf::rotate(plume.velocity,yaw);
    }
    for (std::size_t i=firstSign;i<a.art.signs.size();++i) {
        auto& sign=a.art.signs[i];
        sign.center=plot.center+rf::rotate(sign.center,yaw);
        sign.normal=rf::rotate(sign.normal,yaw);
    }
    for (std::size_t i=firstFacade;i<a.art.opaqueFacades.size();++i) {
        auto& face=a.art.opaqueFacades[i];
        face.corner=plot.center+rf::rotate(face.corner,yaw);
        face.horizontal=rf::rotate(face.horizontal,yaw);
        face.vertical=rf::rotate(face.vertical,yaw);
        face.normal=rf::rotate(face.normal,yaw);
        face.buildingLod=buildingLod;
    }
    a.flush(layer,false,buildingLod);
}

} // namespace relay::scenery
