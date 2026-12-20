#include "roads.hpp"
#include "road_surface.hpp"
#include "signs.hpp"
#include "vegetation.hpp"
#include <cmath>

namespace relay::scenery {

namespace {
constexpr V3 skyward{0,1,0};

void crossingGuides(Art& art,const CityLayout& city,unsigned id) {
    const auto& node=city.junctions()[id];
    const auto& roads=city.streets();
    // Opposed approaches share one continuous phase through the box. Never
    // stripe every turn over every other turn at a multi-arm crossing.
    const auto outward=[&](const CityStreet& road) {
        const bool start=road.junctions[0]==id;
        return road.heading(start?0.f:road.length,start);
    };
    const auto mouth=[&](unsigned index,float offset) {
        const auto& road=roads[index];
        const bool start=road.junctions[0]==id;
        const auto& m=city.roadMarkings(index,start);
        const float reach=m.crossing>0.f?m.crossing-.47f:m.stop>0.f?m.stop-.72f:node.radius-.25f;
        return road.at(start?reach:road.length-reach,start?offset:-offset);
    };
    const auto pair=[&](unsigned i,unsigned j,bool turn) {
        const auto& a=roads[i];
        const auto& b=roads[j];
        const auto incoming=outward(a)*-1.f,leaving=outward(b);
        const auto guide=[&](float x,float y,Color ink) {
            const V3 start=mouth(i,-x),finish=mouth(j,y);
            const float length=rf::flatDistance(start,finish);
            const float reach=length*(turn?.49f:.34f);
            const V3 p=start+incoming*reach,q=finish-leaving*reach;
            const auto path=[&](float t) {
                const float u=1.f-t;
                return start*(u*u*u)+p*(3.f*u*u*t)+q*(3.f*t*t*u)+finish*(t*t*t);
            };
            const int count=std::max(3,int(std::lround(length/2.95f)));
            for (int k=0;k<count;++k) {
                const float t0=(float(k)+.27f)/count,t1=(float(k)+.73f)/count;
                auto m=path(t0),n=path(t1);
                const auto normal=rf::normalized(rf::cross(n-m,skyward))*.067f;
                if (city.roadClearance(m)>-.20f || city.roadClearance(n)>-.20f) continue;
                const auto vertex=[&](V3 v) {
                    v.y=art.pavingGrid.elevation(city,v)+paintLift;
                    return roadPaintVertex(v,skyward,ink,.46f);
                };
                art.bucket[RoadPaint].smoothQuad(vertex(m-normal),vertex(m+normal),vertex(n+normal),vertex(n-normal));
            }
        };
        const auto lanes=std::min(a.lanesPerDirection(),b.lanesPerDirection());
        if (!a.travelDirection() && !b.travelDirection()) guide(0.f,0.f,yellowPaint);
        for (unsigned line=1;line<lanes;++line)
            for (float dir:{-1.f,1.f}) guide(dir*line*a.laneWidth(),dir*line*b.laneWidth(),whitePaint);
    };
    std::vector<unsigned> used;
    while (true) {
        float best=used.empty() && node.streets.size()==3u?-.39f:-.91f;
        unsigned in=~0u,out=~0u;
        for (auto i:node.streets) for (auto j:node.streets) {
            if (j<=i || roads[i].travelDirection() || roads[j].travelDirection()) continue;
            if (std::ranges::find(used,i)!=used.end() || std::ranges::find(used,j)!=used.end()) continue;
            const float dot=rf::dot(outward(roads[i]),outward(roads[j]));
            if (dot<best) { best=dot; in=i; out=j; }
        }
        if (in==~0u) break;
        pair(in,out,best>-.91f);
        used.push_back(in);
        used.push_back(out);
    }
}
// Both the inner and outer arrows follow the local arc. Using one curved
// stem keeps the sense of travel clear on even the smallest islands.
template<class Vertex>
void ringArrow(Art& art,const Vertex& vertex,float angle,float radius) {
    const auto at=[&](float d,float across) { return vertex(angle-d/radius,radius+across); };
    for (int j=0;j<4;++j) {
        const float d=-1.42f+.50f*j;
        art.bucket[RoadPaint].smoothQuad(at(d,-.125f),at(d+.5f,-.125f),at(d+.5f,.125f),at(d,.125f));
    }
    art.bucket[RoadPaint].smoothQuad(at(.58f,-.54f),at(1.59f,0),at(1.59f,0),at(.58f,.54f));
}
} // namespace

void roundaboutGarden(Art& art,const CityLayout& city,const IslandPlants& plants,V3 center,float radius,unsigned seed) {
    const unsigned blocks=std::max(32u,8u*unsigned(std::ceil(radius*1.25f)));
    const float apron=std::clamp(radius*.22f,.62f,.96f);
    const float repeats=std::round(2.f*rf::pi*(radius+apron*.5f)/(apron*2.6f));
    const auto ground=[&](V3 p,float height) {
        p.y=art.pavingGrid.elevation(city,p)+height;
        return p;
    };
    const auto spoke=[](float angle) {return V3{std::cos(angle),0,std::sin(angle)};};
    const auto point=[&](float angle,float r,float y){return ground(center+spoke(angle)*r,y);};
    const Color lawn=seed%2u?Color{.55f,.78f,.42f,1}:Color{.72f,.81f,.46f,1};
    // A drive-over apron with a low, gently crowned planting bed.
    const auto crown=ground(center,.086f);
    const float rotation=6.2831853f*random01(seed*2819u);
    const auto bed=[&](float a) {
        return .72f+.085f*std::cos(a*3.f+rotation)+.055f*std::sin(a*5.f-rotation);
    };
    for (unsigned i=0;i<blocks;++i) {
        const float a=2.f*rf::pi*float(i)/float(blocks),b=2.f*rf::pi*float(i+1u)/float(blocks);
        const auto turf=[&](float angle,float fraction,Color shade) {
            return surfaceVertex(point(angle,radius*fraction,.086f-.05f*fraction*fraction),shade);
        };
        const Color mulch{.73f,.62f,.49f,1};
        // Match the graded pavement across a large or cambered island.
        // Long triangles from crown to edge can dip under the road mesh.
        const float ba=bed(a),bb=bed(b);
        const auto rings=unsigned(std::ceil(radius*.83f));
        const auto at=[&](unsigned j) { return float(j)/float(rings); };
        art.bucket[YardMulch].triangle(crown,turf(b,bb*at(1),mulch).p,turf(a,ba*at(1),mulch).p,mulch,skyward);
        for (unsigned j=1;j<rings;++j)
            art.bucket[YardMulch].smoothQuad(turf(a,ba*at(j),mulch),turf(b,bb*at(j),mulch),
                turf(b,bb*at(j+1),mulch),turf(a,ba*at(j+1),mulch));
        const auto rows=std::max(1u,rings/2u);
        for (unsigned j=0;j<rows;++j) {
            const float lo=float(j)/float(rows),hi=float(j+1u)/float(rows);
            art.bucket[Lawn].smoothQuad(turf(a,rf::mix(ba,1.f,lo),lawn),turf(b,rf::mix(bb,1.f,lo),lawn),
                turf(b,rf::mix(bb,1.f,hi),lawn),turf(a,rf::mix(ba,1.f,hi),lawn));
        }
        const float tone=.84f+.13f*random01(seed*31u+i);
        const auto stone=colored({.72f,.71f,.64f,1},tone);
        // Visual edging only. The tyre contact surface stays continuous.
        art.beam(BoardConcrete,point(a,radius,.034f),point(b,radius,.034f),.16f,.064f,stone);
        const auto vertex=[&](float angle,float v) {
            const auto p=point(angle,radius+apron*v,.039f-.025f*v);
            return gfx::Vertex{p,skyward,{},angle*repeats/(2.f*rf::pi),v};
        };
        art.bucket[RoundaboutSetts].smoothQuad(vertex(a,0),vertex(b,0),vertex(b,1),vertex(a,1));
        const auto paint=[&](float angle,float along) {
            return roadPaintVertex(point(angle,radius+apron+along,paintLift),skyward,yellowPaint,.26f);
        };
        art.bucket[RoadPaint].smoothQuad(paint(a,.09f),paint(b,.09f),paint(b,.245f),paint(a,.245f));
    }
    const unsigned arrows=radius<3.f?3u:5u;
    for (unsigned i=0;i<arrows;++i) {
        const float angle=2.f*rf::pi*float(i)/arrows;
        ringArrow(art,[&](float a,float r) {
            return roadPaintVertex(point(a,r,paintLift),skyward,whitePaint,.25f);
        },angle,radius+apron+2.01f);
    }
    art.flush();
    // Overlapping groups follow curved sweeps in the bed. The outer
    // grasses and flowers stay below the approach signs.
    const float area=radius*radius;
    const unsigned patches=std::clamp(unsigned(3.f+radius*.53f),4u,9u);
    const unsigned stems=std::clamp(unsigned(area*.91f),12u,76u);
    const float scale=std::min(1.48f,radius*.285f);
    constexpr std::array foliage{Color{.55f,.81f,.46f,1},Color{.82f,.91f,.38f,1},
        Color{.51f,.72f,.67f,1},Color{.96f,.53f,.36f,1}};
    const auto sample=[&](unsigned i,unsigned key,float edge) {
        const unsigned group=i%patches;
        const unsigned patch=seed*3127u+group*173u;
        const float u=random01(key)-.5f;
        const float dir=rotation+6.2831853f*(float(group)+random01(patch)*.35f)/float(patches);
        const float angle=dir+u*(1.09f+.76f*random01(patch+1u));
        const float band=.29f+.43f*random01(patch+7u)+u*.52f;
        const float t=bed(angle)*std::clamp(band+.48f*(random01(key+3u)-.5f)+edge,.035f,.99f);
        return std::pair{angle,t};
    };
    for (unsigned i=0;i<stems;++i) {
        const auto key=seed*37273u+i*1439u;
        const auto [a,t]=sample(i,key,0.f);
        const auto root=point(a,radius*t,.074f-.05f*t*t);
        const float size=scale*(.78f+.52f*random01(key+2u))*(1.f-t*.77f);
        const Color tint=colored(foliage[((i%patches)+seed)%foliage.size()],.76f+.41f*random01(key+37u));
        lowShrub(art,root+skyward*(size*.20f),size,key,tint);
    }
    art.flush();
    const unsigned swaths=std::clamp(unsigned(area*.81f),11u,52u);
    for (unsigned i=0;i<swaths;++i) {
        const auto key=seed*78901u+i*101u;
        const auto [a,t]=sample(i,key,.22f);
        const auto root=point(a,radius*t,.075f-.05f*t*t);
        const float height=(.54f+.36f*random01(key+1u))*(1.f-.54f*t);
        // One planting palette per island keeps neighbouring instances in
        // three mesh batches. Other islands use the remaining palettes.
        const unsigned style=seed%3u+3u*((key/13u)%3u);
        ornamentalGrasses(art,plants,root,-a,height,style);
    }
    // Each chevron has a separate flexible mount and a single breakaway owner.
    const auto marker=[&](V3 faceDir) {
        const float angle=std::atan2(faceDir.z,faceDir.x);
        const auto foot=point(angle,radius*.865f,.042f);
        const float yaw=std::atan2(faceDir.x,faceDir.z);
        const auto tangent=spoke(angle-rf::pi*.5f);
        const auto plate=foot+skyward*.63f;
        const unsigned owner=art.roadsideProp(foot+skyward*.435f,{.88f,.87f,.095f},yaw,RoadsideKind::Chevron);
        art.beam(Galvanized,foot,plate,.057f,.057f);
        art.cube(Charcoal,plate,{.90f,.46f,.058f},{},yaw);
        const auto face=plate+spoke(angle)*.037f;
        for (float x:{-.26f,.11f}) for (float y:{-.15f,.15f})
            art.beam(BacklitSign,face+tangent*x+skyward*y,face+tangent*(x+.17f),.064f,.046f,{1.f,.82f,.25f,1});
        art.flushRoadside(owner);
    };
    for (unsigned junction=0;junction<city.junctions().size();++junction) {
        const auto& node=city.junctions()[junction];
        if (!node.islandRadius || rf::flatDistance(center,node.position)>.01f) continue;
        for (auto id:node.streets) {
            const auto& road=city.streets()[id];
            const bool start=road.junctions[0]==junction;
            if (road.travelDirection() && (road.travelDirection()>0)==start) continue;
            marker(road.heading(start?0.f:road.length,start));
        }
        return;
    }
    // The airport loop has quarter-circle links around its centre. Only the
    // public entrance has a joining road outside the circle.
    for (const auto& road:city.streets()) {
        if (road.circleRadius<=0.f || rf::flatDistance(center,road.circle)>.01f) continue;
        const auto& node=city.junctions()[road.junctions[0]];
        if (node.streets.size()>=3u) marker(rf::normalized(node.position-center));
    }
}

void junctionMesh(Art& art,const CityLayout& city,unsigned index) {
    const bool foundry=index==foundryWestJunction;
    const auto& node=city.junctions()[index];
    const auto& streets=city.streets();
    const float r=node.radius;
    if (node.motorwayFork) {
        airportForkMarkings(art,city,index);
        art.flush();
        return;
    }
    if (node.streets.size()<3) {
        if (node.streets.size()==2u) throughJunctionMarkings(art,city,index);
        art.flush();
        return;
    }
    if (node.islandRadius==0.f) crossingGuides(art,city,index);
    if (const float divider=node.ringDivider();divider>0.f) {
        const auto vertex=[&](float angle,float radius) {
            auto p=node.position+V3{std::cos(angle),0,std::sin(angle)}*radius;
            p.y=art.pavingGrid.elevation(city,p)+paintLift;
            return roadPaintVertex(p,skyward,whitePaint,.36f);
        };
        // Full-revolution phase lock avoids a short final dash at the seam.
        const int intervals=int(std::lround(2.f*rf::pi*divider/3.36f));
        const float step=2.f*rf::pi/float(intervals);
        for (int i=0;i<intervals;++i) {
            const float lo=step*float(i),hi=lo+step*.405f;
            art.bucket[RoadPaint].smoothQuad(vertex(lo,divider-.073f),vertex(hi,divider-.073f),
                vertex(hi,divider+.073f),vertex(lo,divider+.073f));
        }
        const float track=node.circulatingRadius(1);
        for (unsigned i=0;i<5u;++i) ringArrow(art,vertex,2.f*rf::pi*(float(i)+.5f)/5.f,track);
        art.flush();
    }
    for (unsigned arm=0;arm<node.streets.size();++arm) {
        const unsigned id=node.streets[arm];
        const auto& road=streets[id];
        const bool fromStart=road.junctions[0]==index;
        if (road.length<r+city.junctions()[road.junctions[fromStart?1u:0u]].radius+4.f &&
            !approachMarkings(city,id,fromStart).stop) continue;
        const auto& marks=approachMarkings(city,id,fromStart);
        const bool zebra=marks.crossing>0.f;
        const auto station=[&](float distance) { return fromStart?distance:road.length-distance; };
        const float facing=fromStart?-1.f:1.f;
        const float junctionMouth=zebra?marks.crossing:r+1.04f;
        const V3 forward=road.heading(station(junctionMouth),fromStart);
        const V3 side=rf::normalized(rf::cross({0,1,0},forward));
        const float width=road.halfWidth;
        const float yaw=std::atan2(forward.x,forward.z);
        const auto relative=[&](float along,float across,float lift) {
            V3 q=road.at(station(along),facing*across);
            q.y=(road.kind==StreetKind::Bridge?bridgePavementHeight(art,city,road,station(along),facing*across):
                art.pavingGrid.elevation(city,q))+lift;
            return q;
        };
        // Keep service hardware beyond the crossing and in the furnishing strip.
        const float cabinetStation=junctionMouth+8.8f;
        const float cabinetOffset=-width-1.42f;
        if (arm==0 && index%3u!=1u && cabinetStation+4.f<road.length*.5f && !road.rampDirection &&
            road.vergeWidth(station(cabinetStation),facing*cabinetOffset)>2.35f) {
            const auto foot=relative(cabinetStation,cabinetOffset,0.f);
            const auto cabinetColor=colored(Color{.56f,.64f,.60f,1},.85f+.25f*random01(92111u+index*647u));
            art.repeatedBevel(Cement,foot+V3{0,.102f,0},{.81f,.19f,.44f},{.70f,.69f,.64f,1},yaw,SceneryLayer::CloseDetail);
            art.repeatedBevel(PaintedCladding,foot+V3{0,.61f,0},{.71f,1.05f,.35f},cabinetColor,yaw,SceneryLayer::CloseDetail);
            art.repeatedBevel(AnodizedTrim,foot+forward*.186f+V3{0,.75f,0},{.21f,.071f,.021f},
                {.62f,.60f,.52f,1},yaw,SceneryLayer::CloseDetail);
        }
        const unsigned lanes=road.lanesPerDirection();
        const float laneWidth=road.laneWidth();
        const auto vertex=[&](float along,float across,Color color) {
            const float offset=std::abs(across);
            const float nominalLane=road.travelDirection()?across:offset-laneWidth*.5f;
            const float crossingLane=1.f-smooth((offset-(road.travelDirection()?.5f:float(lanes))*laneWidth)/.95f);
            return roadPaintVertex(relative(along,across,paintLift),{0,1,0},color,
                .24f+.60f*asphaltTireWear(nominalLane,laneWidth)*crossingLane);
        };
        const auto paint=[&](float d,float depth,float s,float w) {
            const float wear=foundry?.66f+.24f*random01(44021u+arm*719u+unsigned((s+20.f)*37.f)):1.f;
            const Color paintShade=colored({.82f,.845f,.80f,1},wear);
            const int sections=std::max(1,int(std::ceil(w/1.12f)));
            for (int i=0;i<sections;++i) {
                const float left=s+w*float(i)/sections,right=s+w*float(i+1)/sections;
                art.bucket[RoadPaint].smoothQuad(vertex(d,left,paintShade),vertex(d+depth,left,paintShade),
                    vertex(d+depth,right,paintShade),vertex(d,right,paintShade));
            }
        };
        if (zebra) {
            const int stripes=std::max(1,int(std::floor((2.f*width-1.08f)/1.14f)));
            for (int i=0;i<stripes;++i) {
                const float center=(float(i)-float(stripes-1)*.5f)*1.14f;
                paint(marks.crossing,marks.depth,center-.29f,.58f);
            }
            for (float sign:{-1.f,1.f}) {
                const float inset=sign*(width+.39f),border=sign*(width+.99f);
                const float close=marks.crossing+.20f,far=marks.crossing+marks.depth-.16f;
                art.bucket[id%3u==1u?RibbedTactile:TactilePaving].smoothQuad(
                    surfaceVertex(relative(close,inset,paintLift),{}),surfaceVertex(relative(far,inset,paintLift),{}),
                    surfaceVertex(relative(far,border,paintLift),{}),surfaceVertex(relative(close,border,paintLift),{}));
            }
        }
        if (marks.stop>0.f) {
            const float span=float(lanes)*laneWidth;
            const float inner=road.travelDirection()?-.5f*span+.10f:.24f;
            const float outer=road.travelDirection()?.5f*span-.10f:span-.09f;
            if (marks.signalled) paint(marks.stop,ApproachMarkings::barWidth,inner,outer-inner);
            else if (marks.giveWay) {
                const int teeth=std::max(3,int((outer-inner)/.66f));
                for (int k=0;k<teeth;++k) {
                    const float x=rf::mix(inner,outer,(float(k)+.5f)/teeth);
                    const auto tip=vertex(marks.stop+.55f,x,whitePaint);
                    art.bucket[RoadPaint].smoothQuad(vertex(marks.stop,x-.226f,whitePaint),
                        tip,tip,vertex(marks.stop,x+.226f,whitePaint));
                }
            }
        }
        // Paint the legal movements of the actual lane. A stem may fork
        // into a through movement and either or both turning movements.
        const float tip=marks.start+2.55f;
        const float available=std::min(road.length*.5f,road.length-r)-tip;
        if (available>3.f && road.kind!=StreetKind::Drag && (marks.stop>0.f || zebra)) {
            const float scale=std::min(1.f,available/4.55f);
            for (unsigned lane=0;lane<lanes;++lane) {
                const float center=road.laneCenter(true,lane);
                const auto mask=marks.movements[lane];
                if (!mask || !markingAreaFits(city,id,station(tip),station(tip+4.4f*scale),
                    facing*(center-1.09f),facing*(center+1.09f))) continue;
                const auto point=[&](float x,float z) { return vertex(tip+z*scale,center+x,whitePaint); };
                const auto quad=[&](auto v0,auto v1,auto v2,auto v3) {
                    art.bucket[RoadPaint].smoothQuad(v0,v1,v2,v3);
                };
                const bool straight=mask&2u;
                const float root=straight?1.31f:2.22f;
                quad(point(-.115f,root),point(-.115f,4.4f),point(.115f,4.4f),point(.115f,root));
                if (straight)
                    quad(point(0,0),point(-.49f,1.31f),point(.49f,1.31f),point(0,0));
                for (float dir:{-1.f,1.f}) {
                    if (!(mask&(dir<0.f?1u:4u))) continue;
                    const float h=straight?2.16f:1.75f;
                    // Triangular elbow and swept arrowhead, avoiding a floating turn arrow.
                    const float x=.115f*dir,y=.535f*dir;
                    quad(point(x,2.38f),point(x,2.73f),point(y,h+.19f),point(y,h-.13f));
                    quad(point(y,h-.622f),point(y,h+.61f),point(dir*1.08f,h-.28f),point(dir*1.08f,h-.28f));
                }
            }
        }
        if (!marks.signalled) continue;
        auto base=relative(marks.signalStation,marks.signalOffset,0.f);
        // The traffic graph and the hanging heads share the same lane centers.
        const float boomHeight=std::max(5.62f,marks.signalHeight);
        const auto laneHead=[&](unsigned lane) {
            const float lateral=facing*road.laneCenter(!fromStart,lane);
            return relative(marks.signalStation,lateral,boomHeight-.33f);
        };
        const auto head=laneHead(0);
        auto mast=V3{base.x,head.y+.33f,base.z};
        if (marks.suspended) {
            // Search both shoulders, then the corner beyond the overlapping
            // road mouths. Only a span crosses the pavement, never its post.
            float best=1.e6f;
            for (float distance=r+1.2f;distance<r+17.f;distance+=2.9f)
                for (int step=0;step<40;++step) {
                    const float angle=float(step)*rf::pi/20.f;
                    auto p=node.position+V3{std::cos(angle),0,std::sin(angle)}*distance;
                    const float score=rf::flatDistance(p,head);
                    if (score>=best || city.roadClearance(p)<.77f || city.occupiesGarage(p,.6f) ||
                        city.waterDistance(p.x,p.z)<1.2f) continue;
                    p.y=art.pavingGrid.elevation(city,p);
                    if (!clearAboveRoad(city.highway(),p,6.1f)) continue;
                    best=score;
                    base=p;
                }
            if (best>=1.e6f && node.islandRadius>0.f) base=node.position+forward*(node.islandRadius*.73f);
            mast={base.x,head.y+.33f,base.z};
        }
        art.flush();
        const float height=mast.y-base.y+.15f;
        const unsigned appearance=art.roadsideProp(base+V3{0,height*.5f,0},{.22f,height,.22f},yaw,
            RoadsideKind::TrafficLight);
        const auto first=art.art.batches.size();
        art.repeatedBevel(Cement,base+V3{0,.14f,0},{.46f,.29f,.45f},{.72f,.74f,.67f,1},yaw);
        art.beam(WeatheredMetal,base,mast,.13f,.13f,{.61f,.66f,.64f,1});
        auto last=mast;
        const bool reverse=rf::dot(base-head,side)<0.f;
        for (unsigned j=0;j<lanes;++j) {
            const auto next=laneHead(reverse?j:lanes-j-1)+skyward*.33f;
            if (rf::length(last-next)>.05f) art.beam(WeatheredMetal,last,next,.101f,.118f);
            last=next;
        }
        const auto housing=[&](V3 location,unsigned lane) {
            art.repeatedBevel(Charcoal,location,{.46f,1.04f,.236f},{.70f,.73f,.65f,1},yaw);
            for (float y:{-.29f,0.f,.29f})
                art.cube(Charcoal,location+forward*.158f+V3{0,y+.12f,0},{.31f,.068f,.242f},{.60f,.62f,.55f,1},yaw);
            art.art.signalHeads.push_back({location+forward*.147f,yaw,index,marks.alternate,appearance,
                marks.overnightFlash,marks.stage,marks.stageCount,id,lane});
        };
        for (unsigned lane=0;lane<lanes;++lane) housing(laneHead(lane),lane);
        if (!marks.suspended && (arm==0 || (node.streets.size()>=5 && arm==2))) {
            auto name=std::string(road.name);
            for (auto& ch:name) ch=char(std::toupper(static_cast<unsigned char>(ch)));
            const auto board=base+V3{0,std::min(3.76f,marks.signalHeight-1.10f),0};
            art.rounded(Charcoal,board,{float(name.size())*.12f+.33f,.349f,.081f},{.38f,.61f,.43f,1},yaw);
            lettering(art,White,name,board+forward*.051f,side,{0,1,0},.0161f,{.87f,.91f,.85f,1});
        }
        for (auto i=first;i<art.art.batches.size();++i) art.art.batches[i].roadsideSign=appearance;
        art.flushRoadside(appearance);
    }
    art.flush();
}

} // namespace relay::scenery
