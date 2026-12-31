#include "art.hpp"
#include "city_queue.hpp"
#include "track_lighting.hpp"
#include "skyline_windows.hpp"
#include "materials.hpp"

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace relay::scenery {

namespace {
int fixtureCell(float value) { return int(std::floor(value/20.f)); }
std::uint64_t fixtureKey(int x,int z) {
    return (std::uint64_t(std::uint32_t(x))<<32u)|std::uint32_t(z);
}

// Clip a finite segment against consecutive half spaces. Every test uses
// the SAME surviving parameter interval, even for skewed booms on a hill.
struct Interval {
    float lo=0.f,hi=1.f;
    bool keep(float a,float b) {
        if (a<0.f && b<0.f) return false;
        if (a<0.f) lo=std::max(lo,a/(a-b));
        if (b<0.f) hi=std::min(hi,a/(a-b));
        return lo<=hi;
    }
    bool inside(float a,float b,float extent) {
        return keep(extent-a,extent-b) && keep(extent+a,extent+b);
    }
};
}

void FixtureClearance::solid(V3 center,V3 right,V3 extent) {
    const auto id=unsigned(solids_.size());
    solids_.push_back({center,right,extent});
    const float x=std::abs(right.x)*extent.x+std::abs(right.z)*extent.z;
    const float z=std::abs(right.z)*extent.x+std::abs(right.x)*extent.z;
    for (int i=fixtureCell(center.x-x);i<=fixtureCell(center.x+x);++i)
        for (int j=fixtureCell(center.z-z);j<=fixtureCell(center.z+z);++j)
            cells_[fixtureKey(i,j)].solids.push_back(id);
}

void FixtureClearance::slab(V3 a,V3 b,V3 c,V3 d,float depth,float clearance) {
    const auto half=[&](V3 p,V3 q,V3 r) {
        auto n=rf::cross(q-p,r-p);
        if (std::abs(n.y)<.00001f) return;
        if (n.y<0.f) std::swap(q,r);
        const auto id=unsigned(decks_.size());
        decks_.push_back({p,q,r,depth,clearance});
        const int west=fixtureCell(std::min({p.x,q.x,r.x})),east=fixtureCell(std::max({p.x,q.x,r.x}));
        const int south=fixtureCell(std::min({p.z,q.z,r.z})),north=fixtureCell(std::max({p.z,q.z,r.z}));
        for (int i=west;i<=east;++i) for (int j=south;j<=north;++j)
            cells_[fixtureKey(i,j)].decks.push_back(id);
    };
    half(a,b,c);
    half(a,c,d);
}

void FixtureClearance::prepare(const CityLayout& city) {
    // Protect the driving volume above the asphalt as well as the slab.
    // Station edges include the changing width of merges and taper lanes.
    for (const auto& road:city.highway().sections()) {
        for (std::size_t i=1;i<road.stations.size();++i) {
            const auto& a=road.stations[i-1];
            const auto& b=road.stations[i];
            slab(a.at(road.edge(a,-1.f)),b.at(road.edge(b,-1.f)),b.at(road.edge(b,1.f)),
                a.at(road.edge(a,1.f)),Highway::deckThickness,Highway::streetClearance);
        }
    }
    const auto& points=city.railway().points();
    for (std::size_t i=1;i<points.size();++i) {
        const auto& a=points[i-1];
        const auto& b=points[i];
        // The openings for lift shafts and stairs are also unavailable to street fixtures.
        constexpr float width=Railway::deckHalfWidth;
        slab(a.center-a.right*width,b.center-b.right*width,b.center+b.right*width,
            a.center+a.right*width,Railway::deckDepth);
    }
}

void FixtureClearance::sync(const WorldArt& world) {
    // All placement is serialized during generation. Index appended records
    // only, without retaining pointers into vectors that may reallocate.
    for (;nextObstacle_<world.obstacles.size();++nextObstacle_) {
        const auto& o=world.obstacles[nextObstacle_];
        auto e=o.halfExtent;
        if (o.pitch!=0.f) {
            const float s=std::abs(std::sin(o.pitch)),c=std::abs(std::cos(o.pitch));
            e={e.x,c*e.y+s*e.z,c*e.z+s*e.y};
        }
        solid(o.position,rf::rotate({1,0,0},o.yaw),e);
    }
    for (;nextBuilding_<world.mapBuildings.size();++nextBuilding_) {
        const auto& p=world.mapBuildings[nextBuilding_];
        const float h=p.roofHeight>.1f?p.roofHeight:12.f;
        const auto add=[&](V3 center,float w,float d) {
            // Reserve wall trim, projecting ledges and embedded foundations.
            solid(center+V3{0,h*.5f,0},p.right,{w+.28f,h*.5f+1.6f,d+.28f});
        };
        add(p.center,p.halfWidth,p.halfDepth);
        if (p.rearWing) add(p.rearWing->center,p.rearWing->halfWidth,p.rearWing->halfDepth);
        if (p.streetAccess && (p.innerCityMajor || p.tower)) {
            // Reserve the projecting lobby canopy at its own height. Short
            // sidewalk fixtures can still be placed beneath the overhang.
            const bool hotel=p.tower && p.commercial;
            const auto half=hotel?V3{12.f,1.10f,1.38f}:V3{7.15f,.84f,.87f};
            const auto center=p.streetAccess->door+p.front*half.z+V3{0,hotel?4.45f:3.1f,0};
            solid(center,p.right,half);
        }
    }
}

bool FixtureClearance::overlaps(const Probe& p,bool decksOnly) const {
    const auto a=p.from,b=p.to;
    const float r=p.radius+.045f,y=p.vertical?.035f:r;
    const int west=fixtureCell(std::min(a.x,b.x)-r),east=fixtureCell(std::max(a.x,b.x)+r);
    const int south=fixtureCell(std::min(a.z,b.z)-r),north=fixtureCell(std::max(a.z,b.z)+r);
    for (int i=west;i<=east;++i) for (int j=south;j<=north;++j) {
        const auto group=cells_.find(fixtureKey(i,j));
        if (group==cells_.end()) continue;
        for (const auto id:group->second.decks) {
            const auto& d=decks_[id];
            Interval t;
            const auto edge=[&](V3 origin,V3 end) {
                const auto e=end-origin;
                const float extra=std::sqrt(e.x*e.x+e.z*e.z)*r;
                return t.keep(rf::cross(e,a-origin).y+extra,rf::cross(e,b-origin).y+extra);
            };
            if (!edge(d.a,d.b) || !edge(d.b,d.c) || !edge(d.c,d.a)) continue;
            const auto n=rf::cross(d.b-d.a,d.c-d.a);
            const float u=rf::dot(n,a-d.a)/n.y,v=rf::dot(n,b-d.a)/n.y;
            const float tolerance=y+r*std::sqrt(n.x*n.x+n.z*n.z)/n.y;
            if (!t.keep(d.clearance+tolerance-u,d.clearance+tolerance-v) ||
                !t.keep(u+d.depth+tolerance,v+d.depth+tolerance)) continue;
            const float floor=p.mount.floor;
            // Do not let an ordinary street's bridge mounting exemption
            // bypass a crossing highway. A barrier exemption is local to
            // its mounting height, never to a separate carriageway below.
            if (d.clearance>0.f && (!p.mount.highway ||
                std::min(rf::mix(a.y-u,b.y-v,t.lo),rf::mix(a.y-u,b.y-v,t.hi))<floor-.75f)) return true;
            if (t.keep(a.y-u-floor,b.y-v-floor)) return true;
        }
        if (decksOnly) continue;
        for (const auto id:group->second.solids) {
            const auto& s=solids_[id];
            const auto u=a-s.center,v=b-s.center;
            Interval t;
            if (t.inside(u.y,v.y,s.extent.y+y) &&
                t.inside(rf::dot(s.right,u),rf::dot(s.right,v),s.extent.x+r) &&
                t.inside(rf::cross(s.right,u).y,rf::cross(s.right,v).y,s.extent.z+r)) return true;
        }
    }
    return false;
}

bool FixtureClearance::fits(const WorldArt& world,V3 from,V3 to,float radius,FixtureMount mount,bool vertical) {
    sync(world);
    ++sampled_;
    const bool clear=!overlaps({from,to,radius,vertical,mount});
    if (!clear) ++avoided_;
    return clear;
}

void FixtureClearance::reserve(V3 from,V3 to,float radius,bool vertical,FixtureMount mount) {
    reservations_.push_back({from,to,radius,vertical,mount});
    const auto d=to-from;
    const float length=rf::flatDistance(from,to);
    const auto right=length>.001f?V3{d.z/length,0,-d.x/length}:V3{1,0,0};
    solid((from+to)*.5f,right,{radius,std::abs(d.y)*.5f+(vertical?0.f:radius),length*.5f+radius});
}

void FixtureClearance::finish(WorldArt& world) {
    auto& audit=world.fixtureAudit;
    audit.sampled=sampled_;
    audit.avoided=avoided_;
    for (const auto& p:reservations_) {
        ++audit.checked;
        // Repeat exactly the approved mount. A suspended signal head is a
        // vertical probe too, but its lower edge is never a mounting deck.
        if (overlaps(p,true)) {
            ++audit.conflicts;
            std::fprintf(stderr,"Fixture clearance conflict #%u (%.3f %.3f %.3f) to (%.3f %.3f %.3f), radius %.3f\n",
                audit.checked,p.from.x,p.from.y,p.from.z,p.to.x,p.to.y,p.to.z,p.radius);
        }
    }
    *this={};
}


Art::Art(gfx::Renderer& g,Color highlight) : renderer_(g),accent(highlight) {
    material(White,{.79f,.83f,.77f,1},.68f,false);
    material(RoadPaint,{.90f,.90f,.85f,1},.72f,false);
    finish[RoadPaint].depthBias=2.f;
    material(Vermilion,{.58f,.065f,.036f,1},.61f,false);
    material(Accent,highlight,.56f,false);
    material(Charcoal,{.075f,.090f,.106f,1},.62f);
    material(Steel,{.29f,.33f,.34f,1},.53f);
    finish[Steel].metallic=.47f;
    material(Cement,{.34f,.374f,.39f,1},.77f);
    material(Glass,{.092f,.156f,.188f,1},.155f);
    finish[Glass].clearcoat=.47f;
    finish[Glass].clearcoatRoughness=.113f;
    finish[Glass].castShadow=false;
    material(DisplayGlass,{.25f,.36f,.41f,.23f},.114f,false);
    finish[DisplayGlass].alphaMode=gfx::AlphaMode::Blend;
    finish[DisplayGlass].doubleSided=true;
    finish[DisplayGlass].clearcoat=.61f;
    finish[DisplayGlass].glassIOR=1.51f;
    finish[DisplayGlass].glassThickness=.012f;
    finish[DisplayGlass].glassReflectance=.086f;
    material(ArchitecturalGlass,{.12f,.20f,.25f,.15f},.113f,false);
    auto& pane=finish[ArchitecturalGlass];
    pane.alphaMode=gfx::AlphaMode::Blend;
    pane.clearcoat=.92f;
    pane.clearcoatRoughness=.092f;
    pane.glassIOR=1.51f;
    pane.glassThickness=0.f;
    pane.glassReflectance=.084f;
    pane.receiveShadow=false;
    auto& curtain=finish[CurtainGlass];
    curtain=pane;
    curtain.albedo={.26f,.39f,.46f,.185f};
    curtain.roughness=.095f;
    curtain.glassReflectance=.243f;
    material(InteriorPlaster,{.48f,.455f,.415f,1},.93f,false);
    material(InteriorWarm,{.58f,.52f,.42f,1},.87f,false);
    finish[InteriorWarm].emissive={.39f,.245f,.118f,1};
    material(InteriorCool,{.50f,.57f,.61f,1},.79f,false);
    finish[InteriorCool].emissive={.23f,.34f,.44f,1};
    material(Glow,{.82f,.91f,.86f,1},.23f,false);
    finish[Glow].emissive={1.85f,1.78f,1.84f,1};
    material(FuelDiffuser,{.80f,.88f,.87f,1},.38f,false);
    finish[FuelDiffuser].emissive={2.34f,2.25f,2.03f,1};
    material(Foliage,{.29f,.42f,.17f,1},.97f);
    material(Stone,{.59f,.42f,.28f,1},.86f);
    material(Roof,{.25f,.29f,.31f,1},.64f,false);
    finish[Stone].surface=gfx::SurfaceKind::Rock;
    finish[Stone].textureScale=2.3f;
    finish[Cement].surface=gfx::SurfaceKind::Concrete;
    finish[Cement].textureScale=.73f;
    material(Paving,{.37f,.39f,.39f,1},.87f,false);
    finish[Paving].surface=gfx::SurfaceKind::Concrete;
    finish[Paving].textureScale=2.2f;
    material(Tar,{.073f,.077f,.079f,1},.81f,false);
    finish[Tar].depthBias=1.f;
    material(StandingWater,{.078f,.090f,.101f,1},.14f,false);
    finish[StandingWater].wetness=.93f;
    finish[StandingWater].clearcoat=.79f;
    finish[StandingWater].clearcoatRoughness=.08f;
    finish[StandingWater].temporalReactive=true;
    material(HarborWater,{.042f,.111f,.133f,1},.17f,false);
    finish[HarborWater].wetness=.88f;
    finish[HarborWater].clearcoat=.64f;
    finish[HarborWater].clearcoatRoughness=.115f;
    finish[HarborWater].temporalReactive=true;
    material(Fence,{.28f,.32f,.33f,1},.51f,false);
    finish[Fence].metallic=.34f;
    finish[Fence].doubleSided=true;
    material(WeatheredMetal,{.33f,.34f,.33f,1},.69f);
    finish[WeatheredMetal].surface=gfx::SurfaceKind::BareMetal;
    finish[WeatheredMetal].metallic=.27f;
    finish[WeatheredMetal].textureScale=2.1f;
    material(BridgeSteel,{.184f,.337f,.373f,1},.42f);
    finish[BridgeSteel].surface=gfx::SurfaceKind::BareMetal;
    finish[BridgeSteel].textureScale=1.30f;
    finish[BridgeSteel].metallic=.43f;
    finish[BridgeSteel].clearcoat=.24f;
    finish[BridgeSteel].clearcoatRoughness=.31f;
    material(GuideBoard,{.028f,.249f,.116f,1},.49f);
    material(SignWhite,{.92f,.943f,.900f,1},.55f,false);
    material(BacklitSign,{.86f,.91f,.93f,1},.52f,false);
    finish[BacklitSign].emissive={2.40f,2.29f,2.05f,1};
    material(SignLightTrim,{.66f,.78f,.84f,1},.43f,false);
    finish[SignLightTrim].emissive={.84f,1.31f,1.60f,1};
    material(SignBlack,{.019f,.021f,.020f,1},.65f,false);
    material(SignYellow,{.95f,.67f,.085f,1},.58f,false);
    material(RouteBlue,{.042f,.142f,.29f,1},.51f,false);
    material(TouristBrown,{.20f,.086f,.041f,1},.57f,false);
    finish[SignWhite].emissive={.025f,.025f,.022f,1};
    material(Brick,{.32f,.163f,.099f,1},.91f);
    material(Rubber,{.044f,.054f,.062f,1},.89f);
    finish[Rubber].surface=gfx::SurfaceKind::Rubber;
    finish[Rubber].textureScale=2.2f;
    material(FoliageDark,{.19f,.29f,.117f,1},.96f);
    finish[FoliageDark].doubleSided=true;
    material(WarmWindow,{.40f,.34f,.25f,1},.37f,false);
    finish[WarmWindow].emissive={.64f,.44f,.26f,1};
    material(CoolWindow,{.33f,.43f,.51f,1},.34f,false);
    finish[CoolWindow].emissive={.25f,.36f,.51f,1};
    material(AmberLamp,{.91f,.65f,.38f,1},.25f,false);
    finish[AmberLamp].emissive={2.05f,1.26f,.53f,1};
    material(BlueLamp,{.49f,.65f,.89f,1},.25f,false);
    finish[BlueLamp].emissive={.71f,1.33f,1.86f,1};
    material(MagentaLamp,{.84f,.40f,.62f,1},.26f,false);
    finish[MagentaLamp].emissive={2.11f,.42f,1.20f,1};
    material(WarmDiffuser,{.88f,.76f,.56f,1},.40f,false);
    finish[WarmDiffuser].emissive={2.04f,1.38f,.72f,1};
    material(NeutralDiffuser,{.84f,.85f,.81f,1},.39f,false);
    finish[NeutralDiffuser].emissive={1.94f,1.77f,1.48f,1};
    material(TunnelLed,{.98f,.90f,.77f,1.f},.30f,false);
    finish[TunnelLed].emissive=colored(tunnelTint(),2.32f);
    material(CoolDiffuser,{.75f,.84f,.91f,1},.37f,false);
    finish[CoolDiffuser].emissive={1.70f,1.81f,1.99f,1};
    // Coloured tube emission is distinct from the daytime ceramic cover and
    // regular street lamps, which are switched on by a different controller.
    constexpr Color glass[]{ {.27f,.94f,.87f,1},{.98f,.27f,.48f,1},{.28f,.56f,1.f,1},{1.f,.67f,.23f,1} };
    constexpr Color source[]{ {.088f,4.35f,3.54f,1},{5.45f,.13f,.87f,1},{.36f,1.30f,5.75f,1},{5.1f,2.01f,.14f,1} };
    for (unsigned i=0;i<4;++i) {
        const auto tube=neon(i);
        material(tube,glass[i],.24f,false);
        finish[tube].emissive=source[i];
        finish[tube].clearcoat=.24f;
        finish[tube].clearcoatRoughness=.19f;
        finish[tube].probeReflectionsOnly=true;
    }
    material(PortEnamel,{.94f,.946f,.967f,1},1.f);
    material(CanopyFabric,{.89f,.92f,.96f,1},1.f);
    material(TowerBand,{.58f,.665f,.71f,1},.33f,false);
    finish[TowerBand].metallic=.61f;
    material(AnodizedTrim,{.60f,.64f,.67f,1},.252f,false);
    finish[AnodizedTrim].metallic=.82f;
    finish[AnodizedTrim].clearcoat=.26f;
    finish[AnodizedTrim].clearcoatRoughness=.28f;
    material(SignHousing,{.106f,.124f,.135f,1},.40f,false);
    finish[SignHousing].metallic=.46f;
    finish[SignHousing].clearcoat=.16f;
    material(Bark,{.45f,.31f,.21f,1},.92f);
    material(Cliff,{.86f,.62f,.44f,1},.94f);
}

void Art::repeatedBevel(Finish s,V3 position,V3 size,Color tint,float yaw,SceneryLayer layer) {
    if (!repeatedBevels.value) {
        const auto indexed=gfx::indexTriangleSoup(bevel);
        repeatedBevels=uploadToRenderer([&](auto& device) {
            return device.createIndexedMesh(indexed.vertices,indexed.indices);
        });
    }
    auto material=finish[s];
    material.albedo={material.albedo.r*tint.r,material.albedo.g*tint.g,
        material.albedo.b*tint.b,material.albedo.a*tint.a};
    const auto half=size*.5f;
    const float cosine=std::abs(std::cos(yaw)),sine=std::abs(std::sin(yaw));
    const V3 extent{half.x*cosine+half.z*sine,half.y,half.x*sine+half.z*cosine};
    const bool fixture=material.emissive.r>0.f || material.emissive.g>0.f || material.emissive.b>0.f;
    if (layer==SceneryLayer::CloseDetail) material.castShadow=material.castLocalShadow=false;
    const float detailRange=layer==SceneryLayer::CloseDetail?84.f:0.f;
    art.batches.push_back({repeatedBevels,material,position,extent,{},detailRange,layer,
        ReflectiveSurface::None,0.f,fixture,false,objectBasis(position,yaw)*rf::compose({}, {}, size)});
}

unsigned Art::roadsideProp(V3 position,V3 size,float yaw,RoadsideKind kind,bool barrierMounted) {
    const unsigned appearance=unsigned(art.roadsideSigns.size());
    auto lod=RoadsideLod::None;
    constexpr float armHeight=.441f,armWidth=.94f,armDepth=.25f,armThickness=.035f;
    const auto mastWidth=std::clamp(size.y*.72f,2.1f,5.1f);
    if (kind==RoadsideKind::StreetLight && size.y>=2.8f) {
        // The distant proxy reaches both ways even on a single-arm lamp.
        // Keep the checked full mesh at sites where this wider arm intrudes.
        const auto center=position+V3{0,armHeight*size.y,0};
        const auto reach=rf::rotate({.5f*armWidth*mastWidth,0,0},yaw);
        if (fixtures.proxyFits(center-reach,center+reach,.5f*std::hypot(armDepth,armThickness*size.y)))
            lod=RoadsideLod::Mast;
    }
    if (kind==RoadsideKind::Bench) lod=RoadsideLod::Bench;
    if (kind==RoadsideKind::TrashBin) lod=RoadsideLod::Bin;
    art.roadsideSigns.push_back({.position=position,.yaw=yaw,.lod=lod});
    art.obstacles.push_back({position,size*.5f,yaw,appearance,kind,0.f,barrierMounted});
    if (lod==RoadsideLod::None) return appearance;

    auto& proxy=roadsideProxies[unsigned(lod)];
    if (!proxy.value) {
        // Pack the distant silhouette and its colors into one shared mesh.
        MeshBuilder silhouette;
        switch (lod) {
        case RoadsideLod::Mast:
            silhouette.box(box,{0,-.020f,0},{.036f,.96f,.15f},{.83f,.87f,.88f,1});
            silhouette.box(box,{0,armHeight,0},{armWidth,armThickness,armDepth},{.74f,.79f,.82f,1});
            break;
        case RoadsideLod::Bench:
            for (float end:{-.365f,.365f})
                silhouette.box(box,{end,-.254f,.01f},{.065f,.49f,.65f},{.14f,.155f,.148f,1});
            silhouette.box(box,{0,0,-.09f},{.98f,.062f,.64f},{.39f,.258f,.145f,1});
            silhouette.box(box,{0,.290f,.33f},{.98f,.405f,.116f},{.36f,.223f,.12f,1});
            break;
        case RoadsideLod::Bin:
            silhouette.box(box,{0,-.041f,0},{.86f,.91f,.86f},{.23f,.30f,.267f,1});
            silhouette.box(box,{0,.434f,0},{.98f,.130f,.98f},{.17f,.21f,.191f,1});
            break;
        default: break;
        }
        const auto indexed=gfx::indexTriangleSoup(silhouette.vertices);
        proxy=uploadToRenderer([&](auto& renderer) {
            return renderer.createIndexedMesh(indexed.vertices,indexed.indices);
        });
    }
    gfx::Material material{lod==RoadsideLod::Mast?Color{.35f,.38f,.41f,1}:Color{1,1,1,1}};
    material.roughness=.91f;
    material.castShadow=material.castLocalShadow=lod!=RoadsideLod::Mast;
    material.receiveShadow=lod!=RoadsideLod::Mast;
    const V3 scale=lod==RoadsideLod::Mast?V3{mastWidth,size.y,1.f}:size;
    const float span=std::hypot(scale.x,scale.z)*.51f;
    art.batches.push_back({proxy,material,position,{span,scale.y*.51f,span}});
    auto& batch=art.batches.back();
    batch.model=objectBasis(position,yaw)*rf::compose({}, {},scale);
    batch.roadsideSign=appearance;
    batch.roadsideProxy=true;
    return appearance;
}

void Art::registerRoadsideSign() {
    // The sign helpers have already created the collision proxy.
    const auto post=art.obstacles.back();
    art.obstacles.pop_back();
    flushRoadside(roadsideProp(post.position,post.halfExtent*2.f,post.yaw,RoadsideKind::Sign));
}

void Art::roadsideLight(gfx::Light light,unsigned appearance,bool streetLamp) {
    const unsigned index=unsigned(art.lights.size());
    art.roadsideLightOwners.resize(index+1u,~0u);
    art.roadsideLightOwners[index]=appearance;
    if (streetLamp) {
        art.streetLights.push_back(index);
        light.stableDirectLighting=true;
    }
    art.lights.push_back(light);
}

void addTrackSpotlight(Art& a,gfx::Light lamp) {
    // stripLight has already converted the original flux to peak candela.
    // Widening first would spread that flux and lower the on-axis intensity.
    lamp.intensity*=1.5f;
    lamp.innerCone*=1.5f;
    lamp.outerCone*=1.5f;
    lamp.castShadow=false; // Wide, unshadowed strips can span more than a hemisphere.
    lamp.shadowId=trackLampBase+a.art.lights.size();
    a.roadsideLight(lamp,~0u,true);
}

unsigned Art::buildingTile(V3 position) {
    constexpr float tileSize=96.f;
    const auto key=std::pair{int(std::floor(position.x/tileSize)),int(std::floor(position.z/tileSize))};
    const auto [it,inserted]=buildingTiles_.try_emplace(key,unsigned(art.buildingLods.size()));
    if (inserted) {
        art.buildingLods.emplace_back();
        buildingSilhouettes_.emplace_back();
    }
    return it->second;
}

namespace {
// Mesh IDs are returned synchronously. Group small, independent clusters
// before handing them to the render thread, retaining the exact upload order.
// Bounds, indexing, large allocations and oversized batches stay on the
// existing worker path. No queued references outlive the dispatch.
class ClusterUploads {
    struct Entry {
        Art::ClusterMesh mesh;
        V3 low,high;
        gfx::IndexedTriangles indexed;
    };
    Art& art_;
    std::array<Entry,16> entries_;
    std::size_t count_{},vertices_{};
    static constexpr std::size_t maxVertices=12288; // 576 KiB of input
public:
    explicit ClusterUploads(Art& art) : art_(art) {}

    void flush() {
        if (!count_) return;
        art_.publishMeshes(count_,[&] {
            for (std::size_t n=0;n<count_;++n) {
                auto& entry=entries_[n];
                auto& m=entry.mesh;
                art_.upload(m.vertices,m.finish,m.layer,entry.low,entry.high,false,m.buildingLod,&entry.indexed);
            }
        });
        count_=vertices_=0;
    }

    void add(Art::ClusterMesh mesh) {
        const auto size=mesh.vertices.size();
        if (size+vertices_>maxVertices || count_==entries_.size()) flush();
        const auto [low,high]=Art::limits(mesh.vertices);
        if (!art_.renderDispatch || size>maxVertices) {
            art_.upload(mesh.vertices,mesh.finish,mesh.layer,low,high,false,mesh.buildingLod);
            return;
        }
        auto indexed=art_.clusterBatches && size>=96u?gfx::indexTriangleSoup(mesh.vertices):gfx::IndexedTriangles{};
        entries_[count_++]={std::move(mesh),low,high,std::move(indexed)};
        vertices_+=size;
    }
};
}

void Art::flushRoadside(unsigned appearance,SceneryLayer layer) {
    // All parts of one prop carry the same ownership. Reuse the bounded
    // upload path so each small sign or bench needs only one owner handoff.
    const auto first=art.batches.size();
    ClusterUploads uploads(*this);
    for (unsigned i=0;i<bucket.size();++i) {
        auto& vertices=bucket[i].vertices;
        if (vertices.empty()) continue;
        if (renderDispatch) {
            uploads.add({std::exchange(vertices,{}),layer,i,~0u});
        } else {
            const auto [low,high]=limits(vertices);
            upload(vertices,i,layer,low,high);
        }
    }
    uploads.flush();
    for (auto batch=first;batch<art.batches.size();++batch)
        art.batches[batch].roadsideSign=appearance;
}

void Art::finishBuildingLods() {
    for (auto& [key,lighting]:crownLights) {
        auto& trim=lighting.trim;
        if (trim.vertices.empty()) continue;
        const auto [low,high]=limits(trim.vertices);
        upload(trim.vertices,std::get<2>(key),SceneryLayer::Buildings,low,high,false,~0u);
        art.batches.back().roofLighting=unsigned(art.roofLighting.size());
        art.roofLighting.push_back(std::move(lighting.strips));
        auto& strip=art.batches.back().material;
        strip.castShadow=strip.castLocalShadow=false;
        strip.emissive=colored(strip.emissive,1.14f);
    }
    crownLights.clear();
    // Building placement flushes its other clusters in small sweeps. Keep the
    // inexpensive façade panels together until all buildings in a cell are known.
    ClusterUploads uploads(*this);
    while (!facadeClusters_.empty()) {
        if (loadHeartbeat) loadHeartbeat();
        auto entry=facadeClusters_.extract(facadeClusters_.begin());
        uploads.add({std::move(entry.mapped()),SceneryLayer::Buildings,std::get<2>(entry.key()),std::get<3>(entry.key())});
    }
    uploads.flush();
    gfx::Material material;
    material.roughness=.79f;
    material.indirectSpecular=.16f;
    // The resident shell also blocks sunlight while the full building meshes stream in.
    material.castLocalShadow=false;
    if (!buildingSilhouettes_.empty()) {
        // A single immutable pair covers the entire city. It must remain
        // complete when a detailed tile has not reached the GPU yet.
        static_assert(skylineColorEdge==skylineWindowMaskEdge);
        auto mask=makeSkylineWindowMask();
        const auto color=makeSkylineColorMap();
        bakeFacadeBounce(mask,color);
        material.emissiveTexture=uploadToRenderer([&](auto& renderer) {
            return renderer.createTexture(skylineWindowMaskEdge,skylineWindowMaskEdge,mask,false);
        });
        material.albedoTexture=uploadToRenderer([&](auto& renderer) {
            return renderer.createTexture(skylineColorEdge,skylineColorEdge,color,true);
        });
        art.skylineColor=material.albedoTexture;
        art.skylineLight=material.emissiveTexture;
        art.preparedTextures.push_back(art.skylineColor);
        art.preparedTextures.push_back(art.skylineLight);
        material.emissive=skylineWindowRadiance;
    }
    // Skyline meshes stay resident. Index on the worker, then hand the
    // renderer a bounded group of independent surfaces in tile order.
    struct SkylineUpload {
        gfx::IndexedTriangles indexed;
        StaticBatch batch;
    };
    constexpr std::size_t maxMeshes=16u,maxVertices=12288u;
    std::vector<SkylineUpload> pending;
    pending.reserve(maxMeshes);
    std::size_t queuedVertices=0;
    const auto flushSkyline=[&] {
        if (pending.empty()) return;
        if (loadHeartbeat) loadHeartbeat();
        publishMeshes(pending.size(),[&] {
            for (auto& entry:pending) {
                entry.batch.mesh=uploadToRenderer([&](auto& renderer) {
                    return renderer.createIndexedMesh(entry.indexed.vertices,entry.indexed.indices);
                });
                art.batches.push_back(entry.batch);
            }
        });
        pending.clear();
        queuedVertices=0;
    };
    for (unsigned tile=0;tile<buildingSilhouettes_.size();++tile) {
        V3 lo{1.e9f,1.e9f,1.e9f},hi{-1.e9f,-1.e9f,-1.e9f};
        const auto& finishes=buildingSilhouettes_[tile];
        if (finishes.front().vertices.empty() && finishes.back().vertices.empty())
            throw std::logic_error("Missing city building silhouette");
        for (unsigned surface=0;surface<finishes.size();++surface) {
            const auto& vertices=finishes[surface].vertices;
            if (vertices.empty()) continue;
            const auto [low,high]=limits(vertices);
            lo={std::min(lo.x,low.x),std::min(lo.y,low.y),std::min(lo.z,low.z)};
            hi={std::max(hi.x,high.x),std::max(hi.y,high.y),std::max(hi.z,high.z)};
            auto finish=material;
            if (surface==1u) {
                finish.roughness=.285f;
                finish.metallic=.062f;
                finish.clearcoat=.32f;
                finish.clearcoatRoughness=.22f;
                finish.indirectSpecular=.76f;
                finish.probeReflectionsOnly=true;
            }
            if (vertices.size()>maxVertices-queuedVertices) flushSkyline();
            StaticBatch batch{{},finish,(low+high)*.5f,(high-low)*.5f};
            batch.layer=SceneryLayer::Skyline;
            batch.buildingLod=tile;
            batch.windowEmission=true;
            pending.push_back({gfx::indexTriangleSoup(vertices),batch});
            queuedVertices+=vertices.size();
            // Large surfaces retain their original individual dispatch.
            if (!renderDispatch || pending.size()==maxMeshes || queuedVertices>=maxVertices)
                flushSkyline();
        }
        auto& lod=art.buildingLods[tile];
        lod.center=(lo+hi)*.5f;
        lod.halfExtent=(hi-lo)*.5f;
    }
    flushSkyline();
    buildingTiles_.clear();
    buildingSilhouettes_.clear();
}

gfx::Material Art::buildingMaterial(unsigned slot) const {
    auto material=finish[slot];
    // Opaque curtain-wall panels close the shell. Transparent display
    // windows and the optical glass layers retain their transmission.
    if (slot==Glass && material.alphaMode==gfx::AlphaMode::Opaque) material.castShadow=true;
    if (material.albedoTexture.value || material.alphaMode!=gfx::AlphaMode::Opaque || material.glassIOR>0.f ||
        material.emissive.r>0.f || material.emissive.g>0.f || material.emissive.b>0.f) return material;
    const auto& finishMaps=finish[material.metallic>.30f?PressedSteel:LimeRender];
    material.albedoTexture=finishMaps.albedoTexture;
    material.normalTexture=finishMaps.normalTexture;
    material.ormTexture=finishMaps.ormTexture;
    material.normalScale=material.metallic>.30f?.19f:.40f;
    material.projection=finishMaps.projection;
    material.textureScale=finishMaps.textureScale;
    material.detail=finishMaps.detail;
    material.macroVariation=finishMaps.macroVariation;
    return material;
}

void Art::upload(Mesh& vertices,unsigned i,SceneryLayer layer,V3 lo,V3 hi,bool indexTerrain,unsigned buildingLod,
                 gfx::IndexedTriangles* indexedInAdvance) {
    const auto type=i==Tar && layer==SceneryLayer::Main?SceneryLayer::SurfaceDetail:layer;
    const float detailRange=layer==SceneryLayer::Billboard?560.f:layer==SceneryLayer::Advertising?237.f:
        layer==SceneryLayer::PublicSpace?235.f:
        layer==SceneryLayer::VegetationDetail?(i==FineBark || i==FineCanopy?122.f:52.f):
        i==ArchitecturalGlass || i==CurtainGlass || i==SatinGlass || i==SpandrelGlass?179.f:
        i==Fence?84.f:i==StreetInlay?58.f:i==RoadRepair?78.f:type==SceneryLayer::SurfaceDetail?118.f:
        i==StandingWater?153.f:layer==SceneryLayer::ArchitectureDetail?145.f:0.f;
    const auto reflection=i==StandingWater?ReflectiveSurface::Pools:i==HarborWater?ReflectiveSurface::Waterway:
        roadFinish(i)?ReflectiveSurface::Asphalt:pavingFinish(i)?ReflectiveSurface::StreetFilm:ReflectiveSurface::None;
    const unsigned materialFinish=i==MotorwayPaint?unsigned(RoadPaint):i;
    auto m=layer==SceneryLayer::Buildings || layer==SceneryLayer::ArchitectureDetail || buildingLod!=~0u?
        buildingMaterial(materialFinish):finish[materialFinish];
    const auto ink=letterSource(i);
    if (type==SceneryLayer::SurfaceDetail && (ink==CastIron || ink==Charcoal)) {
        m.castShadow=false;
        m.depthBias=ink==CastIron?2.f:3.f;
    }
    if (type==SceneryLayer::CloseDetail || type==SceneryLayer::PublicSpace) m.castShadow=false;
    const bool fixture=i!=TunnelLed && (m.emissive.r>0.f || m.emissive.g>0.f || m.emissive.b>0.f);
    const float fromStart=std::hypot(std::max({lo.x-startingDistrict.x,0.f,startingDistrict.x-hi.x}),
        std::max({lo.z-startingDistrict.z,0.f,startingDistrict.z-hi.z}));
    const bool structural=type==SceneryLayer::Ridge || type==SceneryLayer::Main || type==SceneryLayer::Buildings ||
        type==SceneryLayer::Infrastructure;
    // Only tiled buildings have a complete, permanently resident silhouette.
    // Terrain stages its fine mesh separately, after installing the base surface.
    // An ordinary Main batch has no second mesh to draw while it is queued.
    const bool hasFallback=type==SceneryLayer::Buildings && buildingLod!=~0u;
    const bool distantStructure=deferred && structural && hasFallback && !indexTerrain &&
        i!=CityAsphalt && fromStart>235.f;
    // Keep navigation-critical pavement paint resident with the road surface.
    const bool stream=(clusterBatches || i==RoadRepair || i==StreetInlay) && (distantStructure || !structural) &&
        materialFinish!=RoadPaint && i!=StandingWater && i!=HarborWater;
    if (stream && vertices.size()>stagedVertices) {
        for (std::size_t offset=0;offset<vertices.size();offset+=stagedVertices) {
            const auto first=vertices.begin()+offset;
            Mesh slice(first,first+std::min(stagedVertices,vertices.size()-offset));
            const auto [a,b]=limits(slice);
            upload(slice,i,layer,a,b,false,buildingLod);
        }
        vertices.clear();
        return;
    }
    const auto handle=[&] {
        if ((clusterBatches || indexTerrain) && vertices.size()>=96) {
            auto indexed=indexedInAdvance?std::move(*indexedInAdvance):gfx::indexTriangleSoup(vertices);
            const auto indexedBytes=indexed.vertices.size()*sizeof(gfx::Vertex)+indexed.indices.size()*sizeof(unsigned);
            if (indexedBytes<vertices.size()*sizeof(gfx::Vertex)*.90f) {
                return uploadToRenderer([&](auto& device) {
                    return stream?device.stageIndexedMesh(std::move(indexed.vertices),std::move(indexed.indices)):
                        device.createIndexedMesh(indexed.vertices,indexed.indices);
                });
            }
        }
        return uploadToRenderer([&](auto& device) {
            return stream?device.stageMesh(std::move(vertices)):device.createMesh(vertices);
        });
    }();
    if (i==StandingWater || i==HarborWater) {
        m.waterMotion=i==HarborWater?gfx::WaterMotion::Swell:gfx::WaterMotion::Ripple;
        ++art.waterBatches;
        hi.y+=.20f;
        lo.y-=.20f;
    }
    art.batches.push_back({handle,m,(lo+hi)*.5f,(hi-lo)*.5f,{},detailRange,type,reflection,0.f,fixture,stream});
    art.batches.back().buildingLod=buildingLod;
    art.batches.back().lampDiffuser=ink==WarmDiffuser || ink==NeutralDiffuser || ink==CoolDiffuser;
    art.batches.back().ledDisplay=neonInk(ink) || (i>=ShopLed && i<=AdLedQuay) ||
        (i>=BillboardLed && i<=BillboardLedQuay) || i==FuelDiffuser || ink==BacklitSign || i==SignLightTrim ||
        (i>=WorkshopBoard && i<=WorkshopMarquee);
    art.batches.back().facadeAtlas=facadeAtlas(i);
    art.batches.back().motorwayPaint=i==MotorwayPaint;
    art.batches.back().roadMarking=materialFinish==RoadPaint;
    // The simple pane finishes also appear on street furniture. Only panes in
    // the building layer and the dedicated facade or room finishes fade.
    art.batches.back().windowEmission=windowLightFinish(i,type==SceneryLayer::Buildings);
    if (stream && type==SceneryLayer::Buildings && buildingLod!=~0u)
        art.buildingLods[buildingLod].streamedMeshes.push_back(handle);
    vertices.clear();
}

std::pair<V3,V3> Art::limits(const Mesh& vertices) {
    V3 lo=vertices.front().p,hi=lo;
    for (const auto& vert:vertices) {
        const V3 p=vert.p;
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    return {lo,hi};
}

void Art::flush(SceneryLayer layer,bool terrainTile,unsigned buildingLod) {
    if (loadHeartbeat) loadHeartbeat();
    for (unsigned i=0;i<bucket.size();++i) {
        auto& v=bucket[i].vertices;
        if (v.empty())
            continue;
        const bool roadPaint=(i==MotorwayPaint || i==RoadPaint) && layer==SceneryLayer::Main;
        // Merge static curbs, grates and paving across the short-lived work
        // batches of neighbouring junctions. Keep every material and triangle.
        // Terrain tiles, moving props (flushRoadside), detail decals and
        // building LODs must retain independent residency and ownership.
        const bool paving=clusterStaticPaving && layer==SceneryLayer::Main && !terrainTile &&
            buildingLod==~0u && pavingFinish(i) && i!=StreetInlay;
        if (clusterBatches && (roadPaint || paving || layer==SceneryLayer::Infrastructure)) {
            const float cell=paving?192.f:i==MotorwayPaint?160.f:224.f;
            for (std::size_t n=0;n<v.size();n+=3u) {
                const auto center=(v[n].p+v[n+1u].p+v[n+2u].p)/3.f;
                auto& section=roadClusters_[{int(std::floor(center.x/cell)),int(std::floor(center.z/cell)),layer,i}];
                section.insert(section.end(),v.begin()+n,v.begin()+n+3u);
            }
            v.clear();
            continue;
        }
        const auto [lo,hi]=limits(v);
        const auto center=(lo+hi)*.5f,span=hi-lo;
        const auto group=i>=FineBark && i<=FlowerPetals?SceneryLayer::VegetationDetail:layer;
        if (clusterBatches && group==SceneryLayer::Buildings && buildingLod!=~0u &&
            facadeAtlas(i) && span.x<=75.f && span.z<=75.f && v.size()<=36500u) {
            auto& panels=facadeClusters_[{int(std::floor(center.x/53.f)),int(std::floor(center.z/53.f)),i,buildingLod}];
            if (panels.size()+v.size()>stagedVertices) {
                const auto [low,high]=limits(panels);
                upload(panels,i,group,low,high,false,buildingLod);
            }
            panels.insert(panels.end(),v.begin(),v.end());
            v.clear();
            continue;
        }
        if (terrainTile || !clusterBatches || span.x>75.f || span.z>75.f || v.size()>36500) {
            upload(v,i,group,lo,hi,terrainTile,buildingLod);
            continue;
        }
        auto& batch=clusters[{int(std::floor(center.x/53.f)),int(std::floor(center.z/53.f)),group,i,buildingLod,0u}];
        batch.insert(batch.end(),v.begin(),v.end());
        v.clear();
    }
}

Art::ClusterMesh Art::takeClusterBatch() {
    if (loadHeartbeat) loadHeartbeat();
    auto batch=clusters.extract(clusters.begin());
    const auto& key=batch.key();
    return {std::move(batch.mapped()),std::get<2>(key),std::get<3>(key),std::get<4>(key)};
}

void Art::finishClusterBatch() {
    auto batch=takeClusterBatch();
    const auto [lo,hi]=limits(batch.vertices);
    upload(batch.vertices,batch.finish,batch.layer,lo,hi,false,batch.buildingLod);
}

void Art::finishClusters() {
    finishPalms();
    ClusterUploads uploads(*this);
    while (!clusters.empty()) {
        auto key=clusters.begin()->first;
        auto batch=takeClusterBatch();
        const auto layer=batch.layer;
        const bool detail=layer==SceneryLayer::ArchitectureDetail || layer==SceneryLayer::CloseDetail ||
            layer==SceneryLayer::VegetationDetail || layer==SceneryLayer::SurfaceDetail || layer==SceneryLayer::Clutter;
        // During the initial build, park only cheap bounded, non-emissive
        // detail. Leave facades, silhouettes, lighting and roads on their
        // original path. Cap retained CPU storage across the whole city.
        const auto bytes=batch.vertices.capacity()*sizeof(gfx::Vertex);
        constexpr std::size_t maxHeld=64u<<20;
        if (deferred && clusterStaticPaving && detail && bytes<=maxHeld-deferredDetailBytes &&
            batch.vertices.size()<=12288u && batch.finish!=RoadPaint && batch.finish!=MotorwayPaint &&
            batch.finish!=StandingWater && batch.finish!=HarborWater) {
            const auto glow=finish[batch.finish].emissive;
            const V3 center{(float(std::get<0>(key))+.5f)*53.f,0,(float(std::get<1>(key))+.5f)*53.f};
            // Each cluster contains footprints up to 75 m across. Keep the
            // startup neighbourhood and a generous look-ahead margin ready.
            if (glow.r<=0.f && glow.g<=0.f && glow.b<=0.f &&
                CityVisuals::distanceSquared(CityVisuals::cellAt(center),startingDistrict)>375.f*375.f) {
                std::get<5>(key)=++deferredSerial;
                deferredDetailBytes+=bytes;
                deferred->add(center,[this,key,vertices=std::move(batch.vertices),bytes]() mutable {
                    // The live queue performs the original bounded worker
                    // indexing and render-thread staging, including on travel.
                    clusters.emplace(key,std::move(vertices));
                    deferredDetailBytes-=bytes;
                });
                continue;
            }
        }
        uploads.add(std::move(batch));
    }
    uploads.flush();
}

void Art::finishRoadMeshes() {
    ClusterUploads uploads(*this);
    while (!roadClusters_.empty()) {
        if (loadHeartbeat) loadHeartbeat();
        auto entry=roadClusters_.extract(roadClusters_.begin());
        uploads.add({std::move(entry.mapped()),std::get<2>(entry.key()),std::get<3>(entry.key()),~0u});
    }
    uploads.flush();
}

void Art::indexStreetWalks() {
    const auto add=[&](const MapStreetAccess& walk) {
        for (int x=walkCell(std::min(walk.door.x,walk.sidewalk.x));x<=walkCell(std::max(walk.door.x,walk.sidewalk.x));++x) {
            for (int z=walkCell(std::min(walk.door.z,walk.sidewalk.z));z<=walkCell(std::max(walk.door.z,walk.sidewalk.z));++z)
                streetWalks[{x,z}].push_back(walk);
        }
    };
    for (const auto& building:art.mapBuildings)
        if (building.streetAccess) add(*building.streetAccess);
    for (const auto& recreation:art.mapRecreation) add(recreation.streetAccess);
}

bool Art::clearOfStreetWalks(V3 point,float radius) const {
    const float reach=radius+.76f;
    const V3 query{point.x,0.f,point.z};
    for (int x=walkCell(point.x-reach);x<=walkCell(point.x+reach);++x) {
        for (int z=walkCell(point.z-reach);z<=walkCell(point.z+reach);++z) {
            const auto cell=streetWalks.find({x,z});
            if (cell==streetWalks.end()) continue;
            for (const auto& walk:cell->second) {
                const V3 door{walk.door.x,0,walk.door.z};
                const V3 direction{walk.sidewalk.x-door.x,0,walk.sidewalk.z-door.z};
                const auto fraction=rf::clamp(rf::dot(query-door,direction)/std::max(.001f,rf::dot(direction,direction)));
                const auto delta=query-door-direction*fraction;
                if (rf::dot(delta,delta)<reach*reach) return false;
            }
        }
    }
    return true;
}

District districtAt(const CityLayout& city,V3 p) {
    if (city.landUse(p)==LandUse::Orchard) return District::Orchard;
    if (p.x>325.f) return District::Eastbank;
    if (p.x>-335.f) return District::Civic;
    if (p.z<7.f || city.waterDistance(p.x,p.z)<58.f) return District::Foundry;
    return District::Westbank;
}

float pattern(float x,float y,int frequency,uint32_t seed) {
    return tileNoise(x,y,frequency,frequency,seed);
}

gfx::Light stripLight(V3 center,V3 direction,V3 halfSpan,float thickness,float lumens,float range,
                      float inner,float outer,Color color) {
    auto light=gfx::spotLightLumens(center,direction,lumens,range,inner,outer,color);
    light.sourceSpan=halfSpan;
    light.sourceCrossSpan=rf::normalized(rf::cross(direction,halfSpan))*thickness;
    light.sourceRadiusMetres=thickness;
    return light;
}

gfx::Environment lighting() {
    gfx::Environment env;
    env.sunDirection={-.48f,.56f,-.65f};
    env.sunColor={1.f,.91f,.77f,1};
    env.skyColor={.33f,.48f,.63f,1};
    env.groundColor={.19f,.20f,.17f,1};
    env.sunIntensity=2.4f;
    env.ambientIntensity=.73f;
    env.fogDensity=.21f;
    env.shadowDistance=93.f;
    return env;
}

} // namespace relay::scenery
