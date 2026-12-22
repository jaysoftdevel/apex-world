#pragma once

#include "parcels.hpp"
#include "architecture.hpp"
#include "building_infill.hpp"

#include <algorithm>
#include <cmath>

namespace relay::scenery {

void buildRearWing(Art& a,float w,float d,const BuildingDesign& design,unsigned seed,bool detailed=true);
void neighborhoodBuilding(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed,bool compact,unsigned style);

void ridgeFrontage(Art& art,const Parcel& house,const BuildingDesign& design,unsigned seed);

inline float neighborhoodWindowBays(float span,BuildingKind kind) {
    const float bay=kind==BuildingKind::House?3.60f:kind==BuildingKind::Workshop?4.65f:3.18f;
    return std::max(1.f,std::round(span/bay));
}

class NeighborhoodModels {
public:
    explicit NeighborhoodModels(Art& art) : art_(art) {}

    void place(const Parcel& plot,BuildingDesign& design,unsigned seed,unsigned buildingLod,
               bool wing=false,bool compact=false) {
        const auto form=wing?RoofForm::Shed:design.roof.form;
        const bool across=!wing && design.roof.across;
        const auto appearance=buildingFacadeAppearance(design,seed);
        const bool relief=!wing && infillMidrise(design);
        const unsigned style=relief?infillStyle(design,appearance.seed):seed%4u;
        // Offices omit the first front row for a through-glazed reception.
        // Keep them separate from opaque housing and shop prototypes.
        const bool reception=relief && design.kind==BuildingKind::Office;
        const auto key=relief?
            std::tuple{reception?BuildingKind::Office:BuildingKind::Apartments,design.floors,RoofForm::Flat,false,style,false,true,
                design.family==FacadeFamily::Glass?FacadeFamily::Glass:FacadeFamily::Concrete,true}:
            std::tuple{design.kind,wing?1:design.floors,form,across,style,wing,compact,design.family,false};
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
            if (form==RoofForm::Gable || form==RoofForm::Hip) prototype.roof.offset=0.f;
            model.roof=prototype.roof;
            cacheParts(model,prototype,seeds[style],wing,compact,style);
        }

        const float yaw=std::atan2(plot.front.x,plot.front.z);
        const float levels=float(wing?1:design.floors);
        const float heightScale=(BuildingDesign::base+design.floorHeight*levels)/
            (BuildingDesign::base+prototypeFloorHeight*levels);
        // recordBuilding builds the resident silhouette after placement.
        // Match the exact scaled pitch and shed direction of this prototype.
        if (!wing && slopedRoof(design.roof)) {
            design.roof.rise=model.roof.rise*heightScale;
            design.roof.offset=model.roof.offset;
        }
        const V3 scale{plot.width/prototypeWidth,heightScale,plot.depth/prototypeDepth};
        const auto transform=objectBasis(plot.center,yaw)*rf::compose({}, {}, scale);
        const auto scaled=[&](V3 p) { return V3{p.x*scale.x,p.y*scale.y,p.z*scale.z}; };
        const auto extents=[&](V3 p) {
            const auto v=scaled(p);
            const float s=std::abs(std::sin(yaw)),c=std::abs(std::cos(yaw));
            return V3{v.x*c+v.z*s,v.y,v.x*s+v.z*c};
        };
        for (const auto& part:model.parts) {
            if (facadeAtlas(part.finish)) {
                auto& mesh=art_.bucket[appearance.atlas];
                const auto start=mesh.vertices.size();
                mesh.add(part.vertices,transform,appearance.color);
                const float frontBays=neighborhoodWindowBays(plot.width,design.kind);
                const float sideBays=neighborhoodWindowBays(plot.depth,design.kind);
                const bool glazed=design.largeWindows();
                const auto faceSeed=[&](unsigned side) { return appearance.seed+side*43117u; };
                const std::array exposure{FacadeExposure(faceSeed(0),glazed),FacadeExposure(faceSeed(1),glazed),
                    FacadeExposure(faceSeed(2),glazed),FacadeExposure(faceSeed(3),glazed)};
                Color suite{};
                for (std::size_t i=0;i<part.vertices.size();++i) {
                    const auto& original=part.vertices[i];
                    auto& vertex=mesh.vertices[start+i];
                    const bool frontOrBack=original.n.z!=0.f;
                    const unsigned side=frontOrBack?unsigned(original.n.z<0.f):2u+unsigned(original.n.x<0.f);
                    const auto across=rf::cross(V3{0,1,0},original.n);
                    const float span=frontOrBack?prototypeWidth:prototypeDepth;
                    const float acrossWall=rf::dot(across,original.p)/span+.5f;
                    const float bay=acrossWall*(frontOrBack?frontBays:sideBays);
                    const FacadeUV uv(appearance.atlas,faceSeed(side));
                    // Stretch the whole window grid with the building, without cutting panes at corners.
                    if (relief) {
                        // Paired suites share blinds. A fresh seed for every plot
                        // prevents identical occupancy in repeated prototypes.
                        if (i%6u==0u) {
                            const unsigned key=faceSeed(side)+unsigned(i/6u)*751u;
                            const float dim=rf::mix(glazed?.48f:.72f,1.06f,random01(key+943u));
                            suite=colored(random01(key+811u)<.21f?Color{1.10f,1.f,.84f,1}:Color{},dim);
                        }
                        vertex.c=tint(vertex.c,suite);
                        vertex.u=uv.u(original.u);
                    } else vertex.u=uv.u(bay);
                    vertex.v=uv.v((original.p.y-BuildingDesign::base)/prototypeFloorHeight);
                    const float relativeHeight=(original.p.y-BuildingDesign::base)/(levels*prototypeFloorHeight);
                    vertex.c=exposure[side](vertex.c,acrossWall,relativeHeight);
                }
                continue;
            }
            const bool localFinish=design.quarter!=Quarter::Unspecified &&
                ((relief && part.finish==BuildingPlinth) || (!relief && part.finish==PaintedCladding));
            const bool roof=part.finish==SuburbanShingles || part.finish==TerracottaRoof ||
                part.finish==StandingSeamRoof || part.finish==RoofTile;
            // Keep the shared meshes but select a roof finish per property.
            // A painted facade should never tint the stone, tile or metal roof.
            unsigned finish=localFinish?unsigned(quarterFinish(design.quarter)):part.finish;
            Color paint=appearance.color;
            if (roof) {
                constexpr std::array clay{TerracottaRoof,RoofTile,SuburbanShingles,StandingSeamRoof,
                    SuburbanShingles,YardCedar,RoofTile,TerracottaRoof};
                constexpr std::array metal{StandingSeamRoof,CorrugatedMetal,StandingSeamRoof,CopperPanel};
                const unsigned sample=unsigned(65536.f*random01(seed+72187u));
                finish=design.kind==BuildingKind::Workshop || form==RoofForm::Shed?
                    metal[sample%metal.size()]:clay[sample%clay.size()];
                constexpr std::array tones{Color{.78f,.81f,.87f,1},Color{.68f,.74f,.79f,1},
                    Color{1.04f,.93f,.81f,1},Color{.92f,.97f,1.f,1},Color{.86f,.77f,.68f,1},
                    Color{.77f,.84f,.79f,1}};
                paint=colored(tones[sample/11u%tones.size()],rf::mix(.86f,1.12f,random01(seed+12467u)));
            }
            auto material=art_.buildingMaterial(finish);
            material.albedo=tint(material.albedo,paint);
            if (roof) {
                material.projection=gfx::TextureProjection::Triplanar;
                material.textureScale*=rf::mix(.88f,1.17f,random01(seed+91309u));
            }
            if (relief && part.finish==BuildingPlinth) material.castShadow=true;
            const bool fixture=material.emissive.r>0.f || material.emissive.g>0.f || material.emissive.b>0.f;
            art_.art.batches.push_back({part.mesh,material,rf::transformPoint(transform,part.center),
                extents(part.halfExtent),{},0.f,SceneryLayer::Buildings,ReflectiveSurface::None,0.f,fixture,false,transform});
            art_.art.batches.back().buildingLod=buildingLod;
            art_.art.batches.back().windowEmission=windowLightFinish(part.finish,true);
        }
        if (reception) placeParcel(art_,plot,SceneryLayer::Buildings,[&] {
            infillLobby(art_,plot,design,seed,false);
        },buildingLod);
        else if (!wing) art_.flush(SceneryLayer::Buildings,false,buildingLod);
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
        RoofPlan roof;
        std::vector<Part> parts;
        std::vector<OpaqueFacade> facades;
        std::vector<WorldObstacle> obstacles;
    };
    static constexpr float prototypeWidth=infillWidth,prototypeDepth=infillDepth,prototypeFloorHeight=infillFloor;
    Art& art_;
    std::map<std::tuple<BuildingKind,int,RoofForm,bool,unsigned,bool,bool,FacadeFamily,bool>,Model> models_;

    void cacheParts(Model& model,const BuildingDesign& design,unsigned seed,bool wing,bool compact,unsigned style) {
        const auto facadeStart=art_.art.opaqueFacades.size(),obstacleStart=art_.art.obstacles.size();
        if (wing) buildRearWing(art_,prototypeWidth,prototypeDepth,design,seed,false);
        else neighborhoodBuilding(art_,prototypeWidth,prototypeDepth,design,seed,compact,style);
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
            const bool individualWindows=facadeAtlas(finish);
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
