#include "scenery/advertising.hpp"
#include "scenery/art.hpp"
#include "scenery/airport_art.hpp"
#include "scenery/stream_plan.hpp"
#include "scenery/city_destinations.hpp"
#include "scenery/entries.hpp"
#include "scenery/facilities.hpp"
#include "scenery/furniture.hpp"
#include "scenery/highway_groves.hpp"
#include "scenery/landmarks.hpp"
#include "scenery/glassport_ridge.hpp"
#include "scenery/northstar_track.hpp"
#include "scenery/northstar_facilities.hpp"
#include "scenery/northstar_admission.hpp"
#include "scenery/harbor_fleet.hpp"
#include "scenery/harbor_industry.hpp"
#include "scenery/salvage_yard.hpp"
#include "scenery/southern_rocks.hpp"
#include "scenery/materials.hpp"
#include "scenery/regional_materials.hpp"
#include "scenery/metro.hpp"
#include "scenery/parcels.hpp"
#include "scenery/roads.hpp"
#include "scenery/sign_atlas.hpp"
#include "scenery/night_irradiance.hpp"
#include "scenery/workshop_advertising.hpp"
#include "scenery/signs.hpp"
#include "scenery/storefronts.hpp"
#include "scenery/terrain.hpp"
#include "scenery/vegetation.hpp"
#include "scenery/waterfront.hpp"

#include <algorithm>
#include <chrono>
#include <frontier/jobs.hpp>
#include <frontier/platform.hpp>
#include <jsd/assets.hpp>
#include <limits>

namespace relay {

namespace {
using namespace scenery;

void buildCityBase(Art& a,const OpenWorld& world,const LoadingProgress& loading) {
    const auto& city=cityLayout();
    const auto assets=rf::executableDirectory()/"assets"/"glassport";
    const auto& caps=a.capabilities();
    // Software rasterizers use system memory for all GPU resources as well as mesh staging.
    if (rf::GraphicsDriver{caps.renderer,caps.version}.isSoftware()) a.textureSourceLimit=256;
    a.elevatedRoads=&city.highway();
    std::string_view stage;
    float progress=0.f;
    const auto setStage=[&](std::string_view name,float fraction) {
        stage=name;
        progress=fraction;
        if (loading) loading(stage,progress);
    };
    if (loading) a.loadHeartbeat=[&] { loading(stage,progress); };
    setStage("Preparing city materials",.04f);
    a.art.environment=lighting();
    const auto sky=jsd::loadHdr(assets/"daylight.hdr");
    a.art.environment.image=a.uploadToRenderer([&](auto& renderer) {
        return renderer.createEnvironment(sky.width,sky.height,sky.rgb,1.65f);
    });
    const auto sunset=jsd::loadHdr(assets/"sunset.hdr");
    a.art.sunset=a.uploadToRenderer([&](auto& renderer) {
        return renderer.createEnvironment(sunset.width,sunset.height,sunset.rgb,2.1f);
    });
    roadTextures(a,assets);
    a.material(Ground,{.82f,.84f,.79f,1},.92f,false);
    landscapeTexture(a,assets);
    architectureFinishes(a,assets);
    signMaterials(a,assets/"signs");
    prepareWorkshopAdvertising(a,city);
    streetFinishes(a,assets);
    foundryFinishes(a,assets);
    workshopMaterials(a,assets,false);
    districtFinishes(a,assets/"materials");
    outdoorFinishProfiles(a);
    regionalFinishes(a);
    a.finish[Roof].castShadow=true;
    setStage("Shaping terrain and sidewalks",.15f);
    terrain(a,city);

    setStage("Building streets and bridges",.30f);
    a.clusterBatches=true;
    a.clusterStaticPaving=true;
    a.fixtures.prepare(city);
    const auto lamps=streetLampMeshes(a);
    for (unsigned i=0;i<city.streets().size();++i) {
        progress=.30f+.16f*float(i)/city.streets().size();
        if (loading && i%32u==0u) loading(stage,progress);
        streetMesh(a,city,city.streets()[i],i);
        if (a.deferred && i%32u==31u) a.finishClusters();
    }
    const IslandPlants islandPlants(a);
    unsigned garden=0;
    for (const auto& [center,radius]:city.roundabouts()) {
        roundaboutGarden(a,city,islandPlants,center,radius,++garden);
        if (a.deferred && garden%24u==0u) a.finishClusters();
    }
    setStage("Connecting motorways and waterways",.46f);
    highwayNetwork(a,city);
    waterways(a,city);
    // Release the expanded road batches before generating the building and vegetation geometry.
    a.finishClusters();
    a.finishRoadMeshes();
    setStage("Building Glassport's neighbourhoods",.50f);
    glassportLookout(a,city);
    auto lots=cityBlocks(a,city,[&](std::string_view phase,float fraction) {
        setStage(phase,.50f+.20f*fraction);
    });
    setStage("Building Southhaven harbour",.70f);
    southhaven::industry(a,city,lots);
    setStage("Adding city destinations",.71f);
    buildCityDestinations(a,city);
    a.indexStreetWalks();
    setStage("Fitting storefronts",.72f);
    neighborhoodStorefronts(a,city);
    a.finishClusters();
    setStage("Preparing facades and skyline",.73f);
    a.finishBuildingLods();
    setStage("Adding street fixtures and landscaping",.77f);
    const auto releaseClusterSource=[&] {
        if (a.deferred) a.finishClusters();
    };
    orchardCircuit(a,city,world.track(Venue::Orchard));
    northstarTrack(a);
    northstarFacilities(a);
    glassportStadium(a,city);
    salvage::build(a);
    northstar_venue::admission(a);
    southhaven::build(a);
    for (const auto& vessel:southhaven::fleet) southhaven::coastalCargo(a,vessel);
    setStage("Building Glassport International Airport",.78f);
    buildAirport(a,city);
    setStage("Building the Glassport Metro",.81f);
    buildMetro(a,city);
    buildingEntries(a,city);
    // Resolve the structural envelope first. Signals have priority over
    // lighting and movable furniture at every junction, including the airport.
    for (unsigned i=0;i<city.junctions().size();++i) {
        junctionMesh(a,city,i);
        if (a.deferred && i%32u==31u) a.finishClusters();
    }
    for (unsigned i=0;i<city.streets().size();++i) {
        streetLamps(a,city,city.streets()[i],i,lamps);
        if (a.deferred && i%32u==31u) a.finishClusters();
    }
    junctionStreetLights(a,city,lamps);
    setStage("Adding street fixtures and landscaping",.82f);
    orchardRows(a,city,lots);
    countryTreeBelts(a,city,lots);
    civicSquare(a,city);
    releaseClusterSource();
    setStage("Placing street fixtures",.84f);
    streetAmenities(a,city);
    releaseClusterSource();
    riverPromenade(a,city,lots);
    shorelineGuards(a,city);
    downtownTrees(a,city);
    releaseClusterSource();
    setStage("Fitting street signs",.86f);
    sidewalkFurniture(a,city);
    streetNameSigns(a,city);
    streetTrafficSigns(a,city);
    releaseClusterSource();
    roadGuideGantry(a,city,4,5,65);
    roadGuideGantry(a,city,12,277,21);
    roadGuideGantry(a,city,83,279,85);
    roadGuideGantry(a,city,89,280,90);
    roadGuideGantry(a,city,282,285,286);
    advanceDirectionSigns(a,city);
    districtEntranceSigns(a,city);
    cityAdvertising(a,city,lots);
    prepareNightReflectionBoxes(a,city);
    bakeNightIrradiance(a,city);
    releaseClusterSource();
    setStage("Landscaping hills and verges",.89f);
    landscapeDetails(a,city,assets);
    southernRocks(a,city);
    glassportRidge(a,city);
    sidewalkWalks(a,city);
    highwayGroves(a,city,lots);
    // Later visual recipes use stored placement parameters; the placement index is no longer needed.
    a.streetWalks.clear();
    a.fixtures.finish(a.art);
    setStage("Preparing scenery for rendering",.92f);
    a.finishClusters();
    a.finishRoadMeshes();
    // Deferred detail recipes and retiring terrain tiles keep their own lifetimes.
    a.clusterStaticPaving=false;
    for (unsigned i=0;i<city.junctions().size();++i) {
        const auto& node=city.junctions()[i];
        if (node.streets.size()<3 || i%2u!=0u) continue;
        const auto pos=node.position+V3{0,2.9f,0};
        a.art.probes.push_back({800u+i,pos,{108.f,34.f,108.f},0,180,27.f});
    }
    const auto& foundry=city.streetBetween(foundryWestJunction,65);
    for (const float d:{27.f,83.f}) {
        auto position=foundry.at(d,4.0f);
        position.y=city.elevation(position.x,position.z)+3.f;
        a.art.probes.push_back({1500u+unsigned(d),position,{98.f,28.f,98.f},1,160,38.f});
    }
    struct AvenueProbe { unsigned from,to; float part; };
    constexpr std::array avenues{
        AvenueProbe{12,277,.35f},AvenueProbe{12,277,.73f},
        AvenueProbe{83,279,.51f},AvenueProbe{89,280,.53f},
        AvenueProbe{282,285,.56f},AvenueProbe{58,102,.54f},
        AvenueProbe{13,14,.41f},AvenueProbe{164,156,.57f}
    };
    for (unsigned i=0;i<avenues.size();++i) {
        const auto [from,to,part]=avenues[i];
        const auto& avenue=city.streetBetween(from,to);
        auto position=avenue.at(avenue.length*part,-avenue.halfWidth*.29f);
        position.y=city.elevation(position.x,position.z)+4.4f;
        a.art.probes.push_back({1660u+i,position,{96.f,43.f,96.f},1,174,32.f});
    }
    for (const auto& event:world.events()) {
        auto pos=world.track(event.venue).lane(4.f,0.f,2.9f);
        a.art.probes.push_back({1200u+unsigned(event.venue),pos,{131.f,34.f,131.f},0,180,8.f});
    }
    a.loadHeartbeat={};
}

}

using scenery::Art;
using scenery::CityVisuals;

struct CityBuild::Impl {
    struct PreparedMesh {
        Art::ClusterMesh batch;
        gfx::IndexedTriangles indexed;
        V3 low,high;
    };
    struct TerrainUpload {
        TerrainTile tile;
        std::size_t nextSurface{};
        std::vector<StaticBatch> batches;
    };
    CityVisuals deferred;
    Art art;
    CityVisuals::Grid::iterator active=deferred.cells.end();
    const unsigned preparationThreads=std::clamp((rf::availableHardwareThreads()+2u)/3u,1u,3u);
    std::deque<std::future<PreparedMesh>> prepared;
    std::deque<std::future<TerrainTile>> preparingTerrain;
    std::optional<TerrainUpload> readyTerrain;
    std::unique_ptr<rf::Jobs> preparationWorkers;
    StreamPlan plan;

    Impl(gfx::Renderer& renderer,const OpenWorld& world,V3 start,const LoadingProgress& loading,
         CityRenderDispatch dispatch)
        : art(renderer,{.76f,.86f,.67f,1}) {
        art.renderDispatch=std::move(dispatch);
        art.deferred=&deferred;
        art.startingDistrict=start;
        buildCityBase(art,world,loading);
        for (auto& bucket:art.bucket) Mesh{}.swap(bucket.vertices);
    }

    ~Impl() {
        preparationWorkers.reset();
        if (!readyTerrain) return;
        for (const auto& batch:readyTerrain->batches)
            for (const auto mesh:{batch.mesh,batch.coarse}) if (mesh.value)
                art.uploadToRenderer([&](auto& renderer) { renderer.destroyMesh(mesh); });
    }

    using Cluster=CityVisuals::Grid::iterator;

    rf::Jobs& workers() {
        if (!preparationWorkers)
            preparationWorkers=std::make_unique<rf::Jobs>(preparationThreads);
        return *preparationWorkers;
    }

    void publishPrepared(std::deque<std::future<PreparedMesh>>::iterator ready) {
        auto mesh=ready->get();
        prepared.erase(ready);
        auto& batch=mesh.batch;
        art.upload(batch.vertices,batch.finish,batch.layer,mesh.low,mesh.high,false,batch.buildingLod,&mesh.indexed);
    }

    void stageCluster() {
        const auto vertices=art.clusters.begin()->second.size();
        if (vertices<96u || vertices>Art::stagedVertices || preparationThreads==1u) {
            art.finishClusterBatch();
            return;
        }
        // The worker owns just this vertex array. The scene and renderer remain on their owning thread.
        prepared.push_back(workers().submit([batch=art.takeClusterBatch()]() mutable {
            const auto [low,high]=Art::limits(batch.vertices);
            auto indexed=gfx::indexTriangleSoup(batch.vertices);
            return PreparedMesh{std::move(batch),std::move(indexed),low,high};
        }));
    }

    void uploadTerrainStep() {
        auto& pending=*readyTerrain;
        auto& batches=art.art.batches;
        if (pending.nextSurface<pending.tile.surfaces.size()) {
            const auto first=batches.size();
            uploadTerrainSurface(art,pending.tile.surfaces[pending.nextSurface++]);
            // Hold the replacement off the visible index until all surface materials
            // have their resident coverage. The finer soil mesh is optional.
            for (auto i=first;i<batches.size();++i) pending.batches.push_back(std::move(batches[i]));
            batches.resize(first);
        }
        if (pending.nextSurface<pending.tile.surfaces.size()) return;
        for (auto& batch:pending.batches) batches.push_back(std::move(batch));
        art.builtTerrainTiles.push_back(pending.tile.tile);
        readyTerrain.reset();
    }

    void retireTerrainFallback() {
        for (const unsigned tile:art.builtTerrainTiles) {
            art.art.fineTerrainTiles[tile]=1u;
            auto& meshes=art.terrainFallbackMeshes[tile];
            for (const auto mesh:meshes)
                art.uploadToRenderer([&](auto& renderer) { renderer.destroyMesh(mesh); });
            meshes.clear();
        }
        art.builtTerrainTiles.clear();
    }

    void finish(Cluster cluster) {
        for (const auto& build:cluster->second.terrain) {
            auto tile=build();
            for (auto& surface:tile.surfaces) uploadTerrainSurface(art,surface);
            art.builtTerrainTiles.push_back(tile.tile);
        }
        while (!cluster->second.jobs.empty()) {
            cluster->second.jobs.front()();
            cluster->second.jobs.pop_front();
        }
        art.finishClusters();
        if (cluster==active) active=deferred.cells.end();
        deferred.cells.erase(cluster);
    }

    void warm(V3 center,float radius,const LoadingProgress& loading) {
        plan.invalidate();
        // Cold city construction is already on CityPreload's worker. During
        // a live district change the owner must still pump the camera and
        // input between terrain, indexing and upload jobs.
        const bool interactive=loading && !art.renderDispatch;
        using Clock=std::chrono::steady_clock;
        auto nextFrame=Clock::now();
        std::size_t total=0, finished=0;
        const auto pump=[&] {
            if (!interactive || Clock::now()<nextFrame) return;
            loading("Loading district",total?float(finished)/float(total):0.f);
            nextFrame=Clock::now()+std::chrono::milliseconds(1);
        };
        const auto wait=[&](auto& future) {
            if (interactive)
                while (future.wait_for(std::chrono::milliseconds(1))==std::future_status::timeout) pump();
        };
        const auto publish=[&] {
            wait(prepared.front());
            publishPrepared(prepared.begin());
            pump();
        };
        const auto terrain=[&] {
            while (readyTerrain || !preparingTerrain.empty()) {
                if (!readyTerrain) {
                    wait(preparingTerrain.front());
                    readyTerrain.emplace(TerrainUpload{preparingTerrain.front().get(),0u,{}});
                    preparingTerrain.pop_front();
                }
                uploadTerrainStep();
                pump();
            }
        };
        while (!prepared.empty()) publish();
        terrain();
        if (loading) {
            for (auto cluster=deferred.cells.begin();cluster!=deferred.cells.end();++cluster)
                if (cluster==active || CityVisuals::distance(cluster->first,center)<=radius) ++total;
            loading("Loading district",total?0.f:1.f);
        }
        const auto load=[&](Cluster cluster) {
            if (!interactive) finish(cluster);
            else {
                // Keep all ownership in the live streaming queues, so Esc
                // leaves a resumable cell even halfway through a transfer.
                active=cluster;
                auto& cell=cluster->second;
                while (!cell.terrain.empty()) {
                    preparingTerrain.push_back(workers().submit(std::move(cell.terrain.front())));
                    cell.terrain.pop_front();
                    if (preparingTerrain.size()>=preparationThreads) terrain();
                }
                terrain();
                while (!cell.jobs.empty()) {
                    cell.jobs.front()();
                    cell.jobs.pop_front();
                    pump();
                }
                art.finishPalms();
                while (!art.clusters.empty()) {
                    if (prepared.size()>=6u) publish();
                    stageCluster();
                    pump();
                }
                while (!prepared.empty()) publish();
                active=deferred.cells.end();
                deferred.cells.erase(cluster);
            }
            if (loading) loading("Loading district",float(++finished)/float(total));
        };
        if (active!=deferred.cells.end()) load(active);
        for (auto cluster=deferred.cells.begin();cluster!=deferred.cells.end();) {
            const auto candidate=cluster++;
            if (CityVisuals::distance(candidate->first,center)<=radius) load(candidate);
        }
    }

};

CityBuild::CityBuild(gfx::Renderer& renderer,const OpenWorld& world,V3 start,const LoadingProgress& loading,
                     CityRenderDispatch dispatch)
    : impl_(std::make_unique<Impl>(renderer,world,start,loading,std::move(dispatch))) {
    if (loading) loading("Loading the starting district",.94f);
    const LoadingProgress districtProgress=loading?LoadingProgress{[&](std::string_view phase,float completion) {
        loading(phase,.94f+.05f*completion);
    }}:LoadingProgress{};
    impl_->warm(start,CityVisuals::startupRadius,districtProgress);
    // Avoid copying the entire city when late street detail crosses the
    // initial capacity. Reserve slots, not initialized geometry. The busiest
    // mixed districts publish about 60 batches/cell on the ring route.
    const std::size_t extra=impl_->deferred.cells.size()*96u;
    auto& scene=impl_->art.art;
    scene.batches.reserve(scene.batches.size()+extra);
    scene.visibility.reserve((scene.batches.size()+extra)/2u);
    scene.indexBatches();
    impl_->retireTerrainFallback();
    impl_->art.renderDispatch={};
    if (loading) loading("Ready to drive",1.f);
}

CityBuild::~CityBuild()=default;

WorldArt& CityBuild::world() { return impl_->art.art; }

std::size_t CityBuild::pendingClusters() const {
    const auto& state=*impl_;
    return state.deferred.cells.size()+state.prepared.size()+state.preparingTerrain.size()+
        std::size_t(state.readyTerrain.has_value());
}

bool CityBuild::advance(V3 eye,std::span<const V3> ahead,const rf::CullingFrustum* textureGuard,
                        float frameSeconds,std::span<const scene_detail::StreamBranch> branches,float speed) {
    auto& state=*impl_;
    const auto end=state.deferred.cells.end();
    using Clock=std::chrono::steady_clock;
    // Keep work per second steadier at driving frame rates and bound the scheduling window.
    const auto slice=std::chrono::microseconds(static_cast<int>(std::clamp(frameSeconds,.012f,.043f)*60000.f));
    const auto deadline=Clock::now()+slice;
    const auto first=world().batches.size();
    if (!state.readyTerrain) {
        const auto ready=std::ranges::find_if(state.preparingTerrain,[](const auto& task) {
            return task.wait_for(std::chrono::seconds(0))==std::future_status::ready;
        });
        if (ready!=state.preparingTerrain.end()) {
            state.readyTerrain.emplace(Impl::TerrainUpload{ready->get(),0u,{}});
            state.preparingTerrain.erase(ready);
        }
    }
    for (unsigned i=0;i<3u && state.readyTerrain && Clock::now()<deadline;++i)
        state.uploadTerrainStep();
    while (!state.prepared.empty() && Clock::now()<deadline) {
        const auto ready=std::ranges::find_if(state.prepared,[](const auto& task) {
            return task.wait_for(std::chrono::seconds(0))==std::future_status::ready;
        });
        if (ready==state.prepared.end()) break;
        state.publishPrepared(ready);
    }
    const bool stageTerrain=state.preparingTerrain.size()+unsigned(state.readyTerrain.has_value())<
                            state.preparationThreads+1u;
    // Do not pay for a fresh district search after a heavy terrain upload.
    // Once those queues drain, the next frame can select work again.
    if ((state.active==end || stageTerrain) && Clock::now()<deadline) {
        auto& cells=state.deferred.cells;
        state.plan.refresh(cells,eye,ahead,branches,speed,textureGuard,frameSeconds);
        if (state.active==end) state.active=state.plan.nextGeometry(cells);
        // Keep workers fed, but leave the foreground upload budget and queue caps intact.
        const auto limit=state.preparationThreads+1u-unsigned(state.readyTerrain.has_value());
        while (state.preparingTerrain.size()<limit && Clock::now()<deadline) {
            auto cluster=state.plan.nextTerrain(cells);
            if (cluster==end) break;
            auto& cell=cluster->second;
            state.preparingTerrain.push_back(state.workers().submit(std::move(cell.terrain.front())));
            cell.terrain.pop_front();
            if (cell.terrain.empty() && cell.jobs.empty() && cluster!=state.active) cells.erase(cluster);
        }
    }
    if (state.active!=end) {
        auto& jobs=state.active->second.jobs;
        for (unsigned i=0;i<48u && !jobs.empty() && Clock::now()<deadline;++i) {
            jobs.front()();
            jobs.pop_front();
        }
        if (jobs.empty()) {
            constexpr std::size_t maxPrepared=6;
            for (unsigned i=0;i<24u && !state.art.clusters.empty() && state.prepared.size()<maxPrepared;++i) {
                if (Clock::now()>=deadline) break;
                state.stageCluster();
            }
            if (state.art.clusters.empty()) {
                if (state.active->second.terrain.empty()) state.deferred.cells.erase(state.active);
                state.active=end;
            }
        }
    }
    const bool added=world().batches.size()!=first;
    if (added) world().indexNewBatches();
    state.retireTerrainFallback();
    return added;
}

void CityBuild::warm(V3 center,float radius,const LoadingProgress& loading) {
    const LoadingProgress districtProgress=loading?LoadingProgress{[&](std::string_view phase,float completion) {
        loading(phase,.94f*completion);
    }}:LoadingProgress{};
    const auto publish=[&] {
        world().indexNewBatches();
        impl_->retireTerrainFallback();
    };
    try {
        impl_->warm(center,radius,districtProgress);
    } catch (...) {
        // Progress can interrupt between completed clusters. Keep their meshes indexed.
        publish();
        throw;
    }
    publish();
    if (loading) loading("Ready to drive",1.f);
}

WorldArt buildCity(gfx::Renderer& renderer,const OpenWorld& world,const LoadingProgress& loading) {
    Art a(renderer,{.76f,.86f,.67f,1});
    buildCityBase(a,world,loading);
    a.art.indexBatches();
    if (loading) loading("Ready to drive",1.f);
    return std::move(a.art);
}

} // namespace relay
