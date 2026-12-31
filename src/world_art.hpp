#pragma once

#include "geometry.hpp"
#include "rain_cover.hpp"
#include "highway_guidance.hpp"
#include "loading_progress.hpp"
#include "occlusion_grid.hpp"
#include "open_world.hpp"
#include "scene_visibility.hpp"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>

namespace relay {

namespace scene_detail { struct StreamBranch; }

enum class SceneryLayer {
    Main, SurfaceDetail, Clutter, ArchitectureDetail, CloseDetail, Advertising, VegetationDetail, Billboard, PublicSpace,
    Buildings, Skyline, Infrastructure, Ridge, StadiumInterior
};
enum class ReflectiveSurface { None, StreetFilm, Asphalt, Pools, Waterway };
enum class RoadsideLod { None, Mast, Bench, Bin, Count };
struct StaticBatch {
    gfx::MeshId mesh;
    gfx::Material material;
    V3 center, halfExtent;
    gfx::MeshId coarse{};
    float detailRange{};
    SceneryLayer layer=SceneryLayer::Main;
    ReflectiveSurface reflection=ReflectiveSurface::None;
    float fineRange{};
    bool fixture{};
    bool streamed{};
    std::optional<Mat4> model{};
    bool lampDiffuser{};
    bool fineSelected{};
    bool ledDisplay{};
    bool facadeAtlas{};
    unsigned terrainFallbackTile{};
    unsigned roadsideSign=~0u,nextRoadsideBatch=~0u;
    unsigned buildingLod=~0u;
    bool windowEmission{};
    bool highwayPanel{};
    bool roadsideProxy{};
    bool motorwayPaint{};
    bool roadMarking{};
    unsigned roofLighting=~0u;
    int groveBand{}; // shared clump ID: positive for geometry, negative for the crossed cards
    float detailReveal{}; // camera-only weight for arriving facade trim
};
// One entry per illuminated edge, independent of building detail and streaming.
// The same midpoint samples are used for every frame and every camera.
struct RoofLightStrip {
    V3 first,step,outward;
    float sampleArea{};
    unsigned count{};
    static RoofLightStrip make(V3 from,V3 to,V3 up) {
        const auto across=to-from;
        const float span=rf::length(across);
        const auto n=std::max(1u,unsigned(std::ceil(span/1.65f)));
        const V3 step=across/float(n);
        return {from+(up+step)*.5f,step,rf::normalized(rf::cross(across,up)),
            rf::length(up)*span/float(n),n};
    }
};
struct BuildingLod {
    V3 center, halfExtent;
    std::vector<gfx::MeshId> streamedMeshes;
    std::vector<gfx::TextureId> colorTextures;
    std::vector<gfx::TextureId> surfaceTextures;
    std::vector<gfx::TextureId> emissionTextures;
    // Room backdrops are much smaller on screen than wall sheets.
    // Group the channels separately so a furnished tower cannot consume
    // an entire block's facade forecast.
    struct Interior { gfx::TextureId color,light,normal,orm; };
    std::vector<Interior> interiors;
    bool detailed{};
    float detailHoldSeconds{};
    // Weight of the full wall behind the resident skyline during a handoff.
    float detailBlend{};
    // Primary wall colours take precedence over mouldings and interior finishes.
    std::vector<gfx::TextureId> facadePreviews{};
};
struct SignalHead { V3 position; float yaw; unsigned junction; bool alternate; unsigned roadsideSign=~0u; bool overnightFlash{}; unsigned stage{},stageCount{2},street=~0u,lane{}; float station{}; bool horizontal{}; };
struct IntersectionLamp { unsigned junction; V3 foot; unsigned light; };
struct ParkingBay {
    V3 position,forward;
    float width,length;
    unsigned seed;
    bool sheltered{};
};
inline constexpr std::uint64_t motorwayLampBase=1ull<<35;
enum class CitySignType { Storefront, Blade, Rooftop, Shelter, StreetPoster, DistrictBoard, BeltwayBillboard, IlluminatedBillboard, Count };
struct CitySign {
    V3 center, normal;
    float width, height;
    CitySignType type;
    unsigned design{};
    std::optional<V3> approachView{};
    unsigned workshop=~0u, motorway=~0u;
};
struct DistrictSign {
    V3 foot,normal;
    unsigned street,from,to;
    float station,width;
};
struct AdvanceDirectionSign {
    V3 position, normal;
    float advanceMetres{};
    unsigned approach{},junction{};
    std::array<unsigned,2> branches{};
    unsigned directions{};
    bool service{};
    unsigned entrance=~0u;
};
struct CountdownSign {
    MotorwayWarning plan;
    V3 support,normal;
    bool median{};
};
enum class HighwayGuideKind { Departure, Confirmation, Entrance };
struct HighwayGuideSign {
    V3 rightSupport, normal;
    float station{}, clearance{};
    unsigned exitRamp{};
    HighwayGuideKind kind{};
};
struct RoadsideSignArt {
    V3 position;
    float yaw{};
    unsigned firstBatch=~0u;
    RoadsideLod lod=RoadsideLod::None;
    std::uint64_t lodFrame{};
    bool proxySelected{};
    bool supportsHighwayPanel{};
};
struct StaticNode {
    V3 center, halfExtent;
    unsigned begin, end, left{}, right{};
    bool casts:1{}, reflects:1{}, hasBuildings:1{}, hasRidge:1{}, hasStructure:1{};
    std::uint8_t distantMask{}; // One bit per batch in each eight-entry leaf.
    std::uint8_t continuationMask{},prefetchMask{}; // Farther detail and upload-only traversal.
    std::uint8_t casterMask{},reflectionMask{},propMask{},fineMask{};

    // Both initial construction and incremental streaming merge child masks.
    // A bit is an exact index only at a leaf. A zero rules out the whole branch.
    void mergeMasks(const StaticNode& a,const StaticNode& b) {
        distantMask=a.distantMask | b.distantMask;
        continuationMask=a.continuationMask | b.continuationMask;
        prefetchMask=a.prefetchMask | b.prefetchMask;
        casterMask=a.casterMask | b.casterMask;
        reflectionMask=a.reflectionMask | b.reflectionMask;
        propMask=a.propMask | b.propMask;
        fineMask=a.fineMask | b.fineMask;
    }
};
struct MapBuildingWing {
    V3 center;
    float halfWidth,halfDepth;
};
struct MapStreetAccess {
    V3 door,sidewalk;
};
enum class FacadeFamily : unsigned char { Unassigned, Historic, Residential, Industrial, Modern, Glass, Concrete };

struct MapBuilding {
    V3 center, front, right;
    float halfWidth, halfDepth;
    bool landmark{};
    std::optional<MapBuildingWing> rearWing;
    std::optional<unsigned> sourceStreet{};
    bool suburbanHouse{};
    std::optional<MapStreetAccess> streetAccess{};
    bool commercial{};
    bool industrial{};
    bool palisadeRow{};
    unsigned facadeSeed{};
    FacadeFamily facadeFamily{};
    float roofHeight{};
    unsigned facadeFinish{};
    bool innerCityMajor{},tower{};
};
struct MapRecreation {
    V3 center,front,right;
    float halfWidth,halfDepth;
    MapStreetAccess streetAccess;
    unsigned sourceStreet;
};
struct SidewalkWalk {
    V3 start, end;
    unsigned seed;
    bool elevated{};
};
struct MonumentSpot {
    gfx::Light light;
    bool accent{},ridge{};
};
struct EscalatorRun {
    V3 bottom,top;
    unsigned steps{};
    bool ascending{};
};
struct MetroAccess {
    V3 entrance,axis,platform;
    unsigned flights{};
    float stairWidth{},rise{},run{};
    V3 lift,liftTop;
};
struct PlazaScreen { V3 position,normal; bool station; };
struct FoodCourt { V3 center,front; };

struct MetroMeshPart {
    gfx::MeshId mesh;
    gfx::Material material;
    bool marker{};
};
struct IndustrialChimney {
    V3 outlet;
    float radius,phase;
    bool masonry;
};
struct PavingGrid {
    float x0{},z0{},dx{},dz{};
    int width{},height{};
    std::vector<float> heights;

    float& at(int x,int z) { return heights[std::size_t(z)*width+x]; }
    float at(int x,int z) const { return heights[std::size_t(z)*width+x]; }
    float elevation(const CityLayout& city,V3 p) const {
        if (heights.empty()) return city.elevation(p.x,p.z);
        const float x=(p.x-x0)/dx,z=(p.z-z0)/dz;
        if (x<0.f || z<0.f || x>=float(width-1) || z>=float(height-1)) return city.elevation(p.x,p.z);
        const int i=int(x),j=int(z);
        const float u=x-i,v=z-j;
        const float a=at(i,j),b=at(i+1,j+1),c=u<v?at(i,j+1):at(i+1,j);
        if (!std::isfinite(a+b+c)) return city.elevation(p.x,p.z);
        return a+(b-a)*std::min(u,v)+(c-a)*std::abs(u-v);
    }
};
struct FixtureAudit { unsigned sampled{},avoided{},checked{},conflicts{}; };

struct WorldArt {
    FixtureAudit fixtureAudit;
    RainCover rainCover;
    PavingGrid pavingGrid;
    std::vector<unsigned char> fineTerrainTiles;
    std::vector<StaticBatch> batches;
    std::vector<BuildingLod> buildingLods;
    std::vector<V3> obstructionLights;
    std::vector<std::vector<RoofLightStrip>> roofLighting;
    std::vector<gfx::MeshId> preparedMeshes;
    std::vector<gfx::TextureId> preparedTextures;
    std::vector<gfx::TextureId> facadeAtlases;
    gfx::TextureId skylineColor{},skylineLight{};
    std::vector<gfx::VirtualTextureId> virtualMaterials;
    std::vector<StaticNode> visibility;
    std::vector<unsigned> visibilityRoots;
    std::vector<unsigned> planarWaterBatches;
    SceneVisibility ventVisibility,tunnelLightVisibility;
    SceneVisibility facadeVisibility,lampVisibility,walkwayLightVisibility,plazaLightVisibility,monumentLightVisibility,
        signalVisibility,fixtureVisibility,airportLampVisibility,airportSpotVisibility,entryLightVisibility;
    std::vector<OpaqueFacade> opaqueFacades;
    std::vector<gfx::Light> lights;
    std::vector<ParkingBay> parkingBays;
    std::vector<unsigned> streetLights;
    std::vector<float> streetLightOverlapGain;
    std::vector<IntersectionLamp> intersectionLamps;
    std::vector<unsigned> walkwayLights; // Roadside poles can be knocked down.
    std::vector<unsigned> plazaLights;   // Fixed station and display downlights.
    std::vector<unsigned> entryLights,houseLights;
    std::vector<unsigned> roadsideLightOwners;
    std::vector<unsigned> fuelLights;
    std::vector<unsigned> hotelEntranceLights;
    std::vector<unsigned> fixtureLights;
    std::vector<unsigned> airportFixtureLights;
    std::vector<airport::Lamp> airportLamps;
    std::vector<gfx::Light> tunnelLights; // always on, independent of outdoor light sensors
    std::vector<gfx::Light> airportSpots;
    unsigned airportGuideSigns{};
    unsigned parkingEntrySigns{},buildingEntryLights{};
    unsigned stadiumSeats{},stadiumParkingSpaces{},stadiumParkingGates{};
    std::array<std::array<std::vector<MetroMeshPart>,2>,2> metroCars;
    unsigned metroStations{},metroPiers{};
    std::vector<MetroAccess> metroAccess;
    std::vector<EscalatorRun> escalators;
    std::vector<PlazaScreen> plazaScreens;
    gfx::MeshId escalatorStep{};
    gfx::MeshId airportBoom{},aircraftGear{},jetwaySleeve{};
    std::array<gfx::MeshId,2> aircraftModels{};
    std::vector<gfx::Light> highwaySignLights;
    std::vector<unsigned> highwaySignLightOwners;
    std::vector<MonumentSpot> monumentSpots;
    std::vector<gfx::ReflectionProbe> probes;
    std::vector<gfx::ReflectionBox> reflectionBoxes;
    std::array<uint64_t,2> selectedProbes{};
    std::vector<SignalHead> signalHeads;
    std::vector<CitySign> signs;
    std::vector<DistrictSign> districtSigns;
    std::vector<AdvanceDirectionSign> advanceSigns;
    std::vector<HighwayGuideSign> highwayGuideSigns;
    std::vector<CountdownSign> countdowns;
    std::vector<MotorwayDistances> distanceBoards;
    std::vector<RoadsideSignArt> roadsideSigns;
    unsigned waterBatches{};
    std::vector<gfx::FogVolume> plumes;
    std::vector<IndustrialChimney> industrialChimneys;
    std::optional<V3> industrialDistrict;
    std::array<unsigned,7> portBuildings{};
    unsigned portAds{};
    std::vector<WorldObstacle> obstacles;
    PromenadeGround promenade;
    std::vector<MapBuilding> mapBuildings;
    std::optional<V3> palisadeCenter;
    std::vector<MapRecreation> mapRecreation;
    std::vector<SidewalkWalk> sidewalkWalks;
    gfx::Environment environment;
    gfx::EnvironmentId sunset;
    unsigned buildings{}, outerBuildings{}, towers{}, highRises{}, refinedFronts{}, residentialYards{};
    std::array<unsigned,10> buildingRoofForms{};
    unsigned steppedTowers{};
    std::bitset<72> roomBackdropStyles{};
    unsigned downtownTrees{}, riverParkTrees{};
    unsigned transitStops{}, wasteBins{}, streetFixtures{};
    unsigned hydrants{}, recyclingStations{};
    std::vector<FoodCourt> foodCourts;
    std::array<unsigned,6> streetBusinessCounts{};
    unsigned streetSigns{}, highwaySigns{};
    unsigned utilityCovers{};
    // Appended on fine terrain upload, in world metres at the projected lid.
    // Only drilled castings can emit and each belongs to one terrain tile.
    std::vector<V3> manholeVents;
    float riverWalkMetres{};
    float tallestBuilding{};
    void indexBatches();
    void indexNewBatches();

private:
    void indexNewFixtures();
    unsigned indexedBatches_{};
    unsigned indexedVents_{},ventIndexAppends_{};
    unsigned indexedLights_{},indexedEntryLights_{},indexedPlazaLights_{};
    unsigned fixtureIndexAppends_{},entryIndexAppends_{},plazaIndexAppends_{};
};
WorldArt buildCity(gfx::Renderer&,const OpenWorld&,const LoadingProgress& loading={});
enum class WorkshopRoom { Performance, Body, Paint, Repair, Count };
struct WorkshopCameraBounds { V3 minimum,maximum; float approachSide; };
WorkshopCameraBounds workshopCameraBounds(const GarageSite&);
WorkshopCameraBounds workshopCameraBounds(WorkshopRoom);
WorldArt buildGarage(gfx::Renderer&,WorkshopRoom=WorkshopRoom::Performance,const GarageSite* site=nullptr);
WorldArt buildShowroom(gfx::Renderer&,Facility);
WorldArt buildShowcase(gfx::Renderer&);

// The dispatcher must finish the GPU operation before it returns. CPU scenery
// construction can run on a worker while the caller owns the graphics context.
using CityRenderDispatch=std::function<void(std::function<void()>)>;

class CityBuild {
public:
    // Full cells touching the driving district, with a margin for the chase
    // camera and the half-width of the terrain samples in neighbouring cells.
    static constexpr float entryRadius=130.f;
    CityBuild(gfx::Renderer&,const OpenWorld&,V3 start,const LoadingProgress& loading={},
              CityRenderDispatch dispatch={});
    ~CityBuild();
    WorldArt& world();
    std::size_t pendingClusters() const;
    bool advance(V3 eye,std::span<const V3> ahead,const rf::CullingFrustum* textureGuard=nullptr,
                 float frameSeconds=1.f/60.f, std::span<const scene_detail::StreamBranch> branches={},
                 float speed=0.f);
    void warm(V3 center,float radius,const LoadingProgress& loading={});

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace relay
