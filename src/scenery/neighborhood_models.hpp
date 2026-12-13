#pragma once

#include "parcels.hpp"
#include "architecture.hpp"

#include <algorithm>
#include <cmath>

namespace relay::scenery {

void buildRearWing(Art& a,float w,float d,const BuildingDesign& design,unsigned seed,bool detailed=true);
Finish neighborhoodFacade(BuildingKind kind,unsigned seed);
void neighborhoodBuilding(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed,bool compact,Finish atlas);

inline float neighborhoodWindowBays(float span,BuildingKind kind) {
    const float bay=kind==BuildingKind::House?3.60f:kind==BuildingKind::Workshop?4.65f:3.18f;
    return std::max(1.f,std::round(span/bay));
}

class NeighborhoodModels {
public:
    explicit NeighborhoodModels(Art& art) : art_(art) {}

    void place(const Parcel& plot,const BuildingDesign& design,unsigned seed,unsigned buildingLod,
               bool wing=false,bool compact=false) {
        const auto form=wing?RoofForm::Shed:design.roof.form;
        const bool across=!wing && design.roof.across;
        const unsigned style=seed%4u;
        const auto atlas=neighborhoodFacade(design.kind,seed);
        const bool narrowGrid=!wing && !compact && facadeColumns(atlas)==8;
        const auto key=std::tuple{design.kind,wing?1:design.floors,form,across,style,wing,compact,narrowGrid};
        auto [found,inserted]=models_.try_emplace(key);
        auto& model=found->second;
        if (inserted) {
            constexpr std::array seeds{317u,571u,813u,1241u};
            auto prototype=design;
            prototype.color={1,1,1,1};
            prototype.floorHeight=prototypeFloorHeight;
            prototype.floors=wing?1:design.floors;
            prototype.foundation=4.4f;
            prototype.roof=planRoof(prototype.kind,prototypeWidth,prototypeDepth,seeds[style],false);
            prototype.roof.form=form;
            prototype.roof.across=across;
            cacheParts(model,prototype,seeds[style],wing,compact,atlas);
        }

        const float yaw=std::atan2(plot.front.x,plot.front.z);
        const float levels=float(wing?1:design.floors);
        const float heightScale=(BuildingDesign::base+design.floorHeight*levels)/
            (BuildingDesign::base+prototypeFloorHeight*levels);
        const V3 scale{plot.width/prototypeWidth,heightScale,plot.depth/prototypeDepth};
        const auto transform=objectBasis(plot.center,yaw)*rf::compose({}, {}, scale);
        const auto scaled=[&](V3 p) { return V3{p.x*scale.x,p.y*scale.y,p.z*scale.z}; };
        const auto extents=[&](V3 p) {
            const auto v=scaled(p);
            const float s=std::abs(std::sin(yaw)),c=std::abs(std::cos(yaw));
            return V3{v.x*c+v.z*s,v.y,v.x*s+v.z*c};
        };
        for (const auto& part:model.parts) {
            const bool cladding=facadeAtlas(part.finish);
            const unsigned finish=cladding?unsigned(atlas):part.finish;
            if (compact && cladding) {
                auto& mesh=art_.bucket[finish];
                const auto start=mesh.vertices.size();
                mesh.add(part.vertices,transform,design.color);
                const float frontBays=neighborhoodWindowBays(plot.width,design.kind);
                const float sideBays=neighborhoodWindowBays(plot.depth,design.kind);
                for (std::size_t i=0;i<part.vertices.size();++i) {
                    const auto& original=part.vertices[i];
                    auto& vertex=mesh.vertices[start+i];
                    const bool frontOrBack=original.n.z!=0.f;
                    const unsigned side=frontOrBack?unsigned(original.n.z<0.f):2u+unsigned(original.n.x<0.f);
                    const auto across=rf::cross(V3{0,1,0},original.n);
                    const float span=frontOrBack?prototypeWidth:prototypeDepth;
                    const float acrossWall=rf::dot(across,original.p)/span+.5f;
                    const float bay=acrossWall*(frontOrBack?frontBays:sideBays);
                    const FacadeUV uv(finish,seed/23u+side*7u,seed/317u+side*3u);
                    // Stretch the whole window grid with the building, without cutting panes at corners.
                    vertex.u=uv.u(bay);
                    vertex.v=uv.v((original.p.y-BuildingDesign::base)/prototypeFloorHeight);
                    const float relativeHeight=original.p.y/(BuildingDesign::base+levels*prototypeFloorHeight);
                    const bool glazed=design.kind==BuildingKind::Office || design.kind==BuildingKind::Tower;
                    vertex.c=facadeExposure(vertex.c,seed+side*7933u,acrossWall,relativeHeight,glazed);
                }
                continue;
            }
            auto material=art_.finish[finish];
            material.albedo={material.albedo.r*design.color.r,material.albedo.g*design.color.g,
                material.albedo.b*design.color.b,material.albedo.a};
            const bool fixture=material.emissive.r>0.f || material.emissive.g>0.f || material.emissive.b>0.f;
            art_.art.batches.push_back({part.mesh,material,rf::transformPoint(transform,part.center),
                extents(part.halfExtent),{},0.f,SceneryLayer::Buildings,ReflectiveSurface::None,0.f,fixture,false,transform});
            art_.art.batches.back().facadeAtlas=cladding;
            art_.art.batches.back().buildingLod=buildingLod;
        }
        if (compact) art_.flush(SceneryLayer::Buildings,false,buildingLod);
        for (const auto& face:model.facades)
            art_.art.opaqueFacades.push_back({rf::transformPoint(transform,face.corner),
                rf::transformVector(transform,face.horizontal),rf::transformVector(transform,face.vertical),
                rf::rotate(face.normal,yaw),buildingLod});
        for (const auto& obstacle:model.obstacles) {
            const auto local=obstacle.position;
            auto center=rf::transformPoint(transform,local),extent=scaled(obstacle.halfExtent);
            if (local.y-obstacle.halfExtent.y<0.f) {
                const float ground=plot.center.y-design.foundation;
                const float roof=center.y+extent.y;
                extent.y=(roof-ground)*.5f;
                center.y=ground+extent.y;
            }
            art_.art.obstacles.push_back({center,extent,yaw});
        }
    }

private:
    struct Part {
        gfx::MeshId mesh;
        unsigned finish;
        V3 center,halfExtent;
        Mesh vertices;
    };
    struct Model {
        std::vector<Part> parts;
        std::vector<OpaqueFacade> facades;
        std::vector<WorldObstacle> obstacles;
    };
    static constexpr float prototypeWidth=11.5f,prototypeDepth=12.f,prototypeFloorHeight=3.25f;
    Art& art_;
    std::map<std::tuple<BuildingKind,int,RoofForm,bool,unsigned,bool,bool,bool>,Model> models_;

    void cacheParts(Model& model,const BuildingDesign& design,unsigned seed,bool wing,bool compact,Finish atlas) {
        const auto facadeStart=art_.art.opaqueFacades.size(),obstacleStart=art_.art.obstacles.size();
        if (wing) buildRearWing(art_,prototypeWidth,prototypeDepth,design,seed,false);
        else neighborhoodBuilding(art_,prototypeWidth,prototypeDepth,design,seed,compact,atlas);
        auto& facades=art_.art.opaqueFacades;
        auto& obstacles=art_.art.obstacles;
        model.facades.assign(facades.begin()+facadeStart,facades.end());
        model.obstacles.assign(obstacles.begin()+obstacleStart,obstacles.end());
        facades.resize(facadeStart);
        obstacles.resize(obstacleStart);
        for (unsigned finish=0;finish<art_.bucket.size();++finish) {
            auto& vertices=art_.bucket[finish].vertices;
            if (vertices.empty()) continue;
            const auto [low,high]=Art::limits(vertices);
            gfx::MeshId mesh{};
            const bool individualWindows=compact && facadeAtlas(finish);
            if (!individualWindows) {
                const auto indexed=gfx::indexTriangleSoup(vertices);
                mesh=art_.uploadToRenderer([&](auto& renderer) {
                    return renderer.createIndexedMesh(indexed.vertices,indexed.indices);
                });
            }
            model.parts.push_back({mesh,finish,(low+high)*.5f,(high-low)*.5f,
                individualWindows?std::move(vertices):Mesh{}});
            vertices.clear();
        }
    }
};

} // namespace relay::scenery
