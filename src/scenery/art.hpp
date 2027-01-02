#pragma once

#include "finishes.hpp"
#include "fixture_clearance.hpp"
#include "surface_maps.hpp"
#include "world_art.hpp"

#include <functional>
#include <map>
#include <tuple>
#include <type_traits>
#include <utility>

namespace relay::scenery {

struct CityVisuals;

// One photometric white point for the diffuser, road and sign lighting.
// The ceiling circuit stays on during daylight.
inline Color tunnelTint() {
    static const auto tint=gfx::lightColorTemperature(3950.f);
    return tint;
}

struct Art {
private:
    gfx::Renderer& renderer_;
    std::map<std::pair<int,int>,unsigned> buildingTiles_;
    std::vector<std::array<MeshBuilder,2>> buildingSilhouettes_;
    std::map<std::tuple<int,int,unsigned,unsigned>,Mesh> facadeClusters_;
    std::map<std::tuple<int,int,SceneryLayer,unsigned>,Mesh> roadClusters_;

public:
    static constexpr float walkCellSize=24.f;
    static constexpr std::size_t stagedVertices=(3u*1024u*1024u/sizeof(gfx::Vertex)/3u)*3u;
    struct ClusterMesh {
        Mesh vertices;
        SceneryLayer layer;
        unsigned finish, buildingLod;
    };
    struct PalmCluster {
        MeshBuilder bark,leaves,farBark,farLeaves;
    };
    std::map<std::pair<int,int>,PalmCluster> palms;
    void finishPalms();
    std::array<MeshBuilder,Count> bucket;
    std::array<gfx::Material,Count> finish;
    WorldArt art;
    mutable FixtureClearance fixtures;
    bool fixtureFits(V3 foot,float radius,float height,FixtureMount mount={}) const {
        return fixtures.fits(art,foot,foot+V3{0,height,0},radius,mount,true);
    }
    bool spanFits(V3 from,V3 to,float radius,FixtureMount mount={}) const {
        return fixtures.fits(art,from,to,radius,mount,false);
    }
    void reserveFixture(V3 foot,float radius,float height,FixtureMount mount={}) {
        fixtures.reserve(foot,foot+V3{0,height,0},radius,true,mount);
    }
    void reserveSpan(V3 from,V3 to,float radius,FixtureMount mount={}) {
        fixtures.reserve(from,to,radius,false,mount);
    }
    // Distinct sweeps can finish the same cluster key. A serial on queued
    // batches prevents a later sweep from merging or overwriting them.
    std::map<std::tuple<int,int,SceneryLayer,unsigned,unsigned,unsigned>,Mesh> clusters;
    unsigned deferredSerial{};
    std::size_t deferredDetailBytes{};
    // Per district and lamp finish, shared by both architectural detail levels.
    struct CrownLighting {
        MeshBuilder trim;
        std::vector<RoofLightStrip> strips;
    };
    std::map<std::tuple<int,int,Finish>,CrownLighting> crownLights;
    std::map<std::pair<int,int>,std::vector<MapStreetAccess>> streetWalks;
    std::vector<std::vector<gfx::MeshId>> terrainFallbackMeshes;
    std::vector<unsigned> builtTerrainTiles;
    std::array<std::vector<StaticBatch>,3> recreationFixtures;
    bool clusterBatches=false;
    bool clusterStaticPaving=false;
    int textureSourceLimit=4096;
    CityVisuals* deferred{};
    V3 startingDistrict{};
    gfx::MeshId treeBases{};
    gfx::MeshId repeatedBevels{};
    gfx::TextureId worldLetterAtlas{};
    std::array<gfx::MeshId,unsigned(RoadsideLod::Count)> roadsideProxies{};
    std::array<StaticBatch,2> cycleStand{};
    const Highway* elevatedRoads{};
    PavingGrid& pavingGrid=art.pavingGrid;
    std::function<void()> loadHeartbeat;
    CityRenderDispatch renderDispatch;
    const Mesh box=gfx::makeBox(), bevel=gfx::makeBeveledBox(.07f,1), cylinder=gfx::makeCylinder(12),
               crown=gfx::makeSphere(11,7);
    Color accent;
    uint32_t storefrontDesigns{};
    Art(gfx::Renderer& g,Color highlight);
    const gfx::Capabilities& capabilities() const { return renderer_.capabilities(); }
    // A CityRenderDispatch acknowledges its callback before returning. Lend
    // this private construction batch to the owner for a single bounded
    // handoff. Nested uploadToRenderer calls are already on the right thread.
    template<class Operation>
    void publishMeshes(std::size_t count,Operation operation) {
        if (!renderDispatch || count<2u || count>16u) return operation();
        auto& batches=art.batches;
        if (batches.capacity()-batches.size()<count)
            batches.reserve(std::max(batches.size()+count,batches.capacity()*2));
        auto dispatch=std::exchange(renderDispatch,{});
        try {
            dispatch(operation);
        } catch (...) {
            renderDispatch=std::move(dispatch);
            throw;
        }
        renderDispatch=std::move(dispatch);
    }
    template<class Operation>
    auto uploadToRenderer(Operation operation) -> std::invoke_result_t<Operation,gfx::Renderer&> {
        if (!renderDispatch) return operation(renderer_);
        using Result=std::invoke_result_t<Operation,gfx::Renderer&>;
        if constexpr (std::is_void_v<Result>) {
            renderDispatch([&] { operation(renderer_); });
        } else {
            Result result{};
            renderDispatch([&] { result=operation(renderer_); });
            return result;
        }
    }
    void repeatedBevel(Finish s,V3 position,V3 size,Color tint,float yaw,SceneryLayer layer=SceneryLayer::Main);
    unsigned roadsideProp(V3 position,V3 size,float yaw,RoadsideKind kind,bool barrierMounted=false);
    void registerRoadsideSign();
    void flushRoadside(unsigned appearance,SceneryLayer layer=SceneryLayer::Main);
    void roadsideLight(gfx::Light light,unsigned appearance,bool streetLamp=false);
    unsigned buildingTile(V3 position);
    MeshBuilder& buildingSilhouette(unsigned tile,bool glazed) { return buildingSilhouettes_[tile][glazed?1u:0u]; }
    void finishBuildingLods();
    void upload(Mesh& vertices,unsigned i,SceneryLayer layer,V3 lo,V3 hi,bool indexTerrain=false,
                unsigned buildingLod=~0u,gfx::IndexedTriangles* indexedInAdvance=nullptr);
    static std::pair<V3,V3> limits(const Mesh& vertices);
    void flush(SceneryLayer layer=SceneryLayer::Main,bool terrainTile=false,unsigned buildingLod=~0u);
    ClusterMesh takeClusterBatch();
    void finishClusterBatch();
    void finishClusters();
    void finishRoadMeshes();
    void indexStreetWalks();
    bool clearOfStreetWalks(V3 point,float radius) const;
    void material(Finish slot,Color col,float roughness,bool casts=true) {
        auto& m=finish[slot];
        m.albedo=col;
        m.roughness=roughness;
        m.castShadow=casts;
    }
    gfx::Material buildingMaterial(unsigned finish) const;
    void cube(Finish s,V3 position,V3 size,Color color={},float yaw=0) { bucket[s].box(box,position,size,color,yaw); }
    void rounded(Finish s,V3 position,V3 size,Color color={},float yaw=0) { bucket[s].box(bevel,position,size,color,yaw); }
    void cyl(Finish s,V3 position,V3 size,Color color={}) {
        bucket[s].add(cylinder,rf::compose(position,{},size),color);
    }
    void beam(Finish s,V3 a,V3 b,float w,float h,Color c={}) { bucket[s].beam(box,a,b,w,h,c); }
    void pipe(Finish s,std::span<const V3> path,float radius,Color color={}) {
        bucket[s].add(gfx::makeTube(path,radius,10),Mat4::identity(),color);
    }
    void obstacle(V3 position,V3 size,float yaw=0.f,float pitch=0.f) {
        art.obstacles.push_back({.position=position,.halfExtent=size*.5f,.yaw=yaw,.pitch=pitch});
    }
    // Called with only this sign's meshes in the material buckets.
    static int walkCell(float coordinate) { return int(std::floor(coordinate/walkCellSize)); }
};

enum class District { Westbank, Foundry, Civic, Eastbank, Orchard };
District districtAt(const CityLayout& city,V3 p);
void lettering(Art& a,Finish slot,std::string_view text,V3 center,V3 right,V3 up,float size,Color col={});
float pattern(float x,float y,int frequency,uint32_t seed);
gfx::Light stripLight(V3 center,V3 direction,V3 halfSpan,float thickness,float lumens,float range,
                      float inner,float outer,Color color);
gfx::Environment lighting();
inline float smooth(float x) { x=rf::clamp(x); return x*x*(3.f-2.f*x); }

// Keep every luminous strip in the ceiling mesh. A single row of wide
// downlights models their shared diffuse output, avoiding a separate area
// light and wet specular lobe per lane. Keep power per metre continuous
// when adjusting the pitch to a particular tube length.
template<class Position>
void addTunnelPools(WorldArt& world,float run,float height,bool slip,Position position) {
    if (run<=0.f) return;
    const float spacing=slip?9.f:std::min(7.5f,height*1.17f);
    const unsigned count=unsigned(std::ceil(run/spacing));
    const float pitch=run/float(count);
    const float flux=pitch*(slip?86.f:110.f)*height/6.61f;
    for (unsigned index=0;index<count;++index) {
        const float station=(float(index)+.5f)*pitch;
        // Ease the change from street illumination at both portals. A
        // slip lane shares the end of its run with the main bore.
        const float edge=std::min(station,run-station);
        const float gain=rf::mix(slip && station>run*.5f?.32f:.50f,1.f,smooth(edge/25.f));
        auto lamp=gfx::spotLightLumens(position(station)+V3{0,height,0},{0,-1,0},
            flux*gain,slip?12.75f:15.5f,1.05f,1.43f,tunnelTint());
        lamp.sourceRadiusMetres=.24f;
        lamp.contactShadowReach=lamp.fogScattering=0.f;
        lamp.stableDirectLighting=true;
        world.tunnelLights.push_back(lamp);
    }
}

} // namespace relay::scenery
