#include "roads.hpp"
#include "vegetation.hpp"
#include "city_queue.hpp"
#include "building_design.hpp"
#include "furniture.hpp"
#include "props.hpp"
#include "signs.hpp"

#include <cstdio>

namespace relay::scenery {

gfx::Vertex surfaceVertex(V3 p,Color color,float uv) {
    return {p,{0,1,0},color,p.x*uv,p.z*uv};
}

// Glassport uses right-hand traffic. Offsets are measured from each street's surveyed centreline.

void foundryBridgeArches(Art& art,const CityLayout& city,const CityStreet& bridge,float first,float last) {
    float begin=last,end=first;
    for (float s=first;s<=last;s+=1.5f) {
        const V3 point=bridge.at(s);
        if (city.waterDistance(point.x,point.z)>-1.5f) continue;
        begin=std::min(begin,s);
        end=s;
    }
    if (end-begin<17.f) return;
    begin=std::max(first,begin-4.7f);
    end=std::min(last,end+4.7f);
    const float span=end-begin;
    const float rise=std::clamp(span*.145f,5.3f,13.4f);
    const unsigned stations=std::max(12u,unsigned(std::ceil(span/4.6f)));
    const V3 up{0,1,0};
    constexpr Color steel{.90f,1.f,1.f,1}, shade{.73f,.83f,.89f,1}, bolt{.65f,.72f,.73f,1};
    for (float side:{-1.f,1.f}) {
        const float offset=side*(bridge.halfWidth+bridge.sidewalk+.49f);
        const auto deck=[&](float station) {
            auto position=bridge.at(station,offset);
            position.y=city.streetElevation(bridge,station,offset);
            return position;
        };
        const auto deckBracket=[&](float station) {
            // Tie the outboard box girder into the deck below the existing sidewalk.
            const V3 foot=deck(station)-up*.35f;
            const V3 inward=bridge.lateral(station)*(-side);
            art.beam(BridgeSteel,foot+inward*1.03f,foot,.21f,.29f,shade);
            art.beam(WeatheredMetal,foot+inward*.75f-up*.27f,foot,.105f,.122f,bolt);
        };
        const auto rib=[&](float t) {
            return deck(rf::mix(begin,end,t))+up*(.64f+4.f*rise*t*(1.f-t));
        };
        const auto direction=[&](float t) {
            return rf::normalized(rib(std::min(1.f,t+.002f))-rib(std::max(0.f,t-.002f)));
        };
        const auto section=[&](float t) {
            const V3 origin=rib(t),tangent=direction(t);
            const V3 across=rf::normalized(rf::cross(up,tangent))*.232f;
            const V3 normal=rf::normalized(rf::cross(tangent,across))*.326f;
            return std::array{origin-across-normal,origin+across-normal,origin+across+normal,origin-across+normal};
        };
        auto previous=section(0.f);
        auto& plate=art.bucket[BridgeSteel];
        plate.quad(previous[0],previous[1],previous[2],previous[3],shade,direction(0.f)*-1.f);
        for (unsigned i=1;i<=stations;++i) {
            const float t=float(i)/float(stations),prior=float(i-1)/float(stations);
            const auto corners=section(t);
            for (unsigned j=0;j<corners.size();++j) {
                const auto k=(j+1u)%corners.size();
                const V3 normal=(previous[j]+previous[k]+corners[j]+corners[k])*.25f-(rib(t)+rib(prior))*.5f;
                plate.quad(previous[j],corners[j],corners[k],previous[k],j==0u?shade:steel,normal);
            }
            const V3 a=deck(rf::mix(begin,end,prior)),b=deck(rf::mix(begin,end,t));
            art.beam(BridgeSteel,a-up*.36f,b-up*.36f,.448f,.59f,shade);
            art.beam(TowerBand,a-up*.113f,b-up*.113f,.473f,.086f,bolt);
            if (i==stations) plate.quad(corners[0],corners[1],corners[2],corners[3],shade,direction(1.f));
            previous=corners;
            if (i%3u==0u || i==stations) art.flush();
        }
        for (unsigned i=1;i<10;++i) {
            const float t=float(i)*.1f,s=rf::mix(begin,end,t);
            const V3 foot=deck(s),head=rib(t),along=bridge.heading(s,true);
            const float yaw=std::atan2(along.x,along.z);
            for (float shift:{-.112f,.112f}) {
                art.beam(BridgeSteel,foot+along*shift-up*.18f,head+along*shift,.062f,.064f,steel);
                art.rounded(WeatheredMetal,foot+along*shift+up*.26f,{.132f,.55f,.112f},bolt,yaw);
            }
            art.rounded(BridgeSteel,head-up*.065f,{.50f,.53f,.425f},steel,yaw);
            deckBracket(s);
            art.flush();
        }
        for (float station:{begin,end}) {
            const auto foot=deck(station);
            const V3 along=bridge.heading(station,true);
            const float yaw=std::atan2(along.x,along.z);
            art.rounded(BridgeSteel,foot+up*.347f,{.697f,.79f,1.63f},steel,yaw);
            art.cube(Steel,foot-up*.04f,{.718f,.055f,1.73f},bolt,yaw);
            deckBracket(station);
            art.flush();
            for (float x:{-.238f,.238f}) for (float z:{-.656f,.656f})
                art.cyl(WeatheredMetal,foot+rf::cross(up,along)*x+along*z+up*.752f,
                    {.074f,.049f,.074f},bolt);
            art.flush(SceneryLayer::CloseDetail);
        }
    }
}

void curbInlet(Art& a,const CityLayout& city,const CityStreet& street,float station,float side) {
    const float edge=street.halfWidth;
    const auto at=[&](float along,float inset,float lift) {
        const float distance=station+along,offset=side*(edge-inset);
        auto p=street.at(distance,offset);
        p.y=(street.kind==StreetKind::Bridge?bridgePavementHeight(a,city,street,distance,offset):
            a.pavingGrid.elevation(city,p))+lift;
        return p;
    };
    constexpr Color iron{.58f,.59f,.57f,1},arris{.81f,.78f,.71f,1},recess{.14f,.15f,.15f,1};
    const auto strip=[&](Finish finish,float start,float end,float left,float right,float lift,Color color) {
        a.bucket[finish].smoothQuad(surfaceVertex(at(start,left,lift),color,.98f),
            surfaceVertex(at(end,left,lift),color,.98f),surfaceVertex(at(end,right,lift),color,.98f),
            surfaceVertex(at(start,right,lift),color,.98f));
    };
    // The sealant, casting and polished ribs step up only a few millimetres from their recess.
    strip(Tar,-.485f,.485f,.091f,.668f,.021f,{.65f,.61f,.54f,1});
    strip(FoundryKerb,-.46f,.46f,.098f,.647f,.024f,{.58f,.59f,.55f,1});
    strip(Charcoal,-.388f,.388f,.153f,.585f,.026f,recess);
    for (float x:{-.420f,.392f})
        strip(CastIron,x,x+.033f,.139f,.603f,.034f,arris);
    for (float inset:{.129f,.578f})
        strip(CastIron,-.424f,.425f,inset,inset+.032f,.034f,iron);
    auto& grating=a.bucket[CastIron];
    for (int bar=-4;bar<=4;++bar) {
        const float from=float(bar)*.079f;
        const V3 low=at(from-.034f,.154f,.028f),high=at(from+.050f,.576f,.028f);
        // Thin beveled ribs sit on the inset frame and follow the street crown.
        grating.quad(low,low+V3{0,.006f,0},high+V3{0,.006f,0},high,iron,street.heading(station,true)*-1.f);
        grating.quad(low+V3{0,.006f,0},at(from-.009f,.154f,.034f),
            at(from+.075f,.576f,.034f),high+V3{0,.006f,0},arris,{0,1,0});
    }
}

void utilityCovers(Art& art,const CityLayout& city) {
    const V3 up{0,1,0};
    for (unsigned id=0;id<city.streets().size();++id) {
        const auto& road=city.streets()[id];
        const bool avenue=road.kind==StreetKind::Avenue;
        if ((!avenue && road.kind!=StreetKind::Local) || road.rampDirection || road.length<52.f ||
            id%(avenue?2u:5u)!=0u) continue;
        const float first=city.junctions()[road.junctions[0]].radius+11.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-11.f;
        if (last-first<12.f) continue;
        const unsigned seed=id*11491u+9u;
        const float station=rf::mix(first,last,rf::mix(.27f,.73f,random01(seed)));
        const float side=seed%2u?1.f:-1.f;
        const float lateral=road.laneCenter(side>0.f,0)+side*.36f;
        if (!markingAreaFits(city,id,station-.67f,station+.67f,lateral-.68f,lateral+.68f)) continue;
        const auto center=road.at(station,lateral);
        if (city.landUse(center)!=LandUse::City || city.highway().reserves(center,.72f)) continue;
        const auto direction=road.heading(station,true),right=road.lateral(station);
        const auto surface=[&](V3 p,float lift) {
            p.y=art.pavingGrid.elevation(city,p)+lift;
            return p;
        };
        const auto point=[&](float angle,float radius,float lift) {
            return surface(center+direction*(std::cos(angle)*radius)+right*(std::sin(angle)*radius),lift);
        };
        constexpr unsigned sides=16;
        const Color iron{.66f,.66f,.62f,1},rim{.87f,.82f,.72f,1},seal{.48f,.44f,.38f,1};
        const float profile=random01(seed+71u)*rf::pi;
        const V3 hub=surface(center,.036f);
        for (unsigned i=0;i<sides;++i) {
            const auto angle=[&](unsigned edge) { return profile+2.f*rf::pi*float(edge%sides)/float(sides); };
            const float a=angle(i),b=angle(i+1u);
            const float outer=.48f+.062f*random01(seed+i*113u);
            const float next=.48f+.062f*random01(seed+((i+1u)%sides)*113u);
            art.bucket[Tar].quad(point(a,outer,.020f),point(b,next,.020f),point(b,.375f,.025f),point(a,.375f,.025f),seal,up);
            art.bucket[CastIron].quad(point(a,.375f,.025f),point(b,.375f,.025f),point(b,.328f,.036f),point(a,.328f,.036f),
                colored(rim,.80f+.21f*random01(seed+i*163u)),up);
            art.bucket[CastIron].triangle(hub,point(a,.328f,.036f),point(b,.328f,.036f),
                colored(iron,.97f+.06f*random01(seed+i*19u)),up);
        }
        for (const float end:{-.229f,.229f}) {
            const auto hole=surface(center+direction*end,.038f);
            art.bucket[Charcoal].quad(hole-right*.046f-direction*.012f,hole+right*.046f-direction*.012f,
                hole+right*.046f+direction*.012f,hole-right*.046f+direction*.012f,{.52f,.49f,.43f,1},up);
        }
        ++art.art.utilityCovers;
        art.flush(SceneryLayer::SurfaceDetail);
    }
}

void bridgeJoint(Art& a,const CityLayout& city,const CityStreet& street,float station) {
    const auto at=[&](float across,float offset,float lift) {
        auto p=street.at(station+offset,across);
        p.y=bridgePavementHeight(a,city,street,station+offset,across)+lift;
        return p;
    };
    constexpr Color zinc{.65f,.72f,.76f,1},seal{.36f,.41f,.44f,1};
    const float reach=street.halfWidth-.12f;
    const auto strip=[&](Finish slot,float left,float right,float near,float far,float lift,Color color) {
        a.bucket[slot].quad(at(left,near,lift),at(right,near,lift),
            at(right,far,lift),at(left,far,lift),color,{0,1,0});
    };
    const unsigned sections=unsigned(std::ceil(2.f*reach/1.1f));
    for (unsigned i=0;i<sections;++i) {
        const float left=rf::mix(-reach,reach,float(i)/sections),right=rf::mix(-reach,reach,float(i+1u)/sections);
        strip(CastIron,left,right,-.164f,.164f,.034f,zinc);
        for (float seam:{-.112f,.112f})
            strip(WeatheredMetal,left,right,seam-.027f,seam+.027f,.040f,zinc);
        strip(Charcoal,left,right,-.055f,.055f,.041f,seal);
        const float center=(left+right)*.5f;
        for (float seam:{-.108f,.108f})
            strip(Charcoal,center-.021f,center+.021f,seam-.016f,seam+.016f,.042f,seal);
    }
    for (float sign:{-1.f,1.f}) {
        const auto edge=at(sign*(street.halfWidth+street.sidewalk*.59f),0.f,.043f);
        const float yaw=std::atan2(street.direction.x,street.direction.z);
        a.cube(WeatheredMetal,edge,{street.sidewalk*.80f,.030f,.251f},zinc,yaw);
        a.cube(Charcoal,edge+V3{0,.017f,0},{street.sidewalk*.80f,.011f,.057f},seal,yaw);
    }
}

bool streetFixtureFits(const Art& a,const CityLayout& city,V3 center,float radius);

void sidewalkFixture(Art& art,const CityLayout& city,const CityStreet& street,float station,float side,unsigned type) {
    const float width=street.vergeWidth(station,side);
    if (width<3.12f) return;
    const float offset=side*(street.halfWidth+width-.66f);
    const auto at=[&](float along,float across) { return street.at(station+along,offset+side*across); };
    for (float along:{-1.42f,0.f,1.42f}) for (float across:{-.58f,.52f}) {
        const auto p=at(along,across);
        if (city.roadClearance(p)<1.9f || city.sidewalkClearance(p)>-.10f ||
            !streetFixtureFits(art,city,p,.24f)) return;
    }
    V3 p=at(0.f,0.f);
    p.y=art.pavingGrid.elevation(city,p)+.012f;
    const auto tangent=street.tangent(station),normal=street.lateral(station)*side;
    const float yaw=std::atan2(tangent.x,tangent.z);
    const auto point=[&](float along,float lateral,float height) { return p+tangent*along+normal*lateral+V3{0,height,0}; };
    const Color zinc{.54f,.66f,.69f,1}, graphite{.33f,.38f,.37f,1};
    if (type==0u) {
        // Three inverted-U cycle stands with curved returns and separate base plates.
        if (!art.cycleStand[0].mesh.value) {
            MeshBuilder rails,feet;
            const auto part=[&](Finish finish,const Mesh& vertices) {
                const auto indexed=gfx::indexTriangleSoup(vertices);
                const auto id=art.uploadToRenderer([&](auto& renderer) {
                    return renderer.createIndexedMesh(indexed.vertices,indexed.indices);
                });
                const auto [low,high]=Art::limits(vertices);
                return StaticBatch{id,art.finish[finish],(low+high)*.5f,(high-low)*.5f,{},
                    145.f,SceneryLayer::ArchitectureDetail};
            };
            const auto at=[](float along,float height) { return V3{0,height,along}; };
            for (float offset:{-.84f,0.f,.84f}) {
                rails.add(gfx::makeTube(std::array{at(offset-.26f,0.f),at(offset-.26f,.61f),
                    at(offset-.21f,.74f),at(offset+.21f,.74f),at(offset+.26f,.61f),
                    at(offset+.26f,0.f)},.032f,10),Mat4::identity(),zinc);
                for (float end:{-.26f,.26f})
                    feet.box(art.box,at(offset+end,.027f),{.14f,.041f,.13f},graphite);
            }
            art.cycleStand={part(WeatheredMetal,rails.vertices),part(CastIron,feet.vertices)};
        }
        const auto transform=objectBasis(p,yaw);
        const float cosine=std::abs(std::cos(yaw)),sine=std::abs(std::sin(yaw));
        for (auto part:art.cycleStand) {
            part.model=transform;
            part.center=rf::transformPoint(transform,part.center);
            const auto e=part.halfExtent;
            part.halfExtent={e.x*cosine+e.z*sine,e.y,e.x*sine+e.z*cosine};
            art.art.batches.push_back(std::move(part));
        }
        art.obstacle(point(0,0,.38f),{.074f,.76f,2.25f},yaw);
    } else if (type==1u) {
        // Raised rain garden with a recessed planting bed and a granite coping.
        art.rounded(BoardConcrete,point(0,0,.22f),{.88f,.45f,2.42f},{.65f,.64f,.60f,1},yaw);
        art.cube(OrchardSoil,point(0,0,.458f),{.76f,.071f,2.25f},{.41f,.42f,.31f,1},yaw);
        for (float side:{-.42f,.42f})
            art.cube(FoundryStone,point(0,side,.478f),{.115f,.060f,2.40f},zinc,yaw);
        for (float end:{-1.145f,1.145f})
            art.cube(FoundryStone,point(end,0,.478f),{.74f,.06f,.11f},zinc,yaw);
        for (unsigned i=0;i<7;++i) {
            const float along=-.92f+float(i)*.304f;
            art.rounded(Foliage,point(along,(i%2u?-.13f:.13f),.60f+random01(i*47u)*.10f),
                {.29f,.34f,.32f},{.43f,.57f,.34f,1},yaw);
        }
        const unsigned seed=street.junctions[0]*31469u+unsigned(station*67.f);
        const auto flowers=[&art,p,tangent,normal,seed] {
            for (const float border:{-.265f,.265f})
                plantedFlowers(art,p+normal*border+V3{0,.489f,0},tangent,1.96f,.13f,seed+unsigned(border>0.f),13);
        };
        if (art.deferred) art.deferred->add(p,[&art,flowers] {
            flowers();
            art.flush(SceneryLayer::ArchitectureDetail);
        });
        else flowers();
        art.obstacle(point(0,0,.25f),{.88f,.50f,2.42f},yaw);
    } else {
        // Recessed utility chamber with a frame, checker plate and lifting eyes.
        art.cube(FoundryStone,point(0,0,.020f),{.86f,.046f,1.37f},{.70f,.69f,.63f,1},yaw);
        art.cube(CastIron,point(0,0,.051f),{.73f,.028f,1.22f},graphite,yaw);
        for (float x:{-.254f,.254f}) for (float z:{-.39f,.39f})
            art.cyl(Steel,point(z,x,.067f),{.048f,.018f,.048f},zinc);
        art.cube(WeatheredMetal,point(0,0,.068f),{.71f,.015f,.034f},zinc,yaw);
    }
    ++art.art.streetFixtures;
    art.flush(SceneryLayer::ArchitectureDetail);
}

StreetLampMeshes streetLampMeshes(Art& art) {
    StreetLampMeshes models;
    for (bool broad:{false,true}) for (float side:{-1.f,1.f}) {
        const auto first=art.art.batches.size();
        const V3 across{-side,0,0},tangent{0,0,1},post{0,broad?7.75f:6.65f,0};
        const auto head=post-across*(broad?1.87f:1.28f)+V3{0,.17f,0};
        const float housingLength=broad?.95f:.70f;
        const auto uploadParts=[&](SceneryLayer layer) {
            for (unsigned finish=0;finish<art.bucket.size();++finish) {
                auto& vertices=art.bucket[finish].vertices;
                if (vertices.empty()) continue;
                const auto [lo,hi]=Art::limits(vertices);
                art.upload(vertices,finish,layer,lo,hi);
            }
        };
        art.rounded(Cement,{0,.11f,0},{.42f,.24f,.43f},{.69f,.69f,.64f,1});
        art.beam(WeatheredMetal,{},post-V3{0,.38f,0},.122f,.127f,{.55f,.61f,.63f,1});
        const std::array arm{post-V3{0,.42f,0},post+V3{0,.04f,0}-across*.16f,
            head+across*.38f+V3{0,.11f,0},head};
        art.pipe(WeatheredMetal,arm,.046f,{.63f,.69f,.71f,1});
        art.rounded(Charcoal,head,{.38f,.135f,housingLength},{.67f,.72f,.74f,1});
        art.rounded(WeatheredMetal,head+V3{0,-.071f,0},{.337f,.038f,housingLength*.92f},{.69f,.72f,.69f,1});
        art.cube(WarmDiffuser,head+V3{0,-.096f,0},{.273f,.028f,housingLength*.82f},{.95f,.96f,.93f,1});
        uploadParts(SceneryLayer::Main);
        for (float offset:{-.30f,-.15f,0.f,.15f,.30f})
            art.cube(WeatheredMetal,head+tangent*(offset*housingLength)+V3{0,.076f,0},{.33f,.027f,.027f},
                {.66f,.68f,.65f,1});
        for (float alignment:{-.27f,0.f,.27f})
            art.cube(Charcoal,head+tangent*(alignment*housingLength)-V3{0,.108f,0},{.258f,.012f,.014f},
                {.70f,.72f,.72f,1});
        const auto hatch=across*.068f+V3{0,1.02f,0};
        art.cube(WeatheredMetal,hatch,{.019f,.31f,.086f},{.66f,.63f,.58f,1});
        art.cube(CastIron,hatch+across*.012f+V3{0,.097f,0},{.014f,.027f,.041f},{.74f,.76f,.78f,1});
        art.beam(WeatheredMetal,post-V3{0,.41f,0},post-across*.56f,.048f,.052f,{.58f,.62f,.64f,1});
        uploadParts(SceneryLayer::ArchitectureDetail);
        auto& model=models[unsigned(broad)*2u+unsigned(side>0.f)];
        model.assign(art.art.batches.begin()+first,art.art.batches.end());
        art.art.batches.resize(first);
    }
    return models;
}

} // namespace relay::scenery
