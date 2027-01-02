#include "city/salvage_sites.hpp"
#include "city/stadium.hpp"
#include "city/port.hpp"
#include "northstar.hpp"
#include "terrain.hpp"
#include "terrain_cache.hpp"
#include "city_queue.hpp"
#include "road_surface.hpp"
#include "city/forecourt.hpp"
#include "city/southern_ridge.hpp"
#include "roads.hpp"

#include <algorithm>
#include <bit>
#include <cstdio>
#include <functional>
#include <future>
#include <system_error>
#include <type_traits>
#include <limits>
#include <memory>
#include <frontier/jobs.hpp>

namespace relay::scenery {

void uploadTerrainSurface(Art& art,TerrainSurface& surface) {
    const bool repair=surface.finish==RoadRepair || surface.finish==StreetInlay;
    // Let the whole mountain carry the lettering at long range. Include the
    // cut road surfaces so there are no holes in the silhouette, but never
    // extend the reach of repair decals or request the fine terrain early.
    const bool ridge=surface.high.y>12.f && southern::inHills(surface.low.x,surface.low.z);
    const auto layer=repair?SceneryLayer::SurfaceDetail:ridge?SceneryLayer::Ridge:SceneryLayer::Main;
    art.upload(surface.vertices,surface.finish,layer,
        surface.low,surface.high,surface.finish!=RoadRepair,~0u,&surface.indexed);
    // Publish only here on the scene thread. A queued or coarse tile has no
    // visible casting, and a background meshing job must never edit WorldArt.
    if (!surface.manholeVents.empty()) {
        auto& vents=art.art.manholeVents;
        vents.insert(vents.end(),surface.manholeVents.begin(),surface.manholeVents.end());
        surface.manholeVents.clear();
    }
    if (surface.fineVertices.empty()) return;

    auto& batch=art.art.batches.back();
    batch.coarse=batch.mesh;
    const auto indexedBytes=surface.fineIndexed.vertices.size()*sizeof(gfx::Vertex)+
        surface.fineIndexed.indices.size()*sizeof(unsigned);
    batch.mesh=art.uploadToRenderer([&](auto& renderer) {
        return indexedBytes<surface.fineVertices.size()*sizeof(gfx::Vertex)?
            renderer.stageIndexedMesh(std::move(surface.fineIndexed.vertices),std::move(surface.fineIndexed.indices)):
            renderer.stageMesh(std::move(surface.fineVertices));
    });
    batch.streamed=true;
}

// Beyond the collision bounds, continue the southeast skyline instead of
// ending the range in the straight line of the terrain skirt. Each patch
// has its own bounds and one resident mesh, without roads or fine LODs.
static void distantRange(Art& art,const CityLayout& city,float x0,float z0) {
    constexpr int n=18;
    constexpr float pitch=24.f;
    const auto height=[&](float x,float z) {
        const float into=std::max(x0-x,z0-z);
        const float start=city.elevation(std::max(x,x0),std::max(z,z0));
        // Tuck the inner edge under the skirt for both terrain resolutions.
        if (into<=0.f) return start+std::min(0.f,into*.77f)-1.4f;
        const float u=.0001f*x,v=.0001f*z;
        const float fold=pattern(u,v,10,7093);
        const float crest=1.f-std::abs(2.f*pattern(u+.031f*fold,v-.016f*fold,17,3583)-1.f);
        const float spur=1.f-std::abs(2.f*pattern(u-.014f*fold,v,43,4157)-1.f);
        const float scree=pattern(u,v,121,5189)-.5f;
        const float extent=smooth((2750.f-std::max(x-x0,z-z0))/2010.f);
        const float foothills=216.f+223.f*fold+164.f*crest+80.f*spur+43.f*scree;
        const float highlands=315.f+295.f*fold+275.f*crest+133.f*spur+67.f*scree;
        const float y=rf::mix(foothills,highlands,smooth((into-420.f)/800.f));
        const float apron=smooth((1800.f-into)/288.f);
        return rf::mix(start-1.4f,y*extent*apron,smooth(into/340.f));
    };
    for (int j=-4;j<7;++j) for (int i=-4;i<7;++i) {
        if (i>=0 && j>=0) continue;
        std::array<std::array<gfx::Vertex,n+1>,n+1> points;
        MeshBuilder rock;
        for (int b=0;b<=n;++b) for (int a=0;a<=n;++a) {
            const float x=x0+pitch*float(i*n+a+1),z=z0+pitch*float(j*n+b+1);
            const float y=height(x,z);
            const auto normal=rf::normalized(V3{height(x-14.f,z)-height(x+14.f,z),28.f,
                height(x,z-14.f)-height(x,z+14.f)});
            const float granite=smooth((y-280.f)/470.f+.86f*(1.f-normal.y));
            const auto c=rf::mix(V3{.18f,.225f,.162f},V3{.69f,.67f,.65f},granite);
            points[b][a]={{x,y,z},normal,{c.x,c.y,c.z,1.f},x*.045f,(z-y)*.045f};
            if (a && b)
                rock.smoothQuad(points[b-1][a-1],points[b][a-1],points[b][a],points[b-1][a]);
        }
        const auto [low,high]=Art::limits(rock.vertices);
        art.upload(rock.vertices,MeadowSoil,SceneryLayer::Ridge,low,high,true);
    }
}

void terrain(Art& art,const CityLayout& city) {
    constexpr int cells=6,finest=6;
    constexpr float tileMetres=108.f;
    constexpr float skirt=174.f;
    const auto& bounds=city.bounds();
    const float x0=bounds.lo.x-skirt,z0=bounds.lo.z-skirt;
    distantRange(art,city,x0,z0);
    const int tilesX=int(std::ceil((bounds.hi.x+skirt-x0)/tileMetres));
    const int tilesZ=int(std::ceil((bounds.hi.z+skirt-z0)/tileMetres));
    const int nx=tilesX*cells,nz=tilesZ*cells;
    const float dx=(bounds.hi.x+skirt-x0)/float(nx),dz=(bounds.hi.z+skirt-z0)/float(nz);
    auto& paving=art.pavingGrid;
    paving={x0,z0,dx/finest,dz/finest,nx*finest+1,nz*finest+1,{}};
    paving.heights.assign(std::size_t(paving.width)*paving.height,std::numeric_limits<float>::quiet_NaN());
    const auto index=[nx](int x,int z) { return std::size_t(z)*nx+x; };
    const auto center=[x0,z0,dx,dz](int x,int z) {
        return V3{x0+(float(x)+.5f)*dx,0,z0+(float(z)+.5f)*dz};
    };
    const float diagonal=std::hypot(dx,dz)*.5f;
    struct Sample {
        V3 p,normal;
        float road,verge,kerb;
        float polished{},rural{},bridgeEdge{};
        const CityStreet* bridge{};
        float shelter{},forecourt{},surfaceAge{},course{50.f};
    };
    struct CachedSample { Sample point; bool ready{}; };
    constexpr int sideSamples=cells*finest+1;
    struct TileSamples {
        std::vector<unsigned char> resolution;
        std::vector<unsigned char> lockedRim;
        std::vector<std::vector<AsphaltRepair>> repairs;
    };
    auto samples=std::make_shared<TileSamples>();
    auto& resolution=samples->resolution;
    resolution.assign(std::size_t(nx)*nz,1);
    samples->lockedRim.resize(resolution.size());
    samples->repairs.resize(std::size_t(tilesX)*tilesZ);
    const auto tileIndex=[tilesX](int x,int z) { return std::size_t(z)*tilesX+x; };
    const auto tileAt=[](float p,float origin,float span,int count) {
        return std::clamp(int(std::floor((p-origin)/span)),0,count-1);
    };
    for (const auto& repair:planAsphaltRepairs(city)) {
        if (repair.manhole()) ++art.art.utilityCovers;
        const int west=tileAt(repair.low.x,x0,cells*dx,tilesX),east=tileAt(repair.high.x,x0,cells*dx,tilesX);
        const int south=tileAt(repair.low.z,z0,cells*dz,tilesZ),north=tileAt(repair.high.z,z0,cells*dz,tilesZ);
        for (int z=south;z<=north;++z) for (int x=west;x<=east;++x)
            samples->repairs[tileIndex(x,z)].push_back(repair);
    }
    const auto classifyTerrain=[&](std::size_t first,std::size_t last) {
        for (auto row=first;row<last;++row) for (int x=0;x<nx;++x) {
            const auto p=center(x,static_cast<int>(row));
            const auto g=city.paving(p.x,p.z);
            const auto cell=row*std::size_t(nx)+x;
            if (stadium::reserved(p,diagonal+2.f) || salvage_sites::reserved(p,diagonal+2.f) ||
                city.highway().cutDistance({p.x,g.elevation+diagonal,p.z})<diagonal+4.f) {
                // Both terrain tiers follow the same paved boundary at the stadium and salvage yards.
                resolution[cell]=finest;
                samples->lockedRim[cell]=1;
            } else if (northstar::reserved(p,diagonal) && northstar::pavementEdge(p)<diagonal+6.f) {
                // Both terrain tiers cut the same opening beneath the racing ribbon.
                resolution[cell]=finest;
                samples->lockedRim[cell]=1;
            } else if (g.verge<diagonal+2.6f || g.driveway) {
                resolution[cell]=finest;
                samples->lockedRim[cell]=g.kind==StreetKind::Bridge;
            } else if (city.waterDistance(p.x,p.z)<diagonal+24.f) resolution[cell]=3;
            // The ring road looks across the verges from above. Keep 6 m
            // sampling for their plant roots and colour, including the first
            // resident mesh, without turning whole tiles into curb meshes.
            else if (city.highway().reserves(p,84.f)) resolution[cell]=3;
            // The crest and sign escarpment need closer contours even in
            // the middle of unpaved blocks. Leave distant foothills coarse.
            else if ((p.x<-3470.f && p.z<-2440.f) ||
                     (std::abs(p.x-southern::signX)<260.f && std::abs(p.z-southern::signZ)<330.f)) resolution[cell]=3;
            else if (g.verge<diagonal+25.f) {
                // Resolve roadside embankments without adding vertices across flat lots.
                const float rise=city.landElevation(p.x+dx*.38f,p.z+dz*.38f)-
                    city.landElevation(p.x-dx*.38f,p.z-dz*.38f);
                if (std::abs(rise)>1.30f || southern::inHills(p.x,p.z)) resolution[cell]=3;
            }
        }
    };
    // Tile-cache hits used to repeat the complete road, river, stadium and
    // bridge survey before the first tile was read. Keep these two byte grids
    // with the same build key. No camera or spawn data enters this survey.
    const terrain_cache::Cache cache(art.deferred && &city==&cityLayout());
    const terrain_cache::disk::Slot surveyFile(cache.dir,"survey",
        {cache.build,std::uint64_t(nx),std::uint64_t(nz),finest});
    const std::array<std::span<unsigned char>,2> fields{resolution,samples->lockedRim};
    if (!surveyFile.load(fields) ||
        !std::ranges::all_of(resolution,[=](auto x){ return x==1 || x==3 || x==finest; }) ||
        !std::ranges::all_of(samples->lockedRim,[](auto x){ return x<=1; })) {
        // A truncated cache can have written partial grids before failing.
        std::ranges::fill(resolution,1);
        std::ranges::fill(samples->lockedRim,0);
        const auto cpus=rf::availableHardwareThreads();
        const auto workers=cpus>1u?std::min(3u,cpus-1u):0u;
        if (workers) rf::Jobs(workers).parallelFor(std::size_t(nz),24u,classifyTerrain);
        else classifyTerrain(0,std::size_t(nz));
        if (cache.writable) surveyFile.save(fields);
    }
    const auto divisions=[samples,index,nx,nz](int x,int z) {
        return int(samples->resolution[index(std::clamp(x,0,nx-1),std::clamp(z,0,nz-1))]);
    };
    std::vector<const CityStreet*> bridges;
    for (const auto& street:city.streets())
        if (street.kind==StreetKind::Bridge) bridges.push_back(&street);
    using TileHeights=std::array<float,sideSamples*sideSamples>;
    const auto tiled=[&city,samples,center,divisions,index,tileIndex,tileAt,tilesX,tilesZ,bridges,x0,z0,dx,dz]
                     (int tx,int tz,bool full,TileHeights* heights,bool emitGeometry) {
        TerrainTile tile{static_cast<unsigned>(tileIndex(tx,tz)),{}};
        std::array<CachedSample,sideSamples*sideSamples> sampleCache{};
        std::array<Mesh,Count> surfaces;
        std::vector<const CityStreet*> localBridges;
        Mesh fineTerrain;
        bool refinedSoil{};
        const auto mid=center(tx*cells+cells/2,tz*cells+cells/2);
        const float reach=std::hypot(dx,dz)*float(cells)*.5f;
        for (const auto* bridge:bridges) {
            const float station=std::clamp(bridge->project(mid).along,0.f,bridge->length);
            if (rf::flatDistance(mid,bridge->at(station))<reach+bridge->halfWidth+bridge->sidewalk+.85f)
                localBridges.push_back(bridge);
        }
        // Each span contributes a feathered sky obstruction to the shared terrain samples.
        // Query the highway grid once per tile. The same field survives clipping and refinement.
        const V3 margin{reach+26.f,0,reach+26.f};
        const auto above=city.highway().nearby(mid-margin,mid+margin);
        const bool portals=std::ranges::any_of(above,[&](auto span) {
            const auto& road=city.highway().sections()[span.road];
            return road.stadiumBranch() && !road.covered(road.stations[span.from].distance);
        });
        const auto shelter=[&](V3 p) {
            float result=0.f;
            for (const auto& segment:above) {
                const auto& road=city.highway().sections()[segment.road];
                const auto& a=road.stations[segment.from];
                const auto& b=road.stations[segment.from+1u];
                const V3 span{b.center.x-a.center.x,0.f,b.center.z-a.center.z};
                const float along=rf::clamp(rf::dot(p-a.center,span)/std::max(.0001f,rf::dot(span,span)));
                const auto nearest=rf::mix(a.center,b.center,along);
                const auto delta=p-nearest;
                const float gap=nearest.y-p.y;
                if (gap<1.6f || gap>52.f) continue;
                const float side=rf::dot(delta,a.right);
                const float width=road.halfWidth+rf::mix(a.auxiliary(side),b.auxiliary(side),along);
                const float feather=1.5f+.31f*gap;
                const float distance=std::sqrt(delta.x*delta.x+delta.z*delta.z);
                const float block=smooth((width+feather-distance)/(2.f*feather));
                result=std::max(result,block*smooth((gap-1.6f)/2.4f)*width/(width+.47f*gap));
            }
            return result;
        };
        // Adjacent faces test both sides of exactly the same road cut.
        // Match the actual floating-point coordinates, never a rounded grid.
        // These scratch tables are private to one worker and one tile.
        const auto slot=[](float x,float z) {
            const auto u=std::bit_cast<unsigned>(x),v=std::bit_cast<unsigned>(z);
            return (u*2654435761u+v*2246822519u)>>24;
        };
        struct Edge { float x,z; CityPaving section; bool valid; };
        struct Curb { float x,z; V3 normal; bool valid; };
        std::array<Edge,256> edges{};
        std::array<Curb,256> curbs{};
        struct Seam { float x,z,y; bool valid; };
        std::array<Seam,256> seams{};
        const auto survey=[&](float x,float z) {
            auto& e=edges[slot(x,z)];
            if (!e.valid || e.x!=x || e.z!=z) e={x,z,city.paving(x,z),true};
            return e.section;
        };
        const auto sample=[&](float x,float z) {
            const auto g=survey(x,z);
            // Startup tiles receive their final mesh during warm(). This pass
            // only supplies the placement grid. Keep the same height rounding.
            if (!emitGeometry) {
                Sample grade{};
                grade.p={x,g.elevation+.012f,z};
                return grade;
            }
            constexpr float normalStep=.75f;
            const V3 normal=rf::normalized({city.elevation(x-normalStep,z)-city.elevation(x+normalStep,z),
                2.f*normalStep,city.elevation(x,z-normalStep)-city.elevation(x,z+normalStep)});
            Sample result{{x,g.elevation+.012f,z},normal,g.road,g.verge,g.kerb};
            if (northstar::reserved(result.p,7.f)) result.course=northstar::pavementEdge(result.p);
            result.shelter=shelter(result.p);
            result.forecourt=city_detail::forecourtEdge(city,result.p,g.verge);
            if (g.kind==StreetKind::Bridge) result.bridge=g.street;
            if (!result.bridge && g.road>=0.f) {
                for (const auto* bridge:localBridges) {
                    const auto [station,offset]=bridge->project(result.p);
                    if (bridgeGradeWeight(city,*bridge,station,offset)>0.f) {
                        result.bridge=bridge;
                        break;
                    }
                }
            }
            if (g.street && g.road<2.f) {
                const auto& road=*g.street;
                result.rural=road.outskirts || road.kind==StreetKind::Orchard?1.f:0.f;
                if (!g.junction && !g.driveway && g.road<.5f) {
                    const auto [along,offset]=road.project(result.p);
                    const float start=city.junctions()[road.junctions[0]].radius;
                    const float end=road.length-city.junctions()[road.junctions[1]].radius;
                    const float join=smooth((std::min(along-start,end-along)-1.5f)/12.f);
                    const float width=road.laneWidth();
                    const float laneSpace=road.rampDirection?.5f*width:float(road.lanesPerDirection())*width;
                    const float runningLane=smooth((laneSpace-std::abs(offset))/.85f);
                    const float laneOffset=road.rampDirection?offset:std::abs(offset)-width*.5f;
                    result.polished=join*runningLane*asphaltTireWear(laneOffset,width);
                    // The same street gets the same mix on both sides of a streaming
                    // boundary. Blend back to the common surface at junction mouths.
                    const auto seed=road.junctions[0]*2654435761u ^ road.junctions[1]*2246822519u;
                    const bool fresh=road.dividedParkway() || road.rampDirection ||
                        road.circuit!=CircuitSection::None || road.kind==StreetKind::Drag;
                    const float age=fresh?-.10f:road.kind==StreetKind::Orchard?.09f:
                        road.kind==StreetKind::Avenue?-.035f:.015f;
                    // A resurfacing crew lays one carriageway or lane at a
                    // time. Work in street metres so paving runs continue
                    // across chunks and turn with the centreline.
                    const float course=offset/width;
                    const float lane=road.rampDirection?0.f:std::floor(course);
                    const float position=road.rampDirection?.5f:course-lane;
                    const auto mixKey=seed+unsigned(int(lane)+9)*7919u;
                    const float seam=1.f-smooth(std::min(position,1.f-position)*width/.38f);
                    const float runLength=rf::mix(39.f,118.f,random01(mixKey+43u));
                    const float run=along/runLength+random01(mixKey+57u);
                    const float section=std::floor(run);
                    const auto coat=[&](unsigned n) {
                        return random01(mixKey+1931u*n)-.5f;
                    };
                    const float band=rf::mix(coat(unsigned(section)),coat(unsigned(section)+1u),
                        smooth((run-section)*runLength/2.6f));
                    const float abrasion=1.f-smooth(std::min(along-start,end-along)/37.f);
                    const float track=1.f+.29f*abrasion+.37f*(random01(mixKey+7u)-.5f)-.39f*band;
                    result.polished*=track;
                    const float local=runningLane*(.078f*(random01(mixKey+31u)-.5f)+
                        (fresh?.052f:.133f)*band-.057f*seam);
                    result.surfaceAge=join*(age+.16f*(random01(seed)-.5f)+local);
                }
            }
            return result;
        };
        const auto grid=[&](int x,int z) {
            const int column=x-tx*cells*finest,row=z-tz*cells*finest;
            auto& cached=sampleCache[std::size_t(row)*sideSamples+column];
            if (!cached.ready) {
                cached={sample(x0+float(x)*dx/finest,z0+float(z)*dz/finest),true};
                if (heights) (*heights)[std::size_t(row)*sideSamples+column]=cached.point.p.y-.012f;
            }
            return cached.point;
        };
        const auto interpolate=[](const Sample& a,const Sample& b,float t) {
            const auto* bridge=a.bridge && b.bridge?(t<.5f?a.bridge:b.bridge):(a.bridge?a.bridge:b.bridge);
            return Sample{rf::mix(a.p,b.p,t),rf::normalized(rf::mix(a.normal,b.normal,t)),
                rf::mix(a.road,b.road,t),rf::mix(a.verge,b.verge,t),rf::mix(a.kerb,b.kerb,t),
                rf::mix(a.polished,b.polished,t),rf::mix(a.rural,b.rural,t),
                rf::mix(a.bridgeEdge,b.bridgeEdge,t),bridge,rf::mix(a.shelter,b.shelter,t),rf::mix(a.forecourt,b.forecourt,t),
                rf::mix(a.surfaceAge,b.surfaceAge,t),rf::mix(a.course,b.course,t)};
        };
        struct Polygon {
            std::array<Sample,14> points{};
            unsigned count{};
        };
        // Return a single shared edge point for asphalt and sidewalk. Near
        // bends, junction discs and driveways, the linear estimate can fall
        // inside a travel lane. Refine the crossover against the same survey
        // used by tyres and markings without tessellating straight segments.
        const auto boundaryPoint=[&](const Sample& a,const Sample& b,float da,float db,auto edge,float boundary) {
            float t=da/(da-db);
            auto out=interpolate(a,b,t);
            if constexpr (std::is_same_v<decltype(edge),float Sample::*>) {
                if (edge==&Sample::road && boundary==0.f) {
                    auto g=survey(out.p.x,out.p.z);
                    float left=0.f,right=1.f;
                    for (int step=0;step<5 && std::abs(g.road)>.003f;++step) {
                        if (g.road<0.f) { left=t; da=g.road; }
                        else { right=t; db=g.road; }
                        t=rf::mix(left,right,da/(da-db));
                        out=interpolate(a,b,t);
                        g=survey(out.p.x,out.p.z);
                    }
                    // At intersecting driveways the nearest edge can
                    // change abruptly and stall the secant estimate.
                    // Bisect only an unresolved cut, retaining the dry
                    // side of the bracket if there is no exact zero.
                    if (std::abs(g.road)>.003f) {
                        for (int i=0;i<14 && std::abs(g.road)>.003f;++i) {
                            if (g.road<0.f) left=t; else right=t;
                            t=(left+right)*.5f;
                            out=interpolate(a,b,t);
                            g=survey(out.p.x,out.p.z);
                        }
                        if (g.road<-.003f) {
                            out=interpolate(a,b,right);
                            g=survey(out.p.x,out.p.z);
                        }
                    }
                    out.road=0.f;
                    // Do not carry a numerical residual into a ramp
                    // whose verge tapers to zero at the deck joint.
                    out.kerb=g.kerb;
                    out.verge=std::min(0.f,g.verge-g.road);
                    out.p.y=g.elevation+.012f;
                }
            }
            return out;
        };
        const auto clip=[&](const Polygon& input,auto edge,float boundary,bool inner) {
            Polygon output;
            if (!input.count) return output;
            // If the whole face lies exactly on a classification plane it
            // belongs to the inner material only. Boundary vertices on a real
            // cut still belong to both polygons and coincide bit for bit.
            if (!inner && std::ranges::all_of(std::span(input.points).first(input.count),
                [&](const Sample& p){return std::invoke(edge,p)==boundary;})) return output;
            auto last=input.points[input.count-1];
            float previous=std::invoke(edge,last)-boundary;
            for (unsigned i=0;i<input.count;++i) {
                const auto next=input.points[i];
                const float current=std::invoke(edge,next)-boundary;
                // Both faces and adjoining tiles use the same edge order for the cut point.
                if ((previous<0.f && current>0.f) || (previous>0.f && current<0.f))
                    output.points[output.count++]=previous<current?boundaryPoint(last,next,previous,current,edge,boundary):
                        boundaryPoint(next,last,current,previous,edge,boundary);
                if (inner?current<=0.f:current>=0.f) output.points[output.count++]=next;
                last=next;
                previous=current;
            }
            return output;
        };
        const auto vertex=[&](Sample s,Finish finish,bool ground) {
            if (s.bridge) {
                // Recover the surveyed deck on both sides of each material seam, regardless of
                // whether the grid points that produced it were on the bridge or the bank.
                const auto& bridge=*s.bridge;
                const auto [station,offset]=bridge.project(s.p);
                const float edge=std::abs(offset)-bridge.halfWidth;
                float weight=bridgeGradeWeight(city,bridge,station,offset);
                if (weight>0.f && edge>0.f && s.road<.002f) {
                    const auto paving=city.paving(s.p.x,s.p.z);
                    if (paving.street!=&bridge && paving.road<.002f) weight=0.f;
                }
                if (weight>0.f) {
                    const auto level=[&](float at) { return city.streetElevation(bridge,at,offset); };
                    s.p.y=rf::mix(s.p.y,level(station)+.012f,weight);
                    const float slope=level(station+.5f)-level(station-.5f);
                    const float crossfall=city.streetElevation(bridge,station,offset+.5f)-
                        city.streetElevation(bridge,station,offset-.5f);
                    const V3 up{0,1,0};
                    const auto deckNormal=rf::normalized(up-bridge.heading(station,true)*slope-bridge.lateral(station)*crossfall);
                    s.normal=rf::normalized(rf::mix(s.normal,deckNormal,weight));
                }
            } else if (s.road>=-.012f && s.road<=CityStreet::curbRampWidth+.012f && s.verge<.02f) {
                // Material cuts can fall between terrain samples. Project both sides of the
                // seam onto the same continuous profile that the tires already use.
                auto& seam=seams[slot(s.p.x,s.p.z)];
                if (!seam.valid || seam.x!=s.p.x || seam.z!=s.p.z)
                    seam={s.p.x,s.p.z,city.elevation(s.p.x,s.p.z)+.012f,true};
                s.p.y=seam.y;
            }
            const float x=s.p.x,z=s.p.z;
            if (finish==CityAsphalt) {
                const auto uv=asphaltUV(s.p);
                const float shoulder=1.f-smooth(-s.road/2.6f);
                const float drainage=(1.f-smooth(-s.road/.95f))*smooth(-s.kerb/.36f)*(1.f-.92f*s.rural);
                auto road=asphaltFinish(s.p,s.polished,shoulder,s.rural,drainage,s.surfaceAge);
                // Keep low-angle side light and suppress wet collection in the rain shadow.
                road.r*=1.f-.61f*s.shelter;
                road.g*=1.f-.54f*s.shelter;
                road.b*=1.f-.47f*s.shelter;
                road.a*=1.f-.79f*s.shelter;
                return gfx::Vertex{s.p,s.normal,road,uv.x,uv.z};
            }
            const float broad=pattern(x*.0023f,z*.0023f,11,2143);
            auto normal=s.normal;
            Color color;
            float uv=1.f/3.45f;
            if (finish==DockPavers) {
                const float tint=.69f+broad*.18f-.12f*pattern(x*.013f,z*.013f,12,6425);
                color={tint,tint*.98f,tint*.93f,1.f-.8f*s.shelter};
                uv=1.f/3.2f;
            } else if (ground) {
                constexpr std::array<V3,static_cast<unsigned>(LandUse::Airport)+1u> colors{{
                    {.368f,.439f,.224f},{.37f,.39f,.35f},{.405f,.406f,.292f},{.452f,.477f,.239f},{.40f,.51f,.31f}
                }};
                const float shade=.83f+.22f*broad+.15f*pattern(x*.0027f,z*.0027f,33,4119);
                const float shore=city.waterDistance(x,z);
                const float wet=1.f-smooth((shore+.5f)/11.f);
                const auto use=city.landUse(s.p);
                const float dryBank=(1.f-smooth((shore-3.f)/25.f))*(1.f-wet);
                const float exposed=1.f-smooth((s.normal.y-.55f)/.41f);
                const float dirtNearRoad=(1.f-smooth(s.verge/5.5f))*(.21f+.79f*broad);
                V3 tint=rf::mix(colors[unsigned(use)],{.33f,.30f,.235f},wet*.83f);
                tint=rf::mix(tint,{.48f,.425f,.335f},rf::clamp(.65f*exposed+.62f*dryBank+.33f*dirtNearRoad));
                if ((use==LandUse::City || use==LandUse::Civic) && shore>3.f && shore<70.f) {
                    const float park=smooth((shore-3.f)/9.f)*(1.f-smooth((shore-44.f)/26.f))*
                        (.58f+.42f*smooth((city.urbanDensity(s.p)-.15f)/.43f));
                    tint=rf::mix(tint,{.215f,.421f,.188f},park);
                }
                // Keep the erosion and sediment bands in world space so the
                // coarse rim and newly published terrain share their colour.
                const float contour=pattern(x*.014f+z*.003f,z*.017f,13,7081);
                // Open parcels between the ring road and town read mostly
                // through vertex colour once the soil texture reaches its
                // last mip. Use continuous, world-space pasture bands on
                // both terrain meshes without a second ground overlay.
                if (use==LandUse::City || use==LandUse::Meadow) {
                    const float pasture=smooth((s.verge-2.f)/11.f)*smooth((shore-8.f)/21.f)*
                        (1.f-exposed)*(1.f-.84f*s.shelter);
                    if (pasture>0.f) {
                        const float swale=pattern(.0016f*x+.00058f*z,.0011f*z-.00074f*x,5,15781);
                        // Warp the long grain of the field with drainage.
                        // Warm, sparse grass gives way to dense growth in
                        // hollows. The small-scale slope changes only the
                        // lighting normal, so road and tire heights still agree.
                        const float bank=pattern(.0052f*x-.0017f*z+.032f*broad,
                            .0047f*z+.0034f*x+.025f*swale,13,7103);
                        const float growth=smooth((.51f*swale+.28f*broad+.21f*bank-.29f)/.42f);
                        const auto blades=rf::mix(V3{.417f,.364f,.167f},V3{.108f,.235f,.112f},growth);
                        const float cover=smooth((bank+.23f*contour-.23f)/.44f);
                        const auto grass=rf::mix(V3{.328f,.251f,.146f},blades,.55f+.45f*cover);
                        tint=rf::mix(tint,grass*(.72f+.29f*cover+.20f*contour),pasture*.96f);
                        normal=rf::normalized(normal+V3{bank-.5f,0.f,contour-.5f}*(.18f*pasture));
                    }
                }
                const float scuff=(1.f-smooth(s.verge/3.6f))*smooth((contour-.25f)/.52f);
                const float sediment=wet*(1.f-wet)*4.f*(.35f+.65f*contour);
                tint=rf::mix(tint,{.38f,.294f,.19f},.39f*scuff+.33f*sediment);
                // Blend the rock and vegetation at each shared vertex. A
                // per-face material cutoff creates a staircase at the toe.
                if (southern::inHills(x,z) && s.p.y>46.f && s.normal.y<.96f) {
                    const float along=.73f*x-.68f*z;
                    const float bed=s.p.y+.073f*along+1.9f*std::sin(.037f*along);
                    const float fold=pattern(along*.026f,bed*.064f,71,3277);
                    const float veins=pattern(x*.062f,z*.062f,51,777);
                    const float seam=1.02f+.19f*std::sin(.48f*bed+fold)+.43f*(fold-.5f);
                    const float bare=smooth((.96f-s.normal.y)/.43f)*smooth((s.p.y-46.f)/28.f);
                    const auto rock=rf::mix(V3{.43f,.40f,.38f},V3{.76f,.70f,.63f},veins);
                    tint=rf::mix(tint,rock*seam,bare);
                }
                const float light=shade*(1.f-.13f*sediment-.086f*scuff);
                color={tint.x*light,tint.y*light,tint.z*light,1};
                uv=.10f;
            } else if (finish==GravelShoulder) {
                const float grit=.69f+.18f*pattern(x*.036f,z*.046f,11,5717);
                color={grit,grit*.89f,grit*.78f,1};
            }
            else if (finish==FoundryKerb) {
                // The raised arris stays cleaner while the street-facing foot gathers spray and grit.
                const float foot=(1.f-smooth(s.road/.14f))*(.68f+.32f*pattern(x*.029f,z*.029f,7,4493));
                const float tint=.87f+.071f*(broad-.5f)-.18f*foot;
                color={tint,tint*(.986f-.037f*foot),tint*(.950f-.064f*foot),1};
            }
            else {
                const float shade=.79f+broad*.125f+.10f*pattern(x*.0051f,z*.0051f,39,6061);
                const float dirt=(1.f-smooth((s.road-.55f)/1.20f))*pattern(x*.041f,z*.041f,9,3721);
                color={shade*(1.f-.041f*dirt),shade*(.992f-.052f*dirt),shade*(.945f-.079f*dirt),1};
                uv=1.f/2.8f;
            }
            color=colored(color,1.f-.56f*s.shelter);
            // Project the same terrain texture continuously down the cliff.
            // Horizontal coordinates alone smear the grain on steep faces.
            const float descent=ground && x<-2740.f && z<-2010.f?
                .83f*s.p.y*smooth((-x-2740.f)/300.f)*smooth((-z-2010.f)/300.f):0.f;
            return gfx::Vertex{s.p,normal,color,x*uv,(z-descent)*uv};
        };
        const float shore=city.waterDistance(mid.x,mid.z);
        const auto use=city.landUse(mid);
        const bool freight=port::yards[0].contains(mid.x,mid.z,reach) || port::yards[1].contains(mid.x,mid.z,reach);
        const auto soil=shore<11.f?ShoreSoil:use==LandUse::Orchard?OrchardSoil:
            (use==LandUse::Meadow || use==LandUse::Airport)?MeadowSoil:Ground;
        // Clip the actual ground. No overlapping lawn/brick decals or
        // tile-centre guesses when a terrain fallback is retired.
        struct Cut { bool x; float line; };
        std::array<Cut,4*(std::size(port::yards)+4*std::size(port::gardens))> cuts{};
        unsigned cutCount=0;
        if (freight) {
            const auto registerEdges=[&](port::Plot p) {
                if (!p.contains(mid.x,mid.z,reach)) return;
                for (auto x:{p.x0,p.x1}) if (std::abs(mid.x-x)<reach) cuts[cutCount++]={true,x};
                for (auto z:{p.z0,p.z1}) if (std::abs(mid.z-z)<reach) cuts[cutCount++]={false,z};
            };
            for (auto p:port::yards) registerEdges(p);
            for (auto g:port::gardens) for (float x:{-1.f,1.f}) for (float z:{-1.f,1.f})
                registerEdges(g.bed(x,z));
        }
        const bool urban=use==LandUse::City || use==LandUse::Civic;
        const bool terrainLod=full && (shore<78.f || (urban && city.sidewalkClearance(mid)<72.f));
        const auto cutTriangle=[&](const Sample& a,const Sample& b,const Sample& c,bool canRefine) {
            const auto mid=(a.p+b.p+c.p)/3.f;
            const auto emit=[&](Finish finish,const Polygon& poly,bool refine=false,const CityPaving* curbFrame=nullptr) {
                if (poly.count<3) return;
                auto& coarse=surfaces[finish];
                const bool ground=finish==soil;
                const auto surface=[&](const Sample& sample) {
                    auto point=vertex(sample,finish,ground);
                    if (ground && sample.course<3.f)
                        point.p.y-=.028f*smooth((3.f-sample.course)/3.f)*smooth(sample.verge*.5f);
                    if (ground && sample.course<13.f && northstar::bankRise(point.p)>0.f) {
                        // The coarse terrain triangles must stay below the curved gravel runoff.
                        const float edge=northstar::edge(point.p,northstar::Route::Oval);
                        point.p.y-=.34f*smooth((edge+1.f)/4.f)*smooth((12.5f-edge)/3.f);
                    }
                    if (finish==FoundryKerb && !sample.bridge && sample.road>.012f &&
                        sample.road<CityStreet::curbRampWidth-.012f) {
                        // Resolve the rolled face at the two internal cuts.
                        // Leave its endpoints identical to the street and walk.
                        constexpr float r=.095f;
                        const float x=point.p.x,z=point.p.z;
                        auto& c=curbs[slot(x,z)];
                        if (!c.valid || c.x!=x || c.z!=z)
                            c={x,z,rf::normalized(V3{city.elevation(x-r,z)-city.elevation(x+r,z),2.f*r,
                                                    city.elevation(x,z-r)-city.elevation(x,z+r)}),true};
                        point.n=c.normal;
                    }
                    if (curbFrame) {
                        const auto uv=curbFrame->sidewalkUV(point.p,mid);
                        point.u=uv.x;
                        point.v=uv.z;
                    }
                    return point;
                };
                const auto first=surface(poly.points[0]);
                auto previous=surface(poly.points[1]);
                for (unsigned i=2;i<poly.count;++i) {
                    const auto next=surface(poly.points[i]);
                    if (rf::cross(previous.p-first.p,next.p-first.p).y>0.f) {
                        // A chord between two valid cuts can still shave the
                        // inside of a curved slip road or a service entrance.
                        // Give the sliver to the road once, with the same seam
                        // positions. Do not layer a second sheet over it.
                        const auto& a=poly.points[0];
                        const auto& b=poly.points[i-1];
                        const auto& c=poly.points[i];
                        if (finish==FoundryKerb || ((curbFrame || finish==GravelShoulder || finish==CircuitApron) &&
                            (std::min({a.road,b.road,c.road})<.012f || (curbFrame && curbFrame->driveway)))) {
                            const auto at=(first.p+previous.p+next.p)/3.f;
                            if (survey(at.x,at.z).road<0.f) {
                                auto& road=surfaces[CityAsphalt];
                                road.insert(road.end(),{vertex(a,CityAsphalt,false),vertex(b,CityAsphalt,false),
                                                      vertex(c,CityAsphalt,false)});
                                previous=next;
                                continue;
                            }
                        }
                        coarse.insert(coarse.end(),{first,previous,next});
                        if (ground && terrainLod) {
                            if (refine) {
                                const auto mid=(first.p+previous.p+next.p)/3.f;
                                const auto middle=vertex(sample(mid.x,mid.z),finish,true);
                                fineTerrain.insert(fineTerrain.end(),{first,previous,middle,previous,next,middle,next,first,middle});
                                refinedSoil=true;
                            } else fineTerrain.insert(fineTerrain.end(),{first,previous,next});
                        }
                    }
                    previous=next;
                }
            };
            const auto yard=[&](auto&& self,const Polygon& face,unsigned from,bool refine)->void {
                if (face.count<3) return;
                V3 low=face.points[0].p,high=low;
                for (unsigned i=1;i<face.count;++i) {
                    const auto p=face.points[i].p;
                    low.x=std::min(low.x,p.x); low.z=std::min(low.z,p.z);
                    high.x=std::max(high.x,p.x); high.z=std::max(high.z,p.z);
                }
                for (auto i=from;i<cutCount;++i) {
                    const auto [x,line]=cuts[i];
                    if ((x?low.x:low.z)>=line || (x?high.x:high.z)<=line) continue;
                    const auto coord=[x](const Sample& s){ return x?s.p.x:s.p.z; };
                    self(self,clip(face,coord,line,true),i+1,refine);
                    self(self,clip(face,coord,line,false),i+1,refine);
                    return;
                }
                const V3 c=(low+high)*.5f;
                emit(port::paved(c.x,c.z)?DockPavers:soil,face,refine);
            };
            const auto groundFace=[&](const Polygon& face,bool refine) {
                if (freight) yard(yard,face,0,refine);
                else emit(soil,face,refine);
            };
            // Cut the land surface itself at the foot of the blocks. Both
            // sides of this seam inherit the same terrain heights and normals.
            const auto hinterland=[&](const Polygon& face,bool refine) {
                if (face.count<3) return;
                const auto points=std::span(face.points).first(face.count);
                const auto [low,high]=std::ranges::minmax_element(points,{},&Sample::forecourt);
                // Do not render a second, almost coplanar lawn under the track.
                // Leave a narrow overlap for the curved edges and the entry taper.
                if (northstar::reserved(mid,10.f)) {
                    const auto turf=clip(face,&Sample::course,-1.45f,false);
                    emit(soil,turf,false);
                } else if (low->forecourt>=0.f) groundFace(face,refine);
                else if (high->forecourt<=0.f) emit(PlazaTerrazzo,face);
                else {
                    emit(PlazaTerrazzo,clip(face,&Sample::forecourt,0.f,true));
                    groundFace(clip(face,&Sample::forecourt,0.f,false),refine);
                }
            };
            const auto classify=[&](const Polygon& uncut) {
                // Both LODs cut the same openings. Keep the terrain on the
                // roof, so a car on the street above can cross the tube.
                const auto edge=[&](const Sample& p) { return city.highway().cutDistance(p.p); };
                Polygon clipped;
                if (portals) clipped=clip(uncut,edge,0.f,false);
                const auto& face=portals?clipped:uncut;
                if (face.count<3) return;
                const auto points=std::span(face.points).first(face.count);
                if (std::ranges::all_of(points,[](const Sample& p){return p.verge>=0.f;})) {
                    hinterland(face,canRefine);
                    return;
                }
                if (std::ranges::all_of(points,[](const Sample& p){return p.road<=0.f;})) {
                    emit(CityAsphalt,face);
                    return;
                }
                emit(CityAsphalt,clip(face,&Sample::road,0.f,true));
                const auto outside=clip(face,&Sample::road,0.f,false);
                hinterland(clip(outside,&Sample::verge,0.f,false),false);
                const auto apron=clip(outside,&Sample::verge,0.f,true);
                if (apron.count<3) return;
                // A roadway triangle can reach well past a corner. Choose
                // the street or circular junction under the clipped strip.
                V3 centre{};
                for (unsigned j=0;j<apron.count;++j) centre+=apron.points[j].p;
                centre=centre/float(apron.count);
                const auto g=city.paving(centre.x,centre.z);
                if (g.circuit) {
                    emit(CircuitApron,apron);
                } else if (g.kind==StreetKind::Orchard && !g.driveway) {
                    emit(GravelShoulder,apron);
                } else {
                    const auto curb=clip(apron,&Sample::kerb,0.f,true);
                    emit(CityWalk,clip(apron,&Sample::kerb,0.f,false),false,&g);
                    // Give the rolled edge enough vertices to follow its physical curve.
                    constexpr float lower=CityStreet::curbRampWidth*.30f,upper=CityStreet::curbRampWidth*.70f;
                    const auto back=clip(curb,&Sample::road,lower,false);
                    emit(FoundryKerb,clip(curb,&Sample::road,lower,true),false,&g);
                    emit(FoundryKerb,clip(back,&Sample::road,upper,true),false,&g);
                    emit(FoundryKerb,clip(back,&Sample::road,upper,false),false,&g);
                }
            };
            for (const auto* bridge:localBridges) {
                // A neighboring sidewalk can continue past a raised bridge. Cut its triangle at
                // the bridge edge so the shared edge stays at deck level in both tessellations.
                Polygon face{{a,b,c},3};
                bool inside=false,outside=false;
                float firstStation=std::numeric_limits<float>::infinity(),lastStation=-firstStation;
                for (auto& p:std::span(face.points).first(face.count)) {
                    const auto [station,offset]=bridge->project(p.p);
                    const float clearance=std::abs(offset)-bridge->halfWidth;
                    p.bridgeEdge=clearance-bridge->sidewalk;
                    inside|=p.bridgeEdge<0.f;
                    outside|=p.bridgeEdge>0.f;
                    firstStation=std::min(firstStation,station);
                    lastStation=std::max(lastStation,station);
                    if (p.road>=0.f) p.bridge=bridge;
                }
                const bool onBridge=lastStation>city.junctions()[bridge->junctions[0]].radius &&
                    firstStation<bridge->length-city.junctions()[bridge->junctions[1]].radius;
                if (inside && outside && onBridge) {
                    classify(clip(face,&Sample::bridgeEdge,0.f,true));
                    classify(clip(face,&Sample::bridgeEdge,0.f,false));
                    return;
                }
            }
            classify(Polygon{{a,b,c},3});
        };
        // A 6 m fallback cell can cross a whole slip road on its diagonal.
        // Query the actual joint rather than trusting its corners. Subdivide
        // only non-linear cuts. A shared edge makes the same decision from
        // either triangle, either tile and either level of detail.
        const auto bend=[&](const Sample& p,const Sample& q) {
            const auto delta=p.p-q.p;
            const float squared=delta.x*delta.x+delta.z*delta.z;
            if (squared>74.f || squared<.07f) return false;
            const auto reaches=[&](float a,float b) {
                if (a*b<=0.f) return true;
                return (a+b)*(a+b)<squared*1.04f;
            };
            const bool road=reaches(p.road,q.road);
            const bool verge=reaches(p.verge,q.verge);
            if (!(road || verge)) return false;
            const auto mid=(p.p+q.p)*.5f;
            const auto actual=survey(mid.x,mid.z);
            // Long fallback chords can graze an entire inner roll of a
            // junction even when both ends are on the raised sidewalk.
            // Include the first curb cut in that case only.
            const auto curved=[&](float a,float b,float c,float tolerance) {
                const auto lo=std::min({a,b,c}),hi=std::max({a,b,c});
                const float reach=actual.junction && squared>20.f?.27f:.06f;
                return lo<reach && hi>-.06f && std::abs(c-(a+b)*.5f)>tolerance;
            };
            return (road && curved(p.road,q.road,actual.road,.022f)) ||
                   (verge && curved(p.verge,q.verge,actual.verge,.105f));
        };
        const auto refineCut=[&](auto&& recurse,const Sample& a,const Sample& b,const Sample& c,
                                bool canRefine,unsigned depth)->void {
            const bool ab=depth && bend(a,b),bc=depth && bend(b,c),ca=depth && bend(c,a);
            if (!(ab||bc||ca)) {
                cutTriangle(a,b,c,canRefine);
                return;
            }
            const auto split=[&](const Sample& p,const Sample& q,const Sample& apex) {
                const auto point=(p.p+q.p)*.5f;
                const auto half=sample(point.x,point.z);
                recurse(recurse,p,half,apex,false,depth-1u);
                recurse(recurse,half,q,apex,false,depth-1u);
            };
            if (int(ab)+int(bc)+int(ca)==1) {
                if (ab) split(a,b,c);
                else if (bc) split(b,c,a);
                else split(c,a,b);
                return;
            }
            const auto center=(a.p+b.p+c.p)/3.f;
            const auto hub=sample(center.x,center.z);
            if (ab) split(a,b,hub); else recurse(recurse,a,b,hub,false,depth-1u);
            if (bc) split(b,c,hub); else recurse(recurse,b,c,hub,false,depth-1u);
            if (ca) split(c,a,hub); else recurse(recurse,c,a,hub,false,depth-1u);
        };
        const auto triangle=[&](const Sample& a,const Sample& b,const Sample& c,bool canRefine) {
            refineCut(refineCut,a,b,c,canRefine,3u);
        };
        const auto cellIndex=[](int column,int row) {
            return std::size_t(row*(finest+1)+column);
        };
        constexpr int tileCells=cells*cells;
        for (int cell=0;cell<tileCells;++cell) {
            const int x=tx*cells+cell%cells,z=tz*cells+cell/cells;
            const auto detailLevel=[&](int a,int b) {
                const int level=divisions(a,b);
                // Keep the bridge pavement silhouette and railing footings identical in both LODs.
                return full || samples->lockedRim[index(a,b)]?level:std::min(level,3);
            };
            const int levels=detailLevel(x,z),step=finest/levels;
            const auto edgeStep=[&](int a,int b) {
                // Both terrain versions have the same sampled rim, including road and curb cut points.
                const bool rim=a<tx*cells || a>=(tx+1)*cells || b<tz*cells || b>=(tz+1)*cells;
                const int edge=rim?std::max(divisions(x,z),divisions(a,b)):std::max(levels,detailLevel(a,b));
                return finest/edge;
            };
            std::array<Sample,(finest+1)*(finest+1)> cellSamples;
            for (int j=0;j<=finest;j+=step) for (int i=0;i<=finest;i+=step)
                cellSamples[cellIndex(i,j)]=grid(x*finest+i,z*finest+j);
            for (int j=0;j<finest;j+=step) for (int i=0;i<finest;i+=step) {
                const int west=i==0?edgeStep(x-1,z):step,north=j+step==finest?edgeStep(x,z+1):step;
                const int east=i+step==finest?edgeStep(x+1,z):step,south=j==0?edgeStep(x,z-1):step;
                if (west==step && north==step && east==step && south==step) {
                    if (emitGeometry) {
                        const auto& p=cellSamples[cellIndex(i,j)];
                        const auto& q=cellSamples[cellIndex(i,j+step)];
                        const auto& r=cellSamples[cellIndex(i+step,j+step)];
                        const auto& s=cellSamples[cellIndex(i+step,j)];
                        triangle(p,q,r,step>=2);
                        triangle(p,r,s,step>=2);
                    }
                    continue;
                }
                std::array<Sample,4*finest> rim;
                unsigned count=0;
                const auto edge=[&](int u,int v,int ux,int vz,int increment) {
                    for (int k=0;k<step;k+=increment) {
                        const auto point=k==0?cellSamples[cellIndex(u,v)]:grid(x*finest+u+k*ux,z*finest+v+k*vz);
                        if (emitGeometry) rim[count++]=point;
                    }
                };
                edge(i,j,0,1,west); edge(i,j+step,1,0,north);
                edge(i+step,j+step,0,-1,east); edge(i+step,j,-1,0,south);
                const auto mid=grid(x*finest+i+step/2,z*finest+j+step/2);
                for (unsigned k=0;k<count;++k) triangle(mid,rim[k],rim[(k+1)%count],false);
            }
        }
        if (!emitGeometry) return tile;

        std::vector<V3> vents;
        for (const auto& repair:samples->repairs[tile.tile]) {
            // Repairs (78 m) and inlays (58 m) are both near-only. Project
            // each once, onto the final surface when the district approaches.
            if (!full) continue;
            auto& out=surfaces[repair.inlay()?StreetInlay:RoadRepair];
            const auto first=out.size();
            projectAsphaltRepair(out,surfaces[CityAsphalt],repair);
            if (!ventedCasting(repair.atlasTile)) continue;
            // A lid may straddle up to four tiles. Only the tile containing
            // its centre owns the plume, independent of tile loading order.
            const auto p=(repair.low+repair.high)*.5f;
            if (tx!=tileAt(p.x,x0,cells*dx,tilesX) || tz!=tileAt(p.z,z0,cells*dz,tilesZ)) continue;
            if (auto vent=projectedManholeVent(std::span(out).subspan(first),repair))
                vents.push_back(*vent);
        }
        const auto build=[&](Finish finish) {
            auto& mesh=surfaces[finish];
            if (mesh.empty()) return;
            auto [low,high]=Art::limits(mesh);
            auto indexed=mesh.size()>=96u?gfx::indexTriangleSoup(mesh):gfx::IndexedTriangles{};
            tile.surfaces.push_back({finish,std::move(mesh),{},std::move(indexed),{},low,high,{}});
            if (finish==StreetInlay) tile.surfaces.back().manholeVents=std::move(vents);
            if (finish!=soil || !refinedSoil) return;
            auto& surface=tile.surfaces.back();
            const auto [fineLow,fineHigh]=Art::limits(fineTerrain);
            surface.low.y=std::min(low.y,fineLow.y);
            surface.high.y=std::max(high.y,fineHigh.y);
            surface.fineIndexed=gfx::indexTriangleSoup(fineTerrain);
            surface.fineVertices=std::move(fineTerrain);
        };
        build(soil);
        build(RoadRepair);
        for (unsigned finish=0;finish<Count;++finish)
            if (finish!=soil && finish!=RoadRepair) build(static_cast<Finish>(finish));
        return tile;
    };
    if (art.deferred) {
        const auto count=std::size_t(tilesX)*tilesZ;
        art.art.fineTerrainTiles.resize(count);
        art.terrainFallbackMeshes.resize(count);
    }
    // Neighbours share edge samples. Keep every tile private, including its
    // heights, until it reaches the front of the upload queue. This preserves
    // the serial mesh, fallback, vent and pavement publication order.
    struct Prepared {
        TerrainTile terrain;
        TileHeights heights;
        bool refine{};
    };
    const bool deferred=bool(art.deferred);
    const auto start=art.startingDistrict;
    const auto prepare=[&](int i) {
        const int tx=i%tilesX,tz=i/tilesX;
        Prepared result;
        result.heights.fill(std::numeric_limits<float>::quiet_NaN());
        if (!deferred) {
            result.terrain=tiled(tx,tz,true,&result.heights,true);
            return result;
        }
        const auto middle=center(tx*cells+cells/2,tz*cells+cells/2);
        bool refine=city.waterDistance(middle.x,middle.z)<64.f || city.sidewalkClearance(middle)<72.f;
        for (int z=tz*cells;!refine && z<(tz+1)*cells;++z)
            for (int x=tx*cells;x<(tx+1)*cells;++x)
                refine|=divisions(x,z)>3;
        // The entire starting cell is refined before the first driving frame.
        // Keep the coarse grade samples for street furniture and access paths,
        // but emit no temporary geometry that the same loading screen would retire.
        const bool fineAtStartup=refine &&
            CityVisuals::distance(CityVisuals::cellAt(middle),start)<=CityVisuals::startupRadius;
        result.refine=refine;
        result.terrain=tiled(tx,tz,!refine,&result.heights,!fineAtStartup);
        return result;
    };
    // A group is independent of the spawn except for the exact initial
    // high-detail mask. Moving the spawn invalidates only affected groups.
    const int count=tilesX*tilesZ;
    const int stride=cache.dir.empty()?1:terrain_cache::groupSize;
    std::atomic_uint reused{};
    const auto prepareGroup=[&](int first) {
        const int size=std::min(stride,count-first);
        unsigned mask=0;
        for (int j=0;j<size;++j) {
            const int tx=(first+j)%tilesX,tz=(first+j)/tilesX;
            const auto p=center(tx*cells+cells/2,tz*cells+cells/2);
            if (CityVisuals::distance(CityVisuals::cellAt(p),start)<=CityVisuals::startupRadius)
                mask|=1u<<j;
        }
        return cache.group<Prepared>(first,size,mask,prepare,reused);
    };
    // Destroy the pool (and join its jobs) before prepare's captures on cancel.
    const auto cpus=rf::availableHardwareThreads();
    const unsigned lanes=cpus>=4?std::min(6u,cpus-2u):0u;
    std::unique_ptr<rf::Jobs> pool;
    if (lanes) {
        try { pool=std::make_unique<rf::Jobs>(lanes); }
        catch (const std::system_error&) {} // Use the same serial path on thread exhaustion.
    }
    using Group=std::vector<Prepared>;
    const int groups=(count+stride-1)/stride;
    std::vector<std::future<Group>> ahead(pool?(stride==1?2*lanes:lanes+1):0);
    int queued=0;
    for (int group=0;group<groups;++group) {
        while (pool && queued<groups && queued-group<int(ahead.size())) {
            ahead[queued%ahead.size()]=pool->submit([&prepareGroup,first=queued*stride]{return prepareGroup(first);});
            ++queued;
        }
        auto current=pool?ahead[group%ahead.size()].get():prepareGroup(group*stride);
        // Share one owner wakeup across consecutive small base tiles. Keep the
        // existing byte and upload ceilings, even for the final partial group.
        std::array<std::size_t,terrain_cache::groupSize+1> starts{};
        for (std::size_t first=0;first<current.size();) {
            if (art.loadHeartbeat) art.loadHeartbeat();
            std::size_t end=first, corners=0, uploads=0;
            while (end<current.size()) {
                std::size_t n=0, passes=0;
                for (const auto& s:current[end].terrain.surfaces) {
                    n+=s.vertices.size()+s.fineVertices.size();
                    passes+=1u+unsigned(!s.fineVertices.empty());
                }
                if (end>first && (corners+n>12288u || uploads+passes>16u)) break;
                corners+=n;
                uploads+=passes;
                ++end;
            }
            // An oversized tile yields between individual surfaces as before.
            art.publishMeshes(corners<=12288u?uploads:0u,[&] {
                for (auto k=first;k<end;++k) {
                    starts[k]=art.art.batches.size();
                    for (auto& surface:current[k].terrain.surfaces) uploadTerrainSurface(art,surface);
                }
                starts[end]=art.art.batches.size();
            });
            for (auto k=first;k<end;++k) {
                const auto& item=current[k];
                const int i=group*stride+int(k),tx=i%tilesX,tz=i/tilesX;
                for (int z=0;z<sideSamples;++z) for (int x=0;x<sideSamples;++x) {
                    const float h=item.heights[std::size_t(z)*sideSamples+x];
                    if (!std::isnan(h)) paving.at(tx*cells*finest+x,tz*cells*finest+z)=h;
                }
                if (!item.refine) continue;
                const auto middle=center(tx*cells+cells/2,tz*cells+cells/2);
                const unsigned tile=unsigned(i);
                for (auto batch=starts[k];batch<starts[k+1];++batch) {
                    auto& fallback=art.art.batches[batch];
                    fallback.terrainFallbackTile=tile+1u;
                    art.terrainFallbackMeshes[tile].push_back(fallback.mesh);
                }
                art.deferred->addTerrain(middle,[tiled,tx,tz] {
                    return tiled(tx,tz,true,nullptr,true);
                });
            }
            first=end;
        }
    }
    if (!cache.dir.empty())
        std::fprintf(stderr,"Apex Relay terrain  %u/%d startup tiles reused from disk\n",reused.load(),count);
}

} // namespace relay::scenery

