#include "city/stadium.hpp"
#include "city/port.hpp"
#include "vegetation.hpp"
#include "vegetation_maps.hpp"
#include "grove_maps.hpp"
#include "roads.hpp"
#include "signs.hpp"
#include "coastal_landscape.hpp"
#include "highway_groves.hpp"
#include "materials.hpp"
#include "city_queue.hpp"
#include "obstacle_grid.hpp"

#include <algorithm>
#include <bit>
#include <jsd/assets.hpp>
#include <limits>
#include <memory>
#include <type_traits>

namespace relay::scenery {

struct ScannedRock {
    gfx::MeshId fine,coarse;
    gfx::Material material;
    V3 size;
};

ScannedRock scannedRock(Art& a,const std::filesystem::path& root,std::string_view name) {
    const auto load=[&](std::string_view lod) { return jsd::loadGltf(root/(std::string(name)+std::string(lod)+".gltf"),root); };
    auto near=load("-near"),far=load("-far");
    auto& fine=near.meshes.at(0).vertices;
    auto& coarse=far.meshes.at(0).vertices;
    const auto [low,high]=Art::limits(fine);
    const V3 origin{(low.x+high.x)*.5f,low.y,(low.z+high.z)*.5f};
    const V3 span=high-low;
    const float unit=std::max({span.x,span.y,span.z});
    for (auto* mesh:{&fine,&coarse})
        for (auto& v:*mesh) v.p=(v.p-origin)/unit;
    const auto& source=near.materials.at(near.meshes.front().material);
    auto material=source.material;
    material.albedo={.80f,.77f,.73f,1};
    const auto texture=[&](int image,SurfaceMapChannel channel) {
        return a.uploadToRenderer([&](auto& renderer) {
            return stageSurfaceMap(renderer,std::move(near.images.at(std::size_t(image))),channel);
        });
    };
    material.albedoTexture=texture(source.albedo,SurfaceMapChannel::Albedo);
    material.normalTexture=texture(source.normal,SurfaceMapChannel::Normal);
    material.ormTexture=texture(source.orm,SurfaceMapChannel::Orm);
    material.surfaceWorld=false;
    material.normalScale=.72f;
    material.roughness=.94f;
    material.doubleSided=false;
    material.detail={29.f,.17f,.19f,.14f};
    const auto detailed=a.uploadToRenderer([&](auto& renderer) { return renderer.stageMesh(std::move(fine)); });
    const auto simplified=a.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(coarse); });
    return {detailed,simplified,material,span/unit};
}

void grassTuft(Art& a,V3 p,float size,uint32_t seed,Color shade) {
    auto& blades=a.bucket[MeadowGrass];
    for (unsigned i=0;i<7;++i) {
        const auto key=seed+i*859u;
        const float angle=2.399963f*float(i)+random01(seed)*6.283185f+(random01(key+5u)-.5f)*.7f;
        const float wide=size*rf::mix(.012f,.026f,random01(key+2u));
        const float tall=size*rf::mix(.48f,1.10f,random01(key+9u));
        const V3 bend{std::cos(angle),0,std::sin(angle)},cross{-bend.z,0,bend.x};
        const V3 root=p+bend*(size*rf::mix(.027f,.18f,random01(key+3u)));
        const V3 middle=root+(V3{0,.56f,0}+bend*.12f)*tall;
        const V3 tip=root+(V3{0,1,0}+bend*(.30f+random01(key+7u)*.23f))*tall;
        const V3 lowerNormal=rf::normalized(V3{0,.29f,0}-bend),upperNormal=rf::normalized(V3{0,.79f,0}-bend);
        const auto base=colored(shade,.48f),top=colored(shade,.86f+.19f*random01(key));
        const gfx::Vertex l{root-cross*wide,lowerNormal,base,0,0},r{root+cross*wide,lowerNormal,base,1,0};
        const gfx::Vertex m{middle-cross*wide*.62f,upperNormal,shade,0,.52f},q{middle+cross*wide*.62f,upperNormal,shade,1,.52f};
        const gfx::Vertex t{tip,upperNormal,top,.5f,1};
        blades.smoothQuad(l,r,q,m);
        blades.smoothQuad(m,q,t,t);
    }
}

void vergeGrasses(Art& art,V3 center,float size,unsigned seed) {
    auto& blades=art.bucket[FineGrass];
    for (unsigned i=0;i<11;++i) {
        const unsigned key=seed+i*16747u;
        const float turn=2.f*rf::pi*random01(key);
        const V3 outward{std::cos(turn),0,std::sin(turn)},across{-outward.z,0,outward.x};
        const float height=size*rf::mix(.42f,1.10f,random01(key+1u));
        const float bend=height*rf::mix(.18f,.76f,random01(key+2u));
        const float halfWidth=size*rf::mix(.014f,.039f,random01(key+3u));
        const V3 root=center+outward*(size*.46f*random01(key+4u));
        const Color green{rf::mix(.30f,.58f,random01(key+5u)),
            rf::mix(.46f,.66f,random01(key+6u)),rf::mix(.17f,.27f,random01(key+7u)),1};
        const auto blade=[&](float t,float side) {
            const V3 normal=rf::normalized(V3{0,.23f+1.15f*t,0}-outward*.76f);
            return gfx::Vertex{root+V3{0,height*(1.15f*t-.15f*t*t),0}+outward*(bend*t*t)+
                across*(side*halfWidth*(1.f-t)),normal,colored(green,.57f+.55f*t),side*.5f+.5f,t};
        };
        blades.smoothQuad(blade(0,-1),blade(0,1),blade(.35f,1),blade(.35f,-1));
        blades.smoothQuad(blade(.35f,-1),blade(.35f,1),blade(.72f,1),blade(.72f,-1));
        blades.smoothQuad(blade(.72f,-1),blade(.72f,1),blade(1,0),blade(1,0));
    }
}

void blossom(Art& art,V3 root,float height,unsigned seed,Color petals) {
    const V3 up{0,1,0};
    const float spin=2.f*rf::pi*random01(seed);
    const V3 lean{std::cos(spin),0,std::sin(spin)},side{-lean.z,0,lean.x};
    const V3 crown=root+(up+lean*.24f)*height;
    const V3 heel=root+up*(height*.43f);
    auto& green=art.bucket[FineGrass];
    for (const auto& axis:{side,lean}) {
        const auto stem=[&](V3 p,float radius,float t,float s) {
            return gfx::Vertex{p+axis*(s*radius),up,{.25f,.40f,.14f,1},s*.5f+.5f,t};
        };
        green.smoothQuad(stem(root,.0044f,0,-1),stem(root,.0044f,0,1),
            stem(heel,.0036f,.46f,1),stem(heel,.0036f,.46f,-1));
        green.smoothQuad(stem(heel,.0036f,.46f,-1),stem(heel,.0036f,.46f,1),
            stem(crown,.0025f,1,1),stem(crown,.0025f,1,-1));
    }
    for (const float sign:{1.f,-1.f}) {
        const V3 start=rf::mix(root,heel,sign>0.f?.69f:.91f);
        const V3 spread=(lean*sign+up*.62f)*height;
        const V3 mid=start+spread*.18f,tip=start+spread*.37f;
        const Color leaf{.32f,.48f,.19f,1};
        green.smoothQuad({start,up,colored(leaf,.80f),.5f,.34f},{mid+side*(height*.046f),up,leaf,0,.49f},
            {tip,up,leaf,.5f,.66f},{mid-side*(height*.046f),up,leaf,1,.49f});
    }
    auto& flowers=art.bucket[FlowerPetals];
    const V3 normal=rf::normalized(up+lean*.48f);
    const V3 across=rf::cross(side,normal);
    const float radius=rf::mix(.027f,.051f,random01(seed+17u)),eye=radius*.29f;
    const Color pollen{.95f,.61f,.105f,1};
    for (unsigned i=0;i<6;++i) {
        const float angle=spin+2.f*rf::pi*float(i)/6.f;
        const V3 direction=side*std::cos(angle)+across*std::sin(angle);
        const V3 width=rf::cross(normal,direction);
        const auto vertex=[&](float distance,float lateral,float cup,Color color) {
            return gfx::Vertex{crown+direction*distance+width*lateral+normal*cup,normal,color,.5f,1.f};
        };
        const auto inside=vertex(eye,0,0,colored(petals,.71f));
        const auto left=vertex(radius*.68f,-radius*.26f,radius*.14f,petals);
        const auto right=vertex(radius*.68f,radius*.26f,radius*.14f,petals);
        const auto tip=vertex(radius,0,radius*.22f,colored(petals,1.04f));
        flowers.smoothQuad(inside,left,tip,right);
        flowers.triangle(crown+normal*.002f,
            crown+direction*eye,crown+(direction*.5f+width*.866025f)*eye,pollen,normal,{.5f,1.f},{0,1},{1,1});
    }
}

static void islandGrass(Art& a,V3 foot,float height,unsigned seed) {
    const Color green=seed%3u?Color{.63f,.85f,.38f,1}:Color{.81f,.73f,.37f,1};
    grassTuft(a,foot,height,seed,green);
    vergeGrasses(a,foot,height*.90f,seed+43u);
    // Flat blades with forked, golden seed heads survive at road speed.
    auto& blades=a.bucket[FineGrass];
    for (unsigned i=0;i<13;++i) {
        const auto key=seed+517u*i;
        const float angle=2.399963f*i+random01(key);
        const V3 side{std::cos(angle),0,std::sin(angle)},across{-side.z,0,side.x};
        const auto h=height*(.73f+.59f*random01(key+1u));
        const auto root=foot+side*(.14f*h);
        const auto mid=root+V3{0,.74f*h,0}+side*(.21f*h);
        const auto tip=mid+V3{0,.24f*h,0}+side*(.29f*h);
        const auto w=across*(.047f*h);
        const auto normal=rf::normalized(V3{0,.79f,0}-side);
        const Color straw=i%4u?green:Color{.99f,.79f,.39f,1};
        blades.triangle(root-w,root+w,mid+w*.58f,colored(green,.69f),normal);
        blades.triangle(root-w,mid+w*.58f,mid-w*.58f,green,normal);
        blades.triangle(mid-w*.58f,mid+w*.58f,tip,straw,normal);
    }
}

void plantedFlowers(Art& art,V3 center,V3 along,float length,float width,unsigned seed,unsigned count) {
    constexpr std::array palettes{
        std::array{Color{.99f,.94f,.81f,1},Color{.91f,.65f,.24f,1},Color{.91f,.87f,.73f,1}},
        std::array{Color{.65f,.37f,.85f,1},Color{.79f,.54f,.91f,1},Color{.91f,.74f,.85f,1}},
        std::array{Color{.88f,.33f,.34f,1},Color{.98f,.57f,.44f,1},Color{.95f,.85f,.67f,1}}
    };
    const V3 across=rf::cross(along,V3{0,1,0});
    for (unsigned i=0;i<count;++i) {
        const unsigned key=seed+i*9173u;
        const V3 root=center+along*((random01(key)-.5f)*length)+across*((random01(key+7u)-.5f)*width);
        const auto& palette=palettes[seed%palettes.size()];
        blossom(art,root,rf::mix(.18f,.47f,random01(key+8u)),key,palette[(key/7u)%palette.size()]);
    }
}

static StaticBatch plantMesh(Art& a,Finish finish,SceneryLayer layer) {
    auto& vertices=a.bucket[finish].vertices;
    const auto [low,high]=Art::limits(vertices);
    a.upload(vertices,finish,layer,low,high);
    auto batch=std::move(a.art.batches.back());
    a.art.batches.pop_back();
    a.art.preparedMeshes.push_back(batch.mesh);
    return batch;
}

static void plant(Art& a,StaticBatch batch,V3 root,float yaw,float size,Color tint={}) {
    const auto model=objectBasis(root,yaw)*rf::compose({},{},{size,size,size});
    const auto bounds=batch.halfExtent*size;
    const float cosine=std::abs(std::cos(yaw)),sine=std::abs(std::sin(yaw));
    batch.center=rf::transformPoint(model,batch.center);
    batch.halfExtent={bounds.x*cosine+bounds.z*sine,bounds.y,bounds.x*sine+bounds.z*cosine};
    batch.material.albedo={batch.material.albedo.r*tint.r,batch.material.albedo.g*tint.g,
        batch.material.albedo.b*tint.b,batch.material.albedo.a};
    batch.model=model;
    a.art.batches.push_back(std::move(batch));
}

// Store each combination of blades and flowers just once. The island
// layout supplies distinct positions, rotations, sizes and colour groups.
IslandPlants::IslandPlants(Art& a) {
    for (unsigned i=0;i<swaths.size();++i) {
        const unsigned key=i*317u+242u;
        for (unsigned j=0;j<4;++j) {
            const float theta=2.399963f*j+random01(key+j);
            const float radius=j==0?0.f:.58f+.23f*random01(key+6u+j);
            islandGrass(a,{std::sin(theta)*radius,0,std::cos(theta)*radius*.56f},
                .62f+.48f*random01(key+14u+j),key+771u*j);
        }
        plantedFlowers(a,{},{1,0,0},1.42f,.77f,key-key%3u+i%3u,7u);
        // All three components here are untextured, two-sided leaf geometry.
        auto& dst=a.bucket[FineGrass].vertices;
        for (auto part:{MeadowGrass,FlowerPetals}) {
            auto& src=a.bucket[part].vertices;
            dst.insert(dst.end(),src.begin(),src.end());
            src.clear();
        }
        swaths[i]=plantMesh(a,FineGrass,SceneryLayer::VegetationDetail);
    }
}

void ornamentalGrasses(Art& a,const IslandPlants& plants,V3 root,float yaw,float size,unsigned style) {
    plant(a,plants.swaths[style],root,yaw,size);
}

void lowShrub(Art& a,V3 center,float size,unsigned key,Color tint) {
    // Uneven crowns, dark lower branches and lighter growth on the sun-facing tips.
    // Use a compact mesh for the silhouette and folded leaf pairs only up close.
    static const Mesh form=[] {
        auto mesh=gfx::makeSphere(7,4);
        for (auto& vertex:mesh) {
            const auto v=vertex.p;
            const float wobble=std::sin(15.f*v.z+11.f*v.y)*std::sin(13.f*v.x-7.f*v.z);
            vertex.p=v*(1.f+.17f*wobble);
            vertex.c=colored({1,1,1,1},.87f+.46f*v.y+.17f*wobble);
        }
        return mesh;
    }();
    for (unsigned i=0;i<3u;++i) {
        const unsigned seed=key+i*653u;
        const float angle=6.283185f*random01(seed);
        const V3 side{std::cos(angle),0,std::sin(angle)};
        const auto p=center+side*(i?.33f*size:0.f)+V3{0,i?0.f:.12f*size,0};
        const auto extent=V3{1.05f,.52f+.28f*random01(seed+1u),.83f}*size;
        const auto pose=objectBasis(p,angle)*rf::compose({}, {},extent);
        a.bucket[Foliage].add(form,pose,colored(tint,.84f+.32f*random01(seed+3u)));
        for (unsigned j=0;j<15u;++j) {
            const float yaw=angle+2.39996f*j;
            const V3 radial{std::cos(yaw),0,std::sin(yaw)},across{-radial.z,0,radial.x};
            const float r=.12f+.34f*random01(seed+j*197u);
            const V3 foot=rf::transformPoint(pose,{r*radial.x,std::sqrt(.25f-r*r)-.065f,r*radial.z});
            const V3 tip=foot+(radial*.112f+V3{0,.137f,0})*size;
            const V3 ridge=rf::mix(foot,tip,.6f)+V3{0,.02f*size,0};
            const V3 spread=across*(.051f*size);
            const auto color=colored(tint,.37f+.44f*random01(seed+j*11u));
            auto& leaves=a.bucket[FineGrass];
            leaves.triangle(foot,ridge-spread,tip,color,rf::normalized(V3{0,1,0}-radial-across*.3f));
            leaves.triangle(foot,tip,ridge+spread,colored(color,.73f),rf::normalized(V3{0,1,0}-radial+across*.3f));
        }
    }
}

void landscapeDetails(Art& a,const CityLayout& city,const std::filesystem::path& assets) {
    const auto root=assets/"scans";
    const std::array rocks{scannedRock(a,root,"namaqualand_boulder_02"),scannedRock(a,root,"rock_07")};
    a.material(MeadowGrass,{.52f,.62f,.37f,1},.93f,false);
    a.finish[MeadowGrass].doubleSided=true;
    a.finish[MeadowGrass].windStrength=.046f;
    a.finish[MeadowGrass].sheen=.08f;
    a.finish[MeadowGrass].diffuseWrap=.43f;
    a.finish[MeadowGrass].temporalReactive=true;
    struct VergePlants {
        StaticBatch grass,blades,stems,flowers;
    };
    const auto models=std::make_shared<std::array<VergePlants,12>>();
    for (unsigned i=0;i<models->size();++i) {
        const auto seed=i*331u+197u;
        grassTuft(a,{},1.f,seed,{1.f,.82f,1.f,1.f});
        (*models)[i].grass=plantMesh(a,MeadowGrass,SceneryLayer::Clutter);
        vergeGrasses(a,{},1.f,seed);
        (*models)[i].blades=plantMesh(a,FineGrass,SceneryLayer::VegetationDetail);
        plantedFlowers(a,{},{0.f,0.f,1.f},.52f,.45f,seed,5);
        (*models)[i].stems=plantMesh(a,FineGrass,SceneryLayer::VegetationDetail);
        (*models)[i].flowers=plantMesh(a,FlowerPetals,SceneryLayer::VegetationDetail);
    }
    // Rocks must honor the colliders already recorded for parcels, roads and vegetation.
    // Index their horizontal reach once, including the largest rock clearance.
    std::map<std::pair<int,int>,std::vector<std::size_t>> rockClearance;
    const auto cell=[](float metres) { return int(std::floor(metres/24.f)); };
    const auto reserveRockSpace=[&](std::size_t index) {
        const auto& obstacle=a.art.obstacles[index];
        const auto p=obstacle.position;
        const float reach=std::hypot(obstacle.halfExtent.x,obstacle.halfExtent.z)+.70f*(.65f+1.7f);
        for (int x=cell(p.x-reach);x<=cell(p.x+reach);++x)
            for (int z=cell(p.z-reach);z<=cell(p.z+reach);++z)
                rockClearance[{x,z}].push_back(index);
    };
    for (std::size_t index=0;index<a.art.obstacles.size();++index) reserveRockSpace(index);
    for (unsigned streetId=0;streetId<city.streets().size();++streetId) {
        const auto& street=city.streets()[streetId];
        if (street.kind==StreetKind::Bridge || street.rampDirection) continue;
        const float spacing=street.outskirts?32.f:18.f;
        for (float s=13.f;s<street.length-10.f;s+=spacing) {
            const auto seed=streetId*23747u+unsigned(s*331.f);
            const float side=seed%2u?1.f:-1.f;
            const float verge=street.halfWidth+street.sidewalk;
            auto point=street.at(s,side*(verge+.8f+1.9f*random01(seed+29u)));
            if (stadium::reserved(point,3.f) || port::reserved(point.x,point.z) || city.sidewalkClearance(point)<.41f || city.waterDistance(point.x,point.z)<.25f ||
                city.occupiesService(point,.8f)) continue;
            const auto renderPlants=[&a,&city,&street,models,point,s,seed] {
                const V3 along=street.tangent(s),lateral=street.lateral(s);
                const float patchWidth=street.outskirts?1.09f:.56f;
                for (unsigned i=0;i<4;++i) {
                    const unsigned key=seed+i*179u;
                    auto tuft=point+along*((float(i)-1.5f)*.61f+(random01(key+2u)-.5f)*.51f)+
                        lateral*((random01(key+4u)-.5f)*patchWidth);
                    if (city.sidewalkClearance(tuft)<.32f || city.waterDistance(tuft.x,tuft.z)<.25f ||
                        (a.elevatedRoads && a.elevatedRoads->reserves(tuft,.42f))) continue;
                    tuft.y=a.pavingGrid.elevation(city,tuft)-.006f;
                    const float growth=random01(key+7u);
                    const auto& model=(*models)[(seed+i*17u)%models->size()];
                    const float yaw=random01(key+11u)*2.f*rf::pi;
                    const float height=(street.outskirts?.17f:.09f)+.17f*growth;
                    const float shade=random01(key+13u);
                    const Color tint{.76f+.20f*shade,.79f+.20f*shade,.58f+.21f*shade,1};
                    plant(a,model.grass,tuft,yaw,height,tint);
                    if (growth>.14f) plant(a,model.blades,tuft,yaw,height*1.12f,tint);
                    if (i%2u==0u && seed%5u<=1u && city.sidewalkClearance(tuft)>.58f) {
                        const float angle=std::atan2(along.x,along.z)+(random01(key+17u)-.5f)*.8f;
                        const float crop=.78f+.27f*growth;
                        plant(a,model.stems,tuft,angle,crop);
                        plant(a,model.flowers,tuft,angle,crop);
                    }
                }
            };
            // Screen the whole patch while the placement index is alive.
            // Deferred geometry workers must never query or rebuild that index.
            const auto bed=V3{point.x,a.pavingGrid.elevation(city,point),point.z};
            if (a.fixtureFits(bed,1.58f,1.08f)) {
                if (a.deferred) a.deferred->add(point,renderPlants);
                else renderPlants();
            }
            if (seed%9u!=2u) continue;
            point+=street.lateral(s)*(side*(4.9f+11.f*random01(seed+13u)));
            const float size=.65f+1.7f*random01(seed+41u);
            if (stadium::reserved(point,size+2.f) || port::reserved(point.x,point.z,size) || city.roadClearance(point)<5.8f+size || city.waterDistance(point.x,point.z)<.6f ||
                city.occupiesService(point,size)) continue;
            point.y=a.pavingGrid.elevation(city,point)-size*.14f;
            const auto occupied=rockClearance.find({cell(point.x),cell(point.z)});
            if (occupied!=rockClearance.end() && std::ranges::any_of(occupied->second,[&](std::size_t index) {
                    const auto& obstacle=a.art.obstacles[index];
                    const auto d=obstacle.position-point;
                    const float reach=size*.7f+std::hypot(obstacle.halfExtent.x,obstacle.halfExtent.z);
                    return d.x*d.x+d.z*d.z<reach*reach;
                })) continue;
            const auto& rock=rocks[seed%rocks.size()];
            const float radius=.51f*std::hypot(rock.size.x,rock.size.z)*size,height=rock.size.y*size;
            if (!a.fixtureFits(point,radius,height)) continue;
            a.reserveFixture(point,radius,height);
            const auto model=objectBasis(point,rf::pi*2.f*random01(seed+7u))*rf::compose({},{},{size,size,size});
            const V3 center=point+V3{0,height*.5f,0};
            a.art.batches.push_back({rock.fine,rock.material,center,{radius,height*.51f,radius},
                rock.coarse,169.f,SceneryLayer::ArchitectureDetail,ReflectiveSurface::None,48.f,false,true,model});
            if (height>.71f) {
                a.obstacle(center,{radius*1.15f,height,radius*1.15f});
                reserveRockSpace(a.art.obstacles.size()-1u);
            }
        }
    }
}
void foliageCluster(Art& a,V3 center,float size,uint32_t seed,Color color,Finish species) {
    for (int cluster=0;cluster<4;++cluster) {
        const float n=random01(seed+unsigned(cluster)*653u),theta=2.f*rf::pi*(n+float(cluster)*.197f);
        const float spread=size*(cluster==0?.02f:.37f);
        const V3 offset={spread*std::cos(theta),size*(cluster==0?.15f:.00f),spread*std::sin(theta)};
        const V3 scale={size*(.83f+.27f*n),size*(.49f+.28f*n),size*(.75f+.27f*n)};
        const auto leaves=species==Foliage && cluster%3==0?FoliageDark:species;
        const float shade=cluster%3==0?.75f:.92f;
        a.bucket[leaves].add(a.crown,objectBasis(center+offset,theta)*rf::compose({}, {},scale),colored(color,shade+n*.27f));
    }
}
enum class TreeSpecies { Plane, Birch, Willow, Orchard };

constexpr float trunkJoin=.54f;
constexpr float trunkJoinRadius=.66f;
constexpr std::array<V3,4> lowerTrunk{{{0,-.015f,0},{0,.048f,0},{0,.24f,0},{0,trunkJoin,0}}};
constexpr std::array<float,4> lowerTrunkRadii{{1.36f,1.10f,.89f,trunkJoinRadius}};

float treeWindWeight(V3 point,V3 foot,float height) {
    const V3 local=(point-foot)/height;
    const float climb=smooth((local.y-trunkJoin)/.49f);
    const float flex=smooth((std::hypot(local.x,local.z)-.04f)/.46f);
    return std::min(1.f,.72f*climb+.58f*flex);
}

void shapedWood(MeshBuilder& mesh,std::span<const V3> spine,std::span<const float> radii,unsigned sides,Color color) {
    std::array<gfx::Vertex,10> previous{},current{};
    auto axis=rf::normalized(spine.back()-spine.front());
    auto right=rf::normalized(rf::cross(axis,std::abs(axis.z)<.88f?V3{0,0,1}:V3{1,0,0}));
    float along=0.f;
    for (std::size_t i=0;i<spine.size();++i) {
        const auto direction=rf::normalized(spine[std::min(i+1u,spine.size()-1u)]-spine[i?i-1u:0u]);
        right=rf::normalized(right-direction*rf::dot(right,direction));
        const auto around=rf::cross(direction,right);
        if (i) along+=rf::length(spine[i]-spine[i-1]);
        const auto rest=i?i-1u:i, next=std::min(i+1u,spine.size()-1u);
        const float radius=radii[i];
        const float taper=(radii[rest]-radii[next])/std::max(.001f,rf::length(spine[next]-spine[rest]));
        for (unsigned side=0;side<=sides;++side) {
            const float u=float(side)/float(sides),theta=2.f*rf::pi*u;
            const auto outward=right*std::cos(theta)+around*std::sin(theta);
            const auto normal=rf::normalized(outward+direction*taper);
            const float ribs=1.f+.081f*std::cos(theta*3.0f+.14f*along)+.029f*std::sin(theta*5.0f);
            current[side]={spine[i]+outward*(radius*ribs),normal,color,u,along};
        }
        if (i)
            for (unsigned side=0;side<sides;++side)
                mesh.smoothQuad(previous[side],previous[side+1],current[side+1],current[side]);
        previous=current;
    }
}

void taperedWood(MeshBuilder& mesh,std::span<const V3> spine,float root,float tip,unsigned sides,Color color) {
    const std::array radii{root,spine.size()==2u?tip:rf::mix(root,tip,.62f),tip};
    shapedWood(mesh,spine,std::span(radii).first(spine.size()),sides,color);
}

// Highway groves and verges use only two strip lengths with authored
// normals. Emit their indices once instead of expanding a triangle soup,
// baking the repeated corners and then welding it back down. No indices
// cross a card seam. Reuse the buffers for the next tile after upload.
namespace {
struct PlantCards {
    Mesh vertices;
    std::vector<unsigned> indices;

    void reset(std::size_t vertexCount,std::size_t indexCount) {
        vertices.clear();
        indices.clear();
        vertices.reserve(vertexCount);
        indices.reserve(indexCount);
    }
    void face(unsigned a,unsigned b,unsigned c) {
        const auto& p=vertices[a];
        const auto& q=vertices[b];
        const auto& r=vertices[c];
        const auto area=rf::cross(q.p-p.p,r.p-p.p);
        if (rf::length(area)<1e-8f) return;
        if (rf::dot(area,p.n+q.n+r.n)<0) std::swap(b,c);
        indices.insert(indices.end(),{a,b,c});
    }
    void quad(unsigned i) {
        face(i,i+1,i+3);
        face(i,i+3,i+2);
    }
    void smoothQuad(gfx::Vertex a,gfx::Vertex b,gfx::Vertex c,gfx::Vertex d) {
        const auto start=unsigned(vertices.size());
        vertices.insert(vertices.end(),{a,b,d,c});
        quad(start);
    }
    void append(const PlantCards& other,std::size_t firstVertex,std::size_t firstIndex) {
        const auto start=vertices.size();
        vertices.insert(vertices.end(),other.vertices.begin()+firstVertex,other.vertices.end());
        for (auto index:std::span(other.indices).subspan(firstIndex))
            indices.push_back(unsigned(start+(index-firstVertex)));
    }
};
}

template<class Builder>
static void leafSpray(Builder& mesh,V3 base,V3 end,float width,TreeSpecies species,unsigned seed,Color tint,unsigned cards) {
    const auto axis=rf::normalized(end-base);
    const auto cross=rf::normalized(rf::cross(axis,std::abs(axis.y)<.88f?V3{0,1,0}:V3{1,0,0}));
    const auto up=rf::cross(axis,cross);
    const float u0=.5f*float(unsigned(species)%2u),v0=.5f*float(unsigned(species)/2u);
    for (unsigned i=0;i<cards;++i) {
        const float a=(float(i)/float(cards))*rf::pi+random01(seed+817u)*1.6f+(random01(seed+i*613u)-.5f)*.67f;
        const auto right=cross*std::cos(a)+up*std::sin(a);
        const auto plane=rf::normalized(rf::cross(right,axis));
        const float asymmetry=(random01(seed+197u*i+13u)-.5f)*.47f;
        const V3 sweep=plane*asymmetry*width+V3{0,species==TreeSpecies::Willow?-width*.52f:-width*.08f,0};
        const auto point=[&](float t,float side) {
            const float half=width*(.79f+.21f*std::sin(rf::pi*t));
            const auto bend=sweep*(t*t)+plane*(width*.19f*t*(1.f-t));
            const auto tangent=end-base+sweep*(2.f*t)+plane*(width*.19f*(1.f-2.f*t));
            const auto normal=rf::normalized(rf::cross(right,tangent)+right*(side*.18f*rf::length(tangent)));
            const bool mirror=(seed+i)%2u!=0u;
            return gfx::Vertex{rf::mix(base,end,t)+right*(half*side)+bend,normal,
                colored(tint,.73f+.24f*t),u0+((side<0.f)!=mirror?.012f:.488f),v0+rf::mix(.494f,.006f,t)};
        };
        const auto left=point(.54f,-1.f),rightMid=point(.54f,1.f);
        if constexpr (std::is_same_v<Builder,PlantCards>) {
            const auto start=unsigned(mesh.vertices.size());
            mesh.vertices.insert(mesh.vertices.end(),{point(0.f,-1.f),point(0.f,1.f),left,rightMid,
                point(1.f,-1.f),point(1.f,1.f)});
            mesh.quad(start);
            mesh.quad(start+2);
        } else {
            mesh.smoothQuad(point(0.f,-1.f),point(0.f,1.f),rightMid,left);
            mesh.smoothQuad(left,rightMid,point(1.f,1.f),point(1.f,-1.f));
        }
    }
}

void treeShape(Art& a,V3 p,float height,float seed,TreeSpecies species,bool sharedBase=false) {
    const auto key=unsigned(seed*563198.f);
    const auto rng=[key](unsigned index){return random01(key+index*15943u);};
    const bool fruit=species==TreeSpecies::Orchard;
    const bool birch=species==TreeSpecies::Birch, willow=species==TreeSpecies::Willow;
    const auto trunkFinish=fruit?OrchardBark:birch?BirchBark:PlaneBark;
    const Color bark=birch?Color{.94f,.909f,.84f,1}:Color{.67f,.60f,.51f,1};
    const V3 lean{height*.244f*(rng(1)-.5f),0,height*.294f*(rng(2)-.5f)};
    const float top=fruit?.78f:.94f;
    const auto trunkAt=[&](float t) {
        return p+V3{0,height*t,0}+lean*smooth((t-trunkJoin-.024f)/(top-trunkJoin-.024f));
    };
    const std::array upperTrunk{trunkAt(trunkJoin-.023f),trunkAt(trunkJoin+.024f),
        trunkAt(rf::mix(trunkJoin,top,.57f)),trunkAt(top)};
    const float root=height*(birch?.026f:fruit?.033f:.044f);
    auto& wood=a.bucket[trunkFinish];
    const auto woodStart=wood.vertices.size();
    const unsigned trunkSides=8;
    if (!sharedBase) {
        auto spine=lowerTrunk;
        auto radii=lowerTrunkRadii;
        for (auto& ring:spine) ring=p+ring*height;
        for (auto& radius:radii) radius*=root;
        shapedWood(wood,spine,radii,trunkSides,bark);
    }
    shapedWood(wood,upperTrunk,std::array{root*.653f,root*.635f,root*.42f,height*.010f},trunkSides,bark);
    const Color leaf=colored(birch?Color{.99f,1.03f,.91f,1}:Color{.94f,.99f,.89f,1},.81f+.25f*rng(3));
    auto& crown=a.bucket[TreeSprays];
    auto& fineLeaves=a.bucket[FineCanopy];
    auto& fineWood=a.bucket[FineBark];
    const auto crownStart=crown.vertices.size(),leavesStart=fineLeaves.vertices.size(),fineWoodStart=fineWood.vertices.size();
    const unsigned limbs=fruit?5u:birch?8u:7u;
    for (unsigned i=0;i<limbs;++i) {
        const float t=(float(i)+.45f*rng(i+5))/float(limbs-1u);
        const float theta=2.399963f*float(i)+seed*6.28f+(rng(i+55)-.5f)*.62f;
        const V3 out{std::cos(theta),0.f,std::sin(theta)},side{-out.z,0.f,out.x};
        const float baseH=rf::mix(fruit?.27f:.37f,fruit?.58f:.80f,t);
        const float width=height*(willow?.39f:birch?.25f:fruit?.36f:.34f)*
            (.71f+.36f*rng(i+13))*(1.f-.55f*t);
        const auto base=trunkAt(baseH);
        const float rise=height*(birch?.236f:willow?.133f:.187f)*(1.f-.46f*t)*rf::mix(.74f,1.18f,rng(i+31u));
        const auto knuckle=base+out*(width*.54f)+V3{0,rise*.63f,0}+side*(width*.08f);
        const auto tip=base+out*width+V3{0,willow?rise*.42f:rise,0}-side*(width*.083f);
        taperedWood(wood,std::array{base,knuckle,tip},height*(.012f-.005f*t),height*.003f,5,bark);
        for (float turn:{-.83f,.82f}) {
            const auto twig=rf::normalized(out+side*turn);
            const auto stem=rf::mix(knuckle,tip,.25f);
            const auto leaves=tip+twig*(height*(fruit?.18f:.195f))+V3{0,height*(willow?-.152f:birch?.142f:.101f),0};
            leafSpray(crown,stem,leaves,height*(fruit?.139f:birch?.094f:.128f),species,key+i*719u+unsigned(turn>0)*113u,
                colored(leaf,.86f+.16f*rng(i+22)),fruit?2u:3u);
            if (!fruit && i%2u==0u) {
                const auto fork=rf::mix(stem,leaves,.47f);
                taperedWood(wood,std::array{stem,fork},height*.0068f,height*.0022f,4,bark);
            }
            const V3 fork=rf::mix(knuckle,tip,.61f);
            const V3 spurs=rf::normalized(out*.36f-side*(turn*.88f));
            const V3 twigTip=fork+spurs*(height*(birch?.135f:.17f))+V3{0,height*(willow?-.079f:.092f),0};
            const unsigned detailSeed=key+i*719u+unsigned(turn>0)*113u+536u;
            taperedWood(fineWood,std::array{fork,rf::mix(fork,twigTip,.69f),twigTip},
                height*.0056f,height*.0015f,4,bark);
            leafSpray(fineLeaves,rf::mix(fork,twigTip,.26f),twigTip+spurs*(height*.091f),
                height*(willow?.072f:birch?.064f:.085f),species,detailSeed,
                colored(leaf,.87f+.29f*random01(detailSeed)),2);
        }
    }
    const auto leader=trunkAt(fruit?.91f:1.075f);
    leafSpray(crown,upperTrunk[2],leader,height*(birch?.108f:.155f),species,key+1597u,leaf,3);
    const V3 tipSide{std::cos(seed*12.566f),0,std::sin(seed*12.566f)};
    leafSpray(fineLeaves,rf::mix(upperTrunk[2],leader,.46f),leader+tipSide*(height*.084f),
        height*.068f,species,key+18383u,colored(leaf,1.09f),2);
    const auto applyWind=[&](MeshBuilder& batch,std::size_t first) {
        for (auto& vertex:std::span(batch.vertices).subspan(first)) vertex.c.a=treeWindWeight(vertex.p,p,height);
    };
    applyWind(wood,woodStart);
    applyWind(crown,crownStart);
    applyWind(fineLeaves,leavesStart);
    applyWind(fineWood,fineWoodStart);
}
bool tree(Art& a,V3 p,float height,float seed,bool fruit,SceneryLayer layer) {
    // Include the lean, limb tips and crossed leaf cards in the clearance.
    if (a.elevatedRoads && a.elevatedRoads->reserves(p,height*.90f+.35f)) return false;
    const auto species=fruit?TreeSpecies::Orchard:cityLayout().waterDistance(p.x,p.z)<23.f && seed<.72f?TreeSpecies::Willow:
        seed>.63f?TreeSpecies::Birch:TreeSpecies::Plane;
    const bool birch=species==TreeSpecies::Birch;
    const float root=height*(birch?.026f:fruit?.033f:.044f);
    // Give the trunk and the upper foliage separate clearance. A low
    // kerb can sit below a crown, but a mast or a viaduct cannot.
    const auto crownBase=p+V3{0,height*.37f,0};
    const float spread=height*(birch?.31f:fruit?.42f:.49f);
    if (!a.fixtureFits(p,root*1.35f,height*.60f) ||
        !a.fixtureFits(crownBase,spread,height*.81f)) return false;
    a.reserveFixture(p,root*1.35f,height*.60f);
    a.reserveFixture(crownBase,spread,height*.81f);
    a.obstacle(p+V3{0,height*.28f,0},{root*2.37f,height*.56f,root*2.37f});
    if (a.deferred) {
        // The near-ground trunk is shared and visible wherever its collider exists.
        // Upper branches and canopy still use the full, seeded geometry recipe.
        if (!a.treeBases.value) {
            MeshBuilder foot;
            shapedWood(foot,lowerTrunk,lowerTrunkRadii,8,{});
            a.treeBases=a.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(foot.vertices); });
        }
        const auto finish=fruit?OrchardBark:birch?BirchBark:PlaneBark;
        auto material=a.finish[finish];
        const Color bark=birch?Color{.94f,.909f,.84f,1}:Color{.67f,.60f,.51f,1};
        material.albedo={material.albedo.r*bark.r,material.albedo.g*bark.g,
            material.albedo.b*bark.b,material.albedo.a};
        material.windStrength=0.f;
        material.windWeightFromAlpha=false;
        material.castLocalShadow=true;
        const V3 base=p+V3{0,height*.265f,0};
        const V3 extent{root*1.50f,height*.284f,root*1.50f};
        a.art.batches.push_back({a.treeBases,material,base,extent,{},0.f,SceneryLayer::Main,
            ReflectiveSurface::None,0.f,false,false,rf::compose(p,{},{root,height,root})});
        a.deferred->add(p,[&a,p,height,seed,species,layer] {
            treeShape(a,p,height,seed,species,true);
            a.flush(layer);
        });
    } else treeShape(a,p,height,seed,species);
    return true;
}

// Two intersecting, double-sided cutouts retain a silhouette from every
// horizontal viewing angle. No per-tree draw, sort or camera-facing update.
static void groveCards(PlantCards& cards,V3 root,float h,float spread,V3 lean,float phase,
                       TreeSpecies species,Color leaf) {
    const float u=.5f*float(unsigned(species)%2u),v=.5f*float(unsigned(species)/2u);
    for (unsigned i=0;i<2;++i) {
        const float turn=phase+float(i)*rf::pi*.5f;
        const V3 right{std::cos(turn),0.f,std::sin(turn)};
        const auto corner=[&](float side,float up) {
            const auto point=root+right*(side*h*spread*1.50f)+lean*up+V3{0,h*(1.105f*up-.022f),0};
            const auto normal=rf::normalized(right*(side*.46f)+V3{0,.56f,0});
            auto tint=leaf;
            tint.a=up*.89f;
            return gfx::Vertex{point,normal,tint,u+(side<0.f?.001f:.499f),v+(.499f-.498f*up)};
        };
        cards.smoothQuad(corner(-1,0),corner(1,0),corner(1,1),corner(-1,1));
    }
}

void highwayGroves(Art& art,const CityLayout& city,const Parcels& lots) {
    // Keep the entire branching silhouette and trunk resident. The close
    // mesh reuses those same branches and adds the younger outer growth.
    constexpr float cell=128.f;
    const auto tile=[&](V3 p){ return std::pair{int(std::floor(p.x/cell)),int(std::floor(p.z/cell))}; };
    const auto radial=[](float turn){ return V3{std::cos(turn),0.f,std::sin(turn)}; };
    std::map<std::pair<int,int>,std::vector<GroveTree>> groves;
    std::map<std::pair<int,int>,std::vector<VergePatch>> drifts;
    const auto plant=[&](GroveTree tree) {
        const auto p=tree.foot;
        const float radius=tree.height*.64f+.6f;
        if (!art.clearOfStreetWalks(p,radius)) return false;
        tree.foot.y=art.pavingGrid.elevation(city,p);
        if (!art.fixtureFits(tree.foot,radius,tree.height*1.18f)) return false;
        art.reserveFixture(tree.foot,radius,tree.height*1.18f);
        groves[tile(p)].push_back(tree);
        if (random01(tree.seed+57u)<.58f)
            drifts[tile(p)].push_back({p,radius,tree.seed+463u});
        return true;
    };
    planHighwayGroves(city,lots,plant);
    planRidgeGroves(city,lots,plant);
    gfx::Material wood;
    auto impostor=art.finish[TreeSprays];
    if (!groves.empty()) {
        auto registerMap=[&](jsd::Image image,SurfaceMapChannel channel) {
            const auto id=art.uploadToRenderer([&](auto& renderer) {
                return stageSurfaceMap(renderer,std::move(image),channel,256,impostor.alphaCutoff);
            });
            art.art.preparedTextures.push_back(id);
            return id;
        };
        auto trims=grove::barkTrims();
        auto relief=grove::barkRelief(trims);
        wood.albedoTexture=registerMap(std::move(trims),SurfaceMapChannel::Albedo);
        wood.albedo={.84f,.84f,.84f,1};
        wood.projection=gfx::TextureProjection::UV;
        wood.roughness=.95f;
        wood.normalTexture=registerMap(std::move(relief.normal),SurfaceMapChannel::Normal);
        wood.ormTexture=registerMap(std::move(relief.orm),SurfaceMapChannel::Orm);
        wood.normalScale=.70f;
        wood.castLocalShadow=false;
        impostor.albedoTexture=registerMap(grove::crownAtlas(),SurfaceMapChannel::Cutout);
        impostor.virtualTexture={};
        impostor.normalTexture={};
        impostor.ormTexture={};
        impostor.windStrength=.031f;
        impostor.castLocalShadow=false;
    }
    const auto& bake=grove::sky();
    int group=0;
    MeshBuilder bark;
    PlantCards leaves,cards;
    for (const auto& entry:groves) {
        const auto count=entry.second.size();
        bark.vertices.clear();
        // 16 core sprays, 14 additional close sprays, two crossed cards.
        leaves.reset(count*16*6,count*16*12);
        cards.reset(count*2*4,count*2*6);
        PlantCards nearLeaves; // The staged mesh takes ownership of this buffer.
        nearLeaves.reset(count*30*6,count*30*12);
        for (const auto& [p,h,seed]:entry.second) {
            const float habit=random01(seed+17u);
            const auto species=habit<.26f?TreeSpecies::Birch:habit<.41f?TreeSpecies::Willow:
                habit<.68f?TreeSpecies::Orchard:TreeSpecies::Plane;
            const bool narrow=species==TreeSpecies::Birch;
            const bool open=species==TreeSpecies::Orchard;
            const auto leaf=colored(narrow?Color{.99f,.94f,.84f,1}:Color{.89f,.99f,.95f,1},
                .78f+.37f*random01(seed+43u));
            const V3 up{0,h,0};
            const float phase=random01(seed+7u)*6.28f;
            const V3 lean=radial(phase)*((.018f+.04f*random01(seed+31u))*h);
            const float join=(open?.24f:.31f)+.14f*random01(seed+68u);
            const auto fork=p+up*join+lean*.33f;
            const auto leader=p+up*(open?.70f:.79f)+lean;
            const auto tint=colored({.67f,.60f,.51f,1},.74f+.22f*random01(seed+41u));
            const auto stemFirst=bark.vertices.size();
            taperedWood(bark,std::array{p-V3{0,.68f,0},fork,leader},h*(narrow?.015f:.021f),.005f*h,5,tint);
            const float spread=narrow?.205f:open?.352f:.30f;
            const auto first=leaves.vertices.size(),nearFirst=nearLeaves.vertices.size();
            const auto firstIndex=leaves.indices.size();
            leafSpray(leaves,rf::mix(fork,leader,.56f),p+up+lean,h*spread*.68f,species,seed,leaf,2);
            for (unsigned i=0;i<7;++i) {
                const auto key=seed+193u*i;
                const float a=2.399963f*float(i)+phase+.41f*random01(key+41u);
                const V3 side=radial(a);
                const auto base=rf::mix(fork,leader,.102f*float(i));
                const float reach=h*spread*(.79f+.21f*random01(key+53u))*(1.f-.043f*float(i));
                const auto tip=base+up*(.17f+.15f*random01(key+47u))+side*reach;
                const auto elbow=rf::mix(base,tip,.44f)-up*.034f;
                // Keep the branch visible through gaps in both crown LODs.
                taperedWood(bark,std::array{base,elbow},(.0095f-.0006f*float(i))*h,.0035f*h,3,tint);
                const auto color=colored(leaf,.71f+.046f*float(i));
                leafSpray(leaves,rf::mix(base,elbow,.67f),tip,h*spread*.59f,species,key+73u,color,2);
                // Smaller sprays turn away from the stem on either side
                // and overlap, breaking up the edges of the larger sprays.
                for (float sign:{-1.f,1.f}) {
                    const auto spur=radial(a+.69f*sign);
                    const auto end=rf::mix(tip,elbow,.28f)+spur*reach*.36f+
                        up*(sign*.057f+.073f*random01(key+61u));
                    leafSpray(nearLeaves,elbow,end,h*spread*.36f,species,key+(sign<0?91u:23u),
                        colored(color,1.05f+.13f*sign),1);
                }
            }
            groveCards(cards,p,h,spread,lean,phase,species,leaf);
            for (auto& v:std::span(bark.vertices).subspan(stemFirst)) {
                v.u=grove::trimU(unsigned(species),v.u);
                v.v*=.42f;
            }
            const auto core=std::span(leaves.vertices).subspan(first);
            const auto finishLeaf=[&](auto& vertex) {
                const auto local=(vertex.p-p)/h;
                const float r=std::sqrt(local.x*local.x+local.z*local.z)/spread;
                vertex.c=colored(vertex.c,bake.sample(r,local.y));
                vertex.c.a=treeWindWeight(vertex.p,p,h);
            };
            for (auto& vertex:core) finishLeaf(vertex);
            for (auto& vertex:std::span(nearLeaves.vertices).subspan(nearFirst)) finishLeaf(vertex);
            nearLeaves.append(leaves,first,firstIndex);
        }
        const auto [low,high]=Art::limits(nearLeaves.vertices);
        const auto [base,top]=Art::limits(bark.vertices);
        const auto [billLow,billHigh]=Art::limits(cards.vertices);
        // Share the exact bounds, including room for wind displacement.
        const V3 padding{.25f,.25f,.25f};
        const auto lo=V3{std::min({base.x,low.x,billLow.x}),std::min({base.y,low.y,billLow.y}),
                         std::min({base.z,low.z,billLow.z})}-padding;
        const auto hi=V3{std::max({top.x,high.x,billHigh.x}),std::max({top.y,high.y,billHigh.y}),
                         std::max({top.z,high.z,billHigh.z})}+padding;
        const auto stems=gfx::indexTriangleSoup(bark.vertices);
        const auto handles=art.uploadToRenderer([&](auto& device) {
            return std::array{device.createIndexedMesh(stems.vertices,stems.indices),
                device.createIndexedMesh(leaves.vertices,leaves.indices),
                device.stageIndexedMesh(std::move(nearLeaves.vertices),std::move(nearLeaves.indices)),
                device.createIndexedMesh(cards.vertices,cards.indices)};
        });
        auto canopy=art.finish[TreeSprays];
        canopy.castLocalShadow=false;
        const float groveReach=southern::inHills(lo.x,lo.z)?2130.f:1120.f;
        auto& batches=art.art.batches;
        batches.push_back({handles[0],wood,(lo+hi)*.5f,(hi-lo)*.5f,{},groveReach});
        batches.back().groveBand=++group;
        batches.push_back({handles[2],canopy,(lo+hi)*.5f,(hi-lo)*.5f,handles[1],groveReach,
            SceneryLayer::Main,ReflectiveSurface::None,165.f,false,true});
        batches.back().groveBand=group;
        batches.push_back({handles[3],impostor,(lo+hi)*.5f,(hi-lo)*.5f,{},groveReach});
        batches.back().groveBand=-group;
    }

    planVergePatches(city,lots,[&](VergePatch patch){
        if (art.clearOfStreetWalks(patch.foot,patch.radius)) drifts[tile(patch.foot)].push_back(patch);
    });
    if (drifts.empty()) return;
    auto scrub=art.finish[TreeSprays];
    scrub.castLocalShadow=false;
    auto grass=scrub;
    grass.castShadow=false;
    grass.windStrength=.031f;
    grass.alphaCutoff=.31f;
    auto grassImage=meadowAtlas();
    grass.albedoTexture=art.uploadToRenderer([&](auto& renderer) {
        return stageSurfaceMap(renderer,std::move(grassImage),SurfaceMapChannel::Cutout,128,grass.alphaCutoff);
    });
    art.art.preparedTextures.push_back(grass.albedoTexture);
    for (const auto& entry:drifts) {
        // Recycle the two resident-mesh builders for the verge pass.
        auto& hedges=leaves;
        auto& fringe=cards;
        const auto count=entry.second.size();
        hedges.reset(count*10*6,count*10*12);
        fringe.reset(count*28*4,count*28*6);
        for (const auto& [p,radius,seed]:entry.second) {
            const float phase=random01(seed+35u)*6.28f;
            const auto bank=radial(phase),across=radial(phase+rf::pi*.5f);
            const auto soil=[&](unsigned key,float reach) {
                auto root=p+(bank*(random01(key)-.5f)*1.69f+across*(random01(key+1)-.5f))*reach;
                root.y=art.pavingGrid.elevation(city,root);
                return root;
            };
            const float lushness=random01(seed+37u);
            const auto pigment=colored({1.02f,.95f,.78f,1},.79f+.33f*lushness);
            const auto species=seed%3u==0u?TreeSpecies::Plane:TreeSpecies::Orchard;
            const unsigned clumps=unsigned(4.99f*lushness);
            for (unsigned i=0;i<clumps;++i) {
                const auto key=seed+961u*i;
                const auto root=soil(key,radius*.53f)-V3{0,.13f,0};
                const float h=std::min(radius*.45f,1.12f+2.6f*random01(key+3u));
                const auto first=hedges.vertices.size();
                for (unsigned j=0;j<5;++j) {
                    const auto id=key+j*331u;
                    const float t=float(j)*.25f;
                    const auto dir=radial(phase+2.399963f*float(j));
                    const auto end=root+(dir*(.55f*t)+V3{0,.86f+.23f*random01(id+5u)-.31f*t,0})*h;
                    leafSpray(hedges,root,end,.34f*h,species,id+13u,colored(pigment,1.f-.17f*t),1);
                }
                for (auto& vertex:std::span(hedges.vertices).subspan(first))
                    vertex.c.a=smooth((vertex.p.y-root.y)/h);
            }
            // Clusters are aligned along the bank, with tufts and seed heads
            // growing at individual sampled terrain elevations.
            const float tall=.54f+.70f*random01(seed+11u);
            for (unsigned i=0;i<14u;++i) {
                const auto key=seed+3769u*i;
                const auto root=soil(key,.77f*radius)-V3{0,.09f,0};
                const float h=tall*(.55f+.64f*random01(key+17u));
                const float w=.42f+.45f*random01(key+21u);
                const float angle=phase+random01(key+31u)*rf::pi;
                const float u0=.5f*float((key>>4u)&1u),v0=.5f*float((key>>5u)&1u);
                const auto tip=root+V3{.097f*h,h,0};
                for (float turn:{angle,angle+rf::pi*.5f}) {
                    const auto right=radial(turn)*w;
                    const auto normal=rf::normalized(V3{-std::sin(turn),.62f,std::cos(turn)});
                    auto baseColor=colored(pigment,.57f);
                    baseColor.a=0.f;
                    fringe.smoothQuad({root-right,normal,baseColor,u0+.011f,v0+.491f},
                        {root+right,normal,baseColor,u0+.489f,v0+.491f},
                        {tip+right,normal,pigment,u0+.489f,v0+.009f},
                        {tip-right,normal,pigment,u0+.011f,v0+.009f});
                }
            }
        }
        const auto publish=[&](const PlantCards& plants,const gfx::Material& material,float distance) {
            if (plants.indices.empty()) return;
            const auto [low,high]=Art::limits(plants.vertices);
            const auto handle=art.uploadToRenderer([&](auto& device) {
                return device.createIndexedMesh(plants.vertices,plants.indices);
            });
            art.art.batches.push_back({handle,material,(low+high)*.5f,(high-low)*.5f,{},distance});
        };
        publish(hedges,scrub,480.f);
        publish(fringe,grass,134.f);
    }
}

// Secondary public-space furniture follows the actual curb and uses the
// existing pedestrian access, collision and service-entrance reservations.
namespace {
void waterfrontGardens(Art& art,const CityLayout& city) {
    constexpr V3 up{0,1,0};
    constexpr float cell=18.f;
    std::map<std::pair<int,int>,std::vector<std::size_t>> objects;
    const auto index=[](float x){ return int(std::floor(x/cell)); };
    const auto reserve=[&](std::size_t i) {
        const auto& b=art.art.obstacles[i];
        const float reach=std::hypot(b.halfExtent.x,b.halfExtent.z)+2.6f;
        for (int x=index(b.position.x-reach);x<=index(b.position.x+reach);++x)
            for (int z=index(b.position.z-reach);z<=index(b.position.z+reach);++z) objects[{x,z}].push_back(i);
    };
    for (std::size_t n=0;n<art.art.obstacles.size();++n) reserve(n);
    const auto free=[&](V3 p,float radius) {
        if (city.roadClearance(p)<.77f || city.occupiesService(p,radius+.38f) ||
            stadium::reserved(p,radius+2.f) || port::reserved(p.x,p.z,radius) || !art.clearOfStreetWalks(p,radius) || city.waterDistance(p.x,p.z)<1.9f) return false;
        const auto found=objects.find({index(p.x),index(p.z)});
        if (found==objects.end()) return true;
        for (auto number:found->second) {
            const auto& b=art.art.obstacles[number];
            if (std::abs(p.y-b.position.y)>b.halfExtent.y+1.6f) continue;
            const auto local=rf::rotate(p-b.position,-b.yaw);
            if (std::abs(local.x)<b.halfExtent.x+radius &&
                std::abs(local.z)<b.halfExtent.z+radius) return false;
        }
        return true;
    };
    for (unsigned id=0;id<city.streets().size();++id) {
        const auto& road=city.streets()[id];
        const bool bridge=road.kind==StreetKind::Bridge;
        if ((!bridge && road.kind!=StreetKind::Avenue) || road.airportAccess || road.rampDirection ||
            road.outskirts || road.sidewalk<2.8f || road.plannedNeighborhood) continue;
        const auto mid=road.at(road.length*.5f);
        const bool shore=city.waterDistance(mid.x,mid.z)<110.f;
        if (!shore && city.urbanDensity(mid)<.64f) continue;
        const float start=city.junctions()[road.junctions[0]].radius+6.f;
        const float end=road.length-city.junctions()[road.junctions[1]].radius-6.f;
        for (float side:{-1.f,1.f}) {
            const float stride=bridge?9.5f:shore?10.5f:16.5f;
            for (unsigned i=0;;++i) {
                const float along=start+stride*float(i)+(side>0.f?1.75f:4.85f);
                if (along>end) break;
                const auto fwd=road.heading(along,true),across=road.lateral(along)*side;
                const float yaw=std::atan2(fwd.x,fwd.z);
                const auto place=[&](float at,float offset) {
                    const float x=side*(road.halfWidth+offset);
                    if (bridge) return bridgeWalkwayPoint(art,city,road,at,x);
                    auto p=road.at(at,x);
                    p.y=art.pavingGrid.elevation(city,p);
                    return p;
                };
                const auto point=place(along,1.18f);
                const unsigned key=id*3413u+i*899u+(side>0.f?337u:0u);
                if (road.circuitWeight(along)>.05f) continue;
                // Fill clear plots independently of kerb fittings. Sample each
                // sleeper on the terrain, leaving the full footway unobstructed.
                if (shore && !bridge && i%3u==1u) {
                    const auto seat=place(along,road.sidewalk+4.25f);
                    bool clear=free(seat,1.83f) && city.sidewalkClearance(seat)>3.23f &&
                        city.waterDistance(seat.x,seat.z)>6.f && !city.highway().reserves(seat,2.4f);
                    for (int j=0;clear && j<=5;++j) {
                        const auto path=place(along,road.sidewalk+.43f+float(j)*.67f);
                        clear=free(path,.91f) && std::abs(seat.y-path.y)<.46f;
                    }
                    if (clear) {
                        const auto floor=[&](float offset,float alongPath) {
                            auto p=place(along+offset,road.sidewalk+alongPath);
                            p.y+=.045f;
                            return p;
                        };
                        for (int j=0;j<14;++j) {
                            const float a=.022f+float(j)*.329f,b=a+.322f;
                            const float half=j<10?.85f:1.55f;
                            const auto tint=colored({.77f,.68f,.57f,1},.9f+.18f*random01(key+unsigned(j)));
                            art.bucket[Boardwalk].quad(floor(-half,a),floor(half,a),floor(half,b),floor(-half,b),
                                tint,up,1.5f,.39f);
                        }
                        for (float dir:{-1.f,1.f}) {
                            const auto post=seat+fwd*(dir*.91f);
                            art.cube(CastIron,post+up*.23f,{.44f,.56f,.079f},{},yaw);
                            art.cube(CastIron,post+across*.23f+up*.54f,{.063f,.84f,.07f},{},yaw);
                            const auto lamp=seat+fwd*(dir*1.38f);
                            art.cube(FlutedZinc,lamp+up*.29f,{.24f,.68f,.24f},{},yaw);
                            art.cube(WarmDiffuser,lamp+up*.72f,{.206f,.187f,.206f},{1,.64f,.34f,1},yaw);
                        }
                        for (int j=0;j<4;++j) {
                            const auto shift=float(j)*.116f;
                            art.cube(Timber,seat+up*.51f+across*(shift-.19f),{.106f,.064f,2.27f},{},yaw);
                            art.cube(Timber,seat+up*(.614f+shift)+across*.18f,{.063f,.098f,2.27f},{},yaw);
                        }
                        art.obstacle(seat+up*.45f,{.56f,.97f,3.01f},yaw);
                        reserve(art.art.obstacles.size()-1u);
                        art.flush(SceneryLayer::PublicSpace);
                    }
                }
                if (!free(point,.34f)) continue;
                const bool garden=!bridge && i%3u!=1u && free(point,.66f) &&
                    free(place(along-1.10f,1.18f),.59f) && free(place(along+1.10f,1.18f),.59f);
                const Color slate{.42f,.52f,.61f,1};
                if (garden) {
                    const float length=2.96f+.31f*random01(key);
                    art.cube(FlutedZinc,point+up*.227f,{.88f,.54f,length},slate,yaw);
                    art.cube(Galvanized,point+up*.515f,{.944f,.061f,length+.06f},{.79f,.84f,.87f,1},yaw);
                    art.cube(YardMulch,point+up*.557f,{.818f,.036f,length-.11f},{.54f,.41f,.32f,1},yaw);
                    for (int k=-2;k<=2;++k) {
                        auto root=point+fwd*(float(k)*.576f)+up*.57f;
                        const float h=.42f+.38f*random01(key+unsigned(k+2)*127u);
                        const Color tint=colored({.48f,.78f,.36f,1},.73f+.44f*random01(key+unsigned(k+9)));
                        static const auto leaves=gfx::makeSphere(6,4);
                        art.bucket[HedgeLeaves].add(leaves,rf::compose(root+up*(h*.22f),{},
                            {.842f,h,.89f}),tint);
                    }
                    art.cube(shore?CoolDiffuser:WarmDiffuser,point-across*.447f+up*.365f,
                        {.032f,.037f,length-.13f},shore?Color{.34f,.78f,.88f,1}:Color{.84f,.68f,.47f,1},yaw);
                    art.obstacle(point+up*.27f,{.91f,.56f,length},yaw);
                    art.flush(SceneryLayer::PublicSpace);
                    for (int k=-2;k<=2;++k)
                        vergeGrasses(art,point+up*.64f+fwd*(float(k)*.53f)-across*.255f,.43f,key+unsigned(k+3));
                    art.flush(SceneryLayer::VegetationDetail);
                } else {
                    // Low optical guides pick out the road even where a viaduct blocks tall masts.
                    art.cube(CastIron,point+up*.052f,{.36f,.118f,.36f},slate,yaw);
                    art.cube(FlutedZinc,point+up*.49f,{.216f,.873f,.236f},slate,yaw);
                    art.cube(shore?CoolDiffuser:WarmDiffuser,point+up*.882f,{.227f,.193f,.247f},
                        shore?Color{.39f,.86f,1,1}:Color{1,.81f,.46f,1},yaw);
                    art.cube(Galvanized,point+up*.992f,{.245f,.059f,.26f},{},yaw);
                    for (float sign:{-1.f,1.f})
                        art.cube(SignWhite,point+fwd*(sign*.122f)+up*.57f,{.155f,.106f,.023f},{},yaw);
                    art.obstacle(point+up*.51f,{.25f,1.02f,.27f},yaw);
                    art.flush(SceneryLayer::PublicSpace);
                    if (shore) art.art.lights.push_back(stripLight(point-across*.147f+up*.84f,
                        across*(-.79f)-up*.66f,fwd*.094f,.052f,165.f,6.8f,.50f,1.18f,{.31f,.81f,1.f,1}));
                }
                reserve(art.art.obstacles.size()-1u);
                // Beyond the paving, mound the soil without changing the driving surface.
                if (bridge || !shore || i%3u==1u) continue;
                auto bank=place(along,road.sidewalk+2.35f);
                if (!free(bank,2.1f) || city.sidewalkClearance(bank)<1.81f ||
                    city.waterDistance(bank.x,bank.z)<5.4f || city.highway().reserves(bank,1.95f)) continue;
                // This soft bed has no rigid-body obstacle. Keep the entire planted
                // footprint clear when the later market and sign passes run.
                if (!art.fixtureFits(bank,2.1f,1.7f)) continue;
                art.reserveFixture(bank,2.1f,1.7f);
                for (int j=0;j<12;++j) {
                    const auto rim=[&](int n,float scale) {
                        const float angle=2.f*rf::pi*float(n)/12.f;
                        auto p=bank+(across*std::sin(angle)*1.43f+fwd*std::cos(angle)*2.f)*scale;
                        p.y=art.pavingGrid.elevation(city,p)+(scale<.9f?.29f:-.081f);
                        return p;
                    };
                    art.bucket[BankGrass].quad(rim(j,1),rim(j+1,1),rim(j+1,.6f),rim(j,.6f),
                        {.57f,.69f,.38f,1},up,.48f,.74f);
                    art.bucket[YardMulch].triangle(bank+up*.32f,rim(j,.6f),rim(j+1,.6f),{.56f,.43f,.35f,1},up);
                }
                foliageCluster(art,bank+up*.64f,1.53f,key,{.43f,.65f,.34f,1},HedgeLeaves);
                for (int j=0;j<6;++j) {
                    const float u=float(j)*1.0472f;
                    auto p=bank+across*(.93f*std::cos(u))+fwd*(1.43f*std::sin(u));
                    p.y=art.pavingGrid.elevation(city,p)+.28f;
                    vergeGrasses(art,p,.56f,key+unsigned(j));
                }
                art.flush(SceneryLayer::ArchitectureDetail);
            }
        }
    }
}
} // namespace

void downtownTrees(Art& a,const CityLayout& city) {
    ObstacleGrid obstacles(a.art.obstacles);
    const Color grille{.51f,.60f,.60f,1}, limestone{.76f,.75f,.70f,1};
    for (const auto& road:city.streets()) {
        const bool avenue=road.kind==StreetKind::Avenue;
        const auto mid=road.at(road.length*.5f);
        const bool quay=avenue && !road.airportAccess && !road.outskirts && city.waterDistance(mid.x,mid.z)<110.f;
        const float density=city.urbanDensity(mid);
        const bool downtown=quay || density>(avenue?.51f:.76f);
        if (!downtown || road.kind==StreetKind::Bridge || road.kind==StreetKind::Orchard || road.sidewalk<3.15f) continue;
        // A whole frontage shares a species. Reuse existing tree wells
        // and the batched palm canopy instead of adding another prop row.
        const bool boulevard=avenue && !road.airportAccess && !road.outskirts && !road.rampDirection &&
            road.sidewalk>=3.80f && density>.57f &&
            random01(road.junctions[0]*473u+road.junctions[1]*3529u)<.42f;
        const float first=city.junctions()[road.junctions[0]].radius+10.8f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-9.5f;
        for (float side:{-1.f,1.f}) {
            const unsigned seed=road.junctions[0]*7993u+road.junctions[1]*32933u+unsigned(side>0.f)*717u;
            const float spacing=quay?15.7f:avenue?16.7f:21.6f;
            for (float station=first+random01(seed)*5.f;station<last;station+=spacing) {
                auto center=road.at(station,side*(road.halfWidth+1.29f));
                if (city.roadClearance(center)<1.03f || city.waterDistance(center.x,center.z)<9.7f ||
                    city.occupiesService(center,5.5f))
                    continue;
                const auto forward=road.heading(station,true);
                const float yaw=std::atan2(forward.x,forward.z);
                if (!a.clearOfStreetWalks(center,1.f) || city.highway().reserves(center,6.7f)) continue;
                // Bound the rotated local margins in both horizontal axes.
                const bool blocked=obstacles.any(center,1.8f,1.8f,[&](const WorldObstacle& item) {
                    const auto relative=rf::rotate(center-item.position,-item.yaw);
                    return std::abs(relative.x)<item.halfExtent.x+1.21f &&
                        std::abs(relative.z)<item.halfExtent.z+1.26f;
                });
                if (blocked) continue;
                center.y=a.pavingGrid.elevation(city,center);
                // The rectangular grate extends beyond both the trunk and the planter.
                if (!a.fixtureFits(center,1.18f,.12f)) continue;
                const auto pattern=seed+unsigned(station*73.f);
                const float height=rf::mix(quay?5.4f:4.6f,quay?7.04f:6.9f,random01(pattern));
                const V3 along=road.heading(station,true),sideways=road.lateral(station);
                const auto root=center+V3{0,.091f,0};
                const float coast=city.waterDistance(center.x,center.z);
                const bool coastalAvenue=avenue && coast<118.f && pattern%4u!=0u;
                const float palmHeight=rf::mix(6.9f,quay?9.8f:8.7f,random01(pattern+501u));
                if ((!(coastalAvenue || boulevard) || !coastalPalm(a,root,palmHeight,pattern)) &&
                    !tree(a,root,height,random01(pattern+73u))) continue;
                const auto tint=colored(limestone,.84f+random01(pattern+17u)*.24f);
                a.rounded(FoundryStone,center+V3{0,.035f,0},{1.48f,.091f,1.81f},tint,yaw);
                a.cube(Charcoal,center+V3{0,.084f,0},{1.33f,.025f,1.67f},grille,yaw);
                for (int bar=-3;bar<=3;++bar) {
                    if (bar==0) continue;
                    a.cube(CastIron,center+sideways*(float(bar)*.160f)+V3{0,.104f,0},
                        {.038f,.024f,1.58f},grille,yaw);
                }
                for (float sideOfTree:{-1.f,1.f}) {
                    const V3 stake=center+along*(sideOfTree*.41f);
                    a.beam(Timber,stake,stake+V3{0,.95f,0},.057f,.052f,{.75f,.69f,.58f,1});
                }
                a.reserveFixture(center,1.18f,.12f);
                ++a.art.downtownTrees;
                a.flush();
            }
        }
    }
    waterfrontGardens(a,city);
}

} // namespace relay::scenery
