#include "terrain.hpp"
#include "city_queue.hpp"
#include "road_surface.hpp"
#include "roads.hpp"

#include <algorithm>
#include <limits>
#include <memory>
#include <frontier/jobs.hpp>

namespace relay::scenery {

void terrain(Art& art,const CityLayout& city) {
    constexpr int cells=6,finest=6;
    constexpr float tileMetres=108.f;
    constexpr float skirt=174.f;
    const auto& bounds=city.bounds();
    const float x0=bounds.lo.x-skirt,z0=bounds.lo.z-skirt;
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
        float polished{},rural{},kerbRelief{},bridgeEdge{};
        const CityStreet* bridge{};
    };
    struct CachedSample { Sample point; int row=-1; };
    constexpr int stripRows=cells*finest+1;
    struct TileSamples {
        std::vector<unsigned char> resolution;
        std::vector<unsigned char> bridge;
        std::vector<CachedSample> strip;
        std::vector<std::vector<AsphaltRepair>> repairs;
    };
    auto samples=std::make_shared<TileSamples>();
    auto& resolution=samples->resolution;
    resolution.assign(std::size_t(nx)*nz,1);
    samples->bridge.resize(resolution.size());
    samples->strip.resize(std::size_t(paving.width)*stripRows);
    samples->repairs.resize(std::size_t(tilesX)*tilesZ);
    const auto tileIndex=[tilesX](int x,int z) { return std::size_t(z)*tilesX+x; };
    const auto tileAt=[](float p,float origin,float span,int count) {
        return std::clamp(int(std::floor((p-origin)/span)),0,count-1);
    };
    for (const auto& repair:planAsphaltRepairs(city)) {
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
            if (g.verge<diagonal+2.6f || g.driveway) {
                resolution[cell]=finest;
                samples->bridge[cell]=g.kind==StreetKind::Bridge;
            } else if (city.waterDistance(p.x,p.z)<diagonal+16.f) resolution[cell]=3;
        }
    };
    const auto workers=std::min(3u,rf::availableHardwareThreads()-1u);
    if (workers) rf::Jobs(workers).parallelFor(std::size_t(nz),24u,classifyTerrain);
    else classifyTerrain(0,std::size_t(nz));
    const auto divisions=[samples,index,nx,nz](int x,int z) {
        return int(samples->resolution[index(std::clamp(x,0,nx-1),std::clamp(z,0,nz-1))]);
    };
    std::vector<const CityStreet*> bridges;
    for (const auto& street:city.streets())
        if (street.kind==StreetKind::Bridge) bridges.push_back(&street);
    struct TileProgress {
        std::vector<const CityStreet*> localBridges;
        Mesh fineTerrain;
        int nextCell{};
        bool refinedSoil{};
    };
    const auto tiled=[&art,&city,&paving,samples,center,divisions,index,tileIndex,bridges,x0,z0,dx,dz]
                     (int tx,int tz,bool full,bool recordPaving,bool emitGeometry,TileProgress& progress,int cellBudget) {
        auto& strip=samples->strip;
        const auto mid=center(tx*cells+cells/2,tz*cells+cells/2);
        const auto& localBridges=progress.localBridges;
        if (!progress.nextCell) {
            const float reach=std::hypot(dx,dz)*float(cells)*.5f;
            for (const auto* bridge:bridges) {
                const float station=std::clamp(bridge->project(mid).along,0.f,bridge->length);
                if (rf::flatDistance(mid,bridge->at(station))<reach+bridge->halfWidth+bridge->sidewalk+.85f)
                    progress.localBridges.push_back(bridge);
            }
        }
        const auto sample=[&](float x,float z) {
            const auto g=city.paving(x,z);
            constexpr float normalStep=.75f;
            const V3 normal=rf::normalized({city.elevation(x-normalStep,z)-city.elevation(x+normalStep,z),
                2.f*normalStep,city.elevation(x,z-normalStep)-city.elevation(x,z+normalStep)});
            Sample result{{x,g.elevation+.012f,z},normal,g.road,g.verge,g.kerb};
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
                }
            }
            return result;
        };
        const auto grid=[&](int x,int z) {
            auto& cached=strip[std::size_t(z%stripRows)*paving.width+x];
            if (cached.row!=z)
                cached={sample(x0+float(x)*dx/finest,z0+float(z)*dz/finest),z};
            if (recordPaving) paving.at(x,z)=cached.point.p.y-.012f;
            return cached.point;
        };
        const auto interpolate=[](const Sample& a,const Sample& b,float t) {
            const auto* bridge=a.bridge && b.bridge?(t<.5f?a.bridge:b.bridge):(a.bridge?a.bridge:b.bridge);
            return Sample{rf::mix(a.p,b.p,t),rf::normalized(rf::mix(a.normal,b.normal,t)),
                rf::mix(a.road,b.road,t),rf::mix(a.verge,b.verge,t),rf::mix(a.kerb,b.kerb,t),
                rf::mix(a.polished,b.polished,t),rf::mix(a.rural,b.rural,t),0.f,
                rf::mix(a.bridgeEdge,b.bridgeEdge,t),bridge};
        };
        struct Polygon {
            std::array<Sample,10> points{};
            unsigned count{};
        };
        const auto clip=[&](const Polygon& input,float Sample::*edge,float boundary,bool inner) {
            Polygon output;
            if (!input.count) return output;
            auto last=input.points[input.count-1];
            float previous=last.*edge-boundary;
            for (unsigned i=0;i<input.count;++i) {
                const auto next=input.points[i];
                const float current=next.*edge-boundary;
                // Both faces and adjoining tiles use the same edge order for the cut point.
                if ((previous<0.f && current>0.f) || (previous>0.f && current<0.f))
                    output.points[output.count++]=previous<current?interpolate(last,next,previous/(previous-current)):
                        interpolate(next,last,current/(current-previous));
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
                    s.p.y=rf::mix(s.p.y,level(station)+.012f+s.kerbRelief,weight);
                    const float slope=level(station+.5f)-level(station-.5f);
                    const float crossfall=city.streetElevation(bridge,station,offset+.5f)-
                        city.streetElevation(bridge,station,offset-.5f);
                    const V3 up{0,1,0};
                    const auto deckNormal=rf::normalized(up-bridge.heading(station,true)*slope-bridge.lateral(station)*crossfall);
                    const float kerb=1.f-smooth(edge/.09f)*smooth((.59f-edge)/.12f);
                    s.normal=rf::normalized(rf::mix(s.normal,deckNormal,weight*kerb));
                }
            }
            const float x=s.p.x,z=s.p.z;
            if (finish==CityAsphalt) {
                const auto uv=asphaltUV(s.p);
                const float shoulder=1.f-smooth(-s.road/2.6f);
                const float drainage=(1.f-smooth(-s.road/.95f))*smooth(-s.kerb/.36f)*(1.f-.92f*s.rural);
                return gfx::Vertex{s.p,s.normal,asphaltFinish(s.p,s.polished,shoulder,s.rural,drainage),uv.x,uv.z};
            }
            const float broad=pattern(x*.0023f,z*.0023f,11,2143);
            Color color;
            float uv=1.f/3.45f;
            if (ground) {
                constexpr std::array<V3,4> colors{{{.41f,.54f,.297f},{.37f,.39f,.35f},{.48f,.48f,.40f},{.50f,.57f,.278f}}};
                const float shade=.83f+.22f*broad+.15f*pattern(x*.0027f,z*.0027f,33,4119);
                const float shore=city.waterDistance(x,z);
                const float wet=1.f-smooth((shore+.5f)/11.f);
                const auto use=city.landUse(s.p);
                V3 tint=rf::mix(colors[unsigned(use)],{.33f,.30f,.235f},wet*.83f);
                if ((use==LandUse::City || use==LandUse::Civic) && shore>3.f && shore<70.f) {
                    const float park=smooth((shore-3.f)/9.f)*(1.f-smooth((shore-44.f)/26.f))*
                        (.58f+.42f*smooth((city.urbanDensity(s.p)-.15f)/.43f));
                    tint=rf::mix(tint,{.29f,.62f,.255f},park);
                }
                color={tint.x*shade,tint.y*shade,tint.z*shade,1};
                uv=.10f;
            } else if (finish==GravelShoulder) color={.78f,.70f,.62f,1};
            else if (finish==FoundryKerb) {
                // The raised arris stays cleaner while the street-facing foot gathers spray and grit.
                const float foot=1.f-smooth(s.road/.105f);
                const float tint=.84f+.071f*(broad-.5f)-.15f*foot;
                color={tint,tint*(.985f-.031f*foot),tint*(.934f-.066f*foot),1};
            }
            else {
                const float shade=.79f+broad*.125f+.10f*pattern(x*.0051f,z*.0051f,39,6061);
                const float dirt=(1.f-smooth((s.road-.55f)/1.20f))*pattern(x*.041f,z*.041f,9,3721);
                color={shade*(1.f-.041f*dirt),shade*(.992f-.052f*dirt),shade*(.945f-.079f*dirt),1};
                uv=1.f/2.8f;
            }
            return gfx::Vertex{s.p,s.normal,color,x*uv,z*uv};
        };
        const float shore=city.waterDistance(mid.x,mid.z);
        const auto use=city.landUse(mid);
        const auto soil=shore<11.f?ShoreSoil:use==LandUse::Orchard?OrchardSoil:
            use==LandUse::Meadow?MeadowSoil:Ground;
        const bool urban=use==LandUse::City || use==LandUse::Civic;
        const bool terrainLod=full && (shore<64.f || (urban && city.sidewalkClearance(mid)<72.f));
        auto& fineTerrain=progress.fineTerrain;
        auto& refinedSoil=progress.refinedSoil;
        const auto triangle=[&](const Sample& a,const Sample& b,const Sample& c,bool canRefine) {
            const auto mid=(a.p+b.p+c.p)/3.f;
            const auto emit=[&](Finish finish,const Polygon& poly,bool refine=false,const CityPaving* curbFrame=nullptr) {
                if (poly.count<3) return;
                auto& coarse=art.bucket[finish].vertices;
                const bool ground=finish==soil;
                const auto surface=[&](const Sample& sample) {
                    auto point=vertex(sample,finish,ground);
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
                    if (rf::length(rf::cross(previous.p-first.p,next.p-first.p))>1.e-5f) {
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
            const auto classify=[&](const Polygon& face) {
                if (face.count<3) return;
                const auto points=std::span(face.points).first(face.count);
                if (std::ranges::all_of(points,[](const Sample& p){return p.verge>=0.f;})) {
                    emit(soil,face,canRefine);
                    return;
                }
                if (std::ranges::all_of(points,[](const Sample& p){return p.road<=0.f;})) {
                    emit(CityAsphalt,face);
                    return;
                }
                emit(CityAsphalt,clip(face,&Sample::road,0.f,true));
                const auto outside=clip(face,&Sample::road,0.f,false);
                emit(soil,clip(outside,&Sample::verge,0.f,false));
                const auto apron=clip(outside,&Sample::verge,0.f,true);
                if (apron.count<3) return;
                const auto g=city.paving(mid.x,mid.z);
                if (g.circuit) {
                    emit(CircuitApron,apron);
                } else if (g.kind==StreetKind::Orchard && !g.driveway) {
                    emit(GravelShoulder,apron);
                } else {
                    const auto curb=clip(apron,&Sample::kerb,0.f,true);
                    emit(CityWalk,clip(apron,&Sample::kerb,0.f,false),false,&g);
                    // Build the bevel, crown and back slope from the same clipped boundary as the road.
                    constexpr float bevel=.052f,back=.19f;
                    const V3 ab=b.p-a.p,ac=c.p-a.p;
                    const float determinant=ab.x*ac.z-ab.z*ac.x;
                    if (curb.count<3 || std::abs(determinant)<1.e-6f) return;
                    const V3 across=rf::normalized(V3{((b.road-a.road)*ac.z-(c.road-a.road)*ab.z)/determinant,0,
                        (ab.x*(c.road-a.road)-ac.x*(b.road-a.road))/determinant});
                    const auto profile=[&](Polygon band,float from,float to,float heightFrom,float heightTo) {
                        for (unsigned i=0;i<band.count;++i) {
                            auto& p=band.points[i];
                            const float presence=rf::clamp(-p.kerb/.17f)*rf::clamp(-p.verge/.11f);
                            const float rise=(heightTo-heightFrom)/(to-from)*presence;
                            p.kerbRelief=presence*rf::mix(heightFrom,heightTo,rf::clamp((p.road-from)/(to-from)));
                            p.p.y+=p.kerbRelief;
                            p.normal=rf::normalized(p.normal-across*rise);
                        }
                        emit(FoundryKerb,band);
                    };
                    const auto rear=clip(curb,&Sample::road,bevel,false);
                    profile(clip(curb,&Sample::road,bevel,true),0.f,bevel,0.f,.071f);
                    profile(clip(rear,&Sample::road,back,true),bevel,back,.071f,.066f);
                    profile(clip(rear,&Sample::road,back,false),back,.57f,.066f,0.f);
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
        const auto cellIndex=[](int column,int row) {
            return std::size_t(row*(finest+1)+column);
        };
        constexpr int tileCells=cells*cells;
        const int first=progress.nextCell,end=std::min(first+cellBudget,tileCells);
        for (int cell=first;cell<end;++cell) {
            const int x=tx*cells+cell%cells,z=tz*cells+cell/cells;
            const auto detailLevel=[&](int a,int b) {
                const int level=divisions(a,b);
                // Keep the bridge pavement silhouette and railing footings identical in both LODs.
                return full || samples->bridge[index(a,b)]?level:std::min(level,3);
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
        progress.nextCell=end;
        if (!emitGeometry) return true;
        // Keep the material buckets together until the whole replacement tile can be published.
        // In driving, give the final indexing and uploads their own scheduler step.
        if (cellBudget<tileCells && first<tileCells) return false;
        auto& ground=art.bucket[soil].vertices;
        if (!ground.empty()) {
            auto [lo,hi]=Art::limits(ground);
            if (refinedSoil) {
                const auto [fineLo,fineHi]=Art::limits(fineTerrain);
                lo.y=std::min(lo.y,fineLo.y); hi.y=std::max(hi.y,fineHi.y);
            }
            art.upload(ground,soil,SceneryLayer::Main,lo,hi,true);
            if (refinedSoil) {
                auto& batch=art.art.batches.back();
                batch.coarse=batch.mesh;
                auto indexed=gfx::indexTriangleSoup(fineTerrain);
                const auto indexedBytes=indexed.vertices.size()*sizeof(gfx::Vertex)+indexed.indices.size()*sizeof(unsigned);
                batch.mesh=art.uploadToRenderer([&](auto& renderer) {
                    return indexedBytes<fineTerrain.size()*sizeof(gfx::Vertex)?
                        renderer.stageIndexedMesh(std::move(indexed.vertices),std::move(indexed.indices)):
                        renderer.stageMesh(std::move(fineTerrain));
                });
                batch.streamed=true;
            }
        }
        const auto& pavement=art.bucket[CityAsphalt].vertices;
        Mesh repairs;
        for (const auto& repair:samples->repairs[tileIndex(tx,tz)])
            projectAsphaltRepair(repairs,pavement,repair);
        if (!repairs.empty()) {
            const auto [low,high]=Art::limits(repairs);
            art.upload(repairs,RoadRepair,SceneryLayer::SurfaceDetail,low,high);
        }
        art.flush(SceneryLayer::Main,true);
        return true;
    };
    if (art.deferred) {
        const auto count=std::size_t(tilesX)*tilesZ;
        art.art.fineTerrainTiles.resize(count);
        art.terrainFallbackMeshes.resize(count);
    }
    for (int tz=0;tz<tilesZ;++tz) for (int tx=0;tx<tilesX;++tx) {
        TileProgress progress;
        if (!art.deferred) {
            tiled(tx,tz,true,true,true,progress,cells*cells);
            continue;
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
            CityVisuals::distance(CityVisuals::cellAt(middle),art.startingDistrict)<=CityVisuals::startupRadius;
        const auto first=art.art.batches.size();
        tiled(tx,tz,!refine,true,!fineAtStartup,progress,cells*cells);
        if (!refine) continue;
        const unsigned tile=unsigned(tz*tilesX+tx);
        for (auto i=first;i<art.art.batches.size();++i) {
            auto& fallback=art.art.batches[i];
            fallback.terrainFallbackTile=tile+1u;
            art.terrainFallbackMeshes[tile].push_back(fallback.mesh);
        }
        art.deferred->addSteps(middle,[tiled,&art,tx,tz,tile,progress=TileProgress{}](bool loading) mutable {
            if (!tiled(tx,tz,true,false,true,progress,loading?cells*cells:2)) return false;
            art.builtTerrainTiles.push_back(tile);
            return true;
        },true);
    }
}

} // namespace relay::scenery
