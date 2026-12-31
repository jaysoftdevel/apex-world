#include "roads.hpp"
#include "road_surface.hpp"
#include "bridge_structure.hpp"
#include "highway_concrete.hpp"
#include "highway_dressing.hpp"
#include "motorway_tunnel.hpp"
#include "signs.hpp"
#include "props.hpp"

#include <cstdio>

namespace relay::scenery {

void highwayNetwork(Art& art,const CityLayout& city) {
    const auto& road=city.highway();
    const auto& sections=road.sections();
    const Color asphalt{.70f,.72f,.75f,1}, shoulder{.60f,.62f,.65f,1},
        concrete{.61f,.65f,.67f,1}, white{.91f,.93f,.90f,1},
        amber{.94f,.66f,.30f,1};
    constexpr float edgeInset=.096f,edgeHalfWidth=.085f,highwayPaintLift=.030f;
    const auto terminalBlend=[](const HighwaySection& section,const HighwayStation& station) {
        if (!section.mainline() || section.ring()) return 1.f;
        const float distance=std::min(station.distance,section.length()-station.distance);
        return smooth(distance/Highway::terminalTaperLength);
    };
    const auto laneEdge=[&](const HighwaySection& section,const HighwayStation& station) {
        return rf::mix(Highway::terminalLaneCenter+Highway::rampLaneWidth,section.laneHalfWidth(),
            terminalBlend(section,station));
    };
    const auto outsideLane=[&](const HighwaySection& section,const HighwayStation& at,float side) {
        const float width=at.auxiliary(side);
        return side*(laneEdge(section,at)+(width+Highway::auxiliaryBuffer(width))*terminalBlend(section,at));
    };
    using PaintFootprint=std::array<V3,4>;
    const auto lanes=[&](const HighwaySection& section,const HighwayStation& a,const HighwayStation& b,float inset) {
        const auto edge=[&](const HighwayStation& at,float side) {
            return at.at(outsideLane(section,at,side)-side*inset);
        };
        return PaintFootprint{edge(a,-1.f),edge(b,-1.f),edge(b,1.f),edge(a,1.f)};
    };
    // At welded decks, only draw the outline of the combined driving lanes.
    // Wall openings include shoulders, so their extents are too wide to clip paint.
    struct PaintJoin {
        float anchor,first,last;
        std::vector<PaintFootprint> crossing;
    };
    std::vector<std::vector<PaintJoin>> paintJoins(sections.size());
    const auto relative=[](const HighwaySection& section,float from,float to) {
        return section.ring()?std::remainder(to-from,section.length()):to-from;
    };
    const auto collectJoin=[&](unsigned link,unsigned trunk,unsigned firstSpan,unsigned endSpan,
                               float anchor,float start,float end) {
        const auto& branch=sections[link];
        const auto& host=sections[trunk];
        const float first=std::min(start,0.f)-40.f,last=std::max(end,0.f)+40.f;
        auto& hostJoin=paintJoins[trunk].emplace_back(PaintJoin{anchor,first,last,{}});
        // Keep the host stripe through the join and trim the ramp to its outer edge.
        // These complementary cuts let both ribbons meet without a coplanar overlap.
        for (unsigned span=firstSpan;span<endSpan;++span)
            hostJoin.crossing.push_back(lanes(branch,branch.stations[span],branch.stations[span+1u],edgeInset+edgeHalfWidth));
        auto& branchJoin=paintJoins[link].emplace_back(PaintJoin{0.f,branch.stations[firstSpan].distance,
            branch.stations[endSpan].distance,{}});
        for (std::size_t n=1;n<host.stations.size();++n) {
            const auto& a=host.stations[n-1u];
            const auto& b=host.stations[n];
            const float distance=relative(host,anchor,(a.distance+b.distance)*.5f);
            if (distance>=first-8.f && distance<=last+8.f)
                branchJoin.crossing.push_back(lanes(host,a,b,edgeInset-edgeHalfWidth));
        }
    };
    for (unsigned index=0;index<sections.size();++index) {
        const auto& section=sections[index];
        if (section.mainline()) continue;
        collectJoin(index,section.mergeHighway,section.levelStart,unsigned(section.stations.size()-1u),
            section.mergeDistance,section.mergeGapStart,section.mergeGapEnd);
        if (section.connector())
            collectJoin(index,section.sourceHighway,0u,section.sourceLevelEnd,
                section.sourceMergeDistance,section.sourceGapStart,section.sourceGapEnd);
    }
    const auto paintOnDeck=[=](const HighwayStation& station,V3 p) {
        const auto delta=p-station.center;
        p.y=station.center.y-(delta.x*station.normal.x+delta.z*station.normal.z)/
            std::max(.75f,station.normal.y)+highwayPaintLift;
        return p;
    };
    // The survey mesh describes the viaduct slab. Reserve the side
    // trusses and cross-bracing too, before placing signs and masts.
    const auto structure=road.bridgePlan(city);
    for (const auto& span:structure.spans) {
        if (span.trussHeight<=0.f) continue;
        const auto& section=sections[span.section];
        const auto panels=std::max(3u,unsigned(std::ceil((span.trussEnd-span.trussStart)/7.f)));
        const float radius=section.mainline()?.31f:.24f;
        const auto edge=[&](const HighwayStation& at,float side,float offset) {
            return at.at(section.edge(at,side)-side*.34f)+V3{0,span.trussHeight+radius,0}+at.right*offset;
        };
        auto a=section.atRouteDistance(span.trussStart);
        for (unsigned i=1;i<=panels;++i) {
            const auto b=section.atRouteDistance(rf::mix(span.trussStart,span.trussEnd,float(i)/float(panels)));
            for (float side:{-1.f,1.f})
                art.fixtures.slab(edge(a,side,-radius),edge(a,side,radius),
                    edge(b,side,radius),edge(b,side,-radius),span.trussHeight+radius);
            if (span.trussHeight>=6.35f)
                art.fixtures.slab(edge(a,-1.f,0),edge(a,1.f,0),edge(b,1.f,0),edge(b,-1.f,0),2.f*radius);
            a=b;
        }
    }
    highwayGuideSigns(art,road);
    for (unsigned index=0;index<sections.size();++index) {
        const auto& section=sections[index];
        const float concretePhase=random01(104729u*index+317u);
        const CastCoordinates deckUV(section.length(),concretePhase,section.ring());
        const float laneWidth=section.mainline()?Highway::laneWidth:Highway::rampLaneWidth;
        const float crown=section.laneHalfWidth();
        const auto planarSpan=[&](Finish finish,const HighwayStation& a,const HighwayStation& b,
                            std::array<float,2> from,std::array<float,2> to,float raise,Color color,
                            bool underside=false,bool clip=true,bool cutOutline=false) {
            std::ranges::sort(from);
            std::ranges::sort(to);
            const std::array corners{a.at(from[0]),b.at(to[0]),b.at(to[1]),a.at(from[1])};
            auto faces=clip?road.surface(index,a,b,from,to):std::vector<jsd::SurfacePolygon>{{
                {corners[0],a.distance,from[0]},{corners[1],b.distance,to[0]},
                {corners[2],b.distance,to[1]},{corners[3],a.distance,from[1]}}};
            if (cutOutline) for (const auto& join:paintJoins[index]) {
                const float along=relative(section,join.anchor,(a.distance+b.distance)*.5f);
                if (along<join.first || along>join.last) continue;
                for (const auto& pavement:join.crossing) {
                    if (faces.empty()) break;
                    if (jsd::footprintsOverlap(corners,pavement)) jsd::subtractFootprint(faces,pavement);
                }
            }
            auto& out=art.bucket[finish].vertices;
            const auto vertex=[&](const jsd::SurfacePoint& sample) {
                const float along=(sample.u-a.distance)/(b.distance-a.distance);
                const auto n=rf::normalized(rf::mix(a.normal,b.normal,along));
                const auto p=sample.position+V3{0,raise,0};
                if (finish==CityAsphalt) {
                    const auto uv=deckLaneCoordinates(sample.v,laneWidth,crown,section.lanes(),section.mainline());
                    const float side=sample.v<0.f?-1.f:1.f;
                    const float offset=std::abs(sample.v);
                    const float edge=std::abs(rf::mix(outsideLane(section,a,side),outsideLane(section,b,side),along));
                    const float deckEdge=std::abs(rf::mix(section.edge(a,side),section.edge(b,side),along));
                    // Both spans evaluate the same finish at the driving-lane seam and grade toward the scuppers.
                    const float rim=smooth((offset-edge+1.25f)/2.40f);
                    const float drainage=1.f-smooth((deckEdge-offset)/1.20f);
                    const float blendToDeck=section.mainline() || section.connector()?1.f:smooth(sample.u/16.f);
                    const Color aggregate{rf::mix(asphalt.r,shoulder.r,rim),rf::mix(asphalt.g,shoulder.g,rim),
                        rf::mix(asphalt.b,shoulder.b,rim),1.f};
                    // Track polish and rut water are evaluated per fragment.
                    const auto shade=tint(asphaltFinish(p,0.f,rim,.15f,drainage*blendToDeck),{
                        rf::mix(1.f,aggregate.r*1.10f,blendToDeck),rf::mix(1.f,aggregate.g*1.10f,blendToDeck),
                        rf::mix(1.f,aggregate.b*1.10f,blendToDeck),1.f});
                    return gfx::Vertex{p,n,shade,uv.u,uv.v};
                }
                if (finish==MotorwayPaint) return roadPaintVertex(p,n,color,.31f);
                const auto uv=deckUV(sample.u,sample.v);
                return gfx::Vertex{p,underside?n*-1.f:n,highwayConcreteColor(p,color,.32f),uv.u,uv.v};
            };
            for (const auto& face:faces) {
                const auto first=vertex(face.front());
                auto previous=vertex(face[1]);
                for (std::size_t corner=2;corner<face.size();++corner) {
                    const auto next=vertex(face[corner]);
                    if (rf::cross(previous.p-first.p,next.p-first.p).y>1.e-6f) {
                        if (underside) out.insert(out.end(),{first,next,previous});
                        else out.insert(out.end(),{first,previous,next});
                    }
                    previous=next;
                }
            }
        };
        // Follow the surveyed tangents between deck samples. Use the same
        // horizontal curve for partial dashes and solid lines, but retain
        // the deck's linear elevation, crossfall and junction clipping.
        const auto span=[&](Finish finish,const HighwayStation& a,const HighwayStation& b,
                            std::array<float,2> from,std::array<float,2> to,float raise,Color color,
                            bool underside=false,bool clip=true,bool cutOutline=false) {
            const float length=b.distance-a.distance;
            const float turn=rf::flatDistance(a.right,b.right);
            if (finish!=MotorwayPaint || turn*length<.003f || length<.08f) {
                planarSpan(finish,a,b,from,to,raise,color,underside,clip,cutOutline);
                return;
            }
            const auto upper=std::upper_bound(section.stations.begin(),section.stations.end(),
                a.distance+length*.5f,[](float s,const HighwayStation& h){return s<h.distance;});
            if (upper==section.stations.begin() || upper==section.stations.end()) {
                planarSpan(finish,a,b,from,to,raise,color,underside,clip,cutOutline);
                return;
            }
            const auto& lo=*std::prev(upper);
            const auto& hi=*upper;
            const float run=hi.distance-lo.distance;
            const V3 upAxis{0,1,0};
            const auto leftTangent=rf::cross(lo.right,upAxis)*run;
            const auto rightTangent=rf::cross(hi.right,upAxis)*run;
            const auto curved=[&](float f) {
                auto p=f<=0.f?a:f>=1.f?b:section.at(rf::mix(a.distance,b.distance,f));
                const float t=rf::clamp((p.distance-lo.distance)/run),u=1.f-t;
                const auto center=rf::mix(lo.center,hi.center,t*t*(3.f-2.f*t))+
                    (leftTangent*u-rightTangent*t)*(t*u);
                p.center.x=center.x;
                p.center.z=center.z;
                return p;
            };
            // Limit sagitta to about 3 mm on ordinary curves.
            const unsigned steps=std::clamp(unsigned(std::ceil(std::sqrt(turn*length/.024f))),1u,12u);
            auto first=curved(0.f);
            auto prev=from;
            for (unsigned k=1;k<=steps;++k) {
                const float f=float(k)/float(steps);
                const auto last=curved(f);
                const std::array next{rf::mix(from[0],to[0],f),rf::mix(from[1],to[1],f)};
                planarSpan(finish,first,last,prev,next,raise,color,underside,clip,cutOutline);
                first=last;
                prev=next;
            }
        };
        const auto ribbon=[&](float start,float end,float halfWidth,Color color,auto offset) {
            auto a=section.at(start);
            const auto next=std::upper_bound(section.stations.begin(),section.stations.end(),start,
                [](float value,const HighwayStation& station){return value<station.distance;});
            const auto emit=[&](const HighwayStation& b) {
                const float left=offset(a),right=offset(b);
                span(MotorwayPaint,a,b,{left-halfWidth,left+halfWidth},{right-halfWidth,right+halfWidth},
                    highwayPaintLift,color);
                a=b;
            };
            for (auto station=next;station!=section.stations.end() && station->distance<end;++station) emit(*station);
            if (end-a.distance>.001f) emit(section.at(end));
        };
        const auto dashPitch=[&](float nominal) {
            return section.ring()?section.length()/std::max(1.f,std::round(section.length()/nominal)):nominal;
        };
        const auto intersectJoin=[&](float distance,V3 from,V3 to,auto intersection) {
            for (const auto& join:paintJoins[index]) {
                const float along=relative(section,join.anchor,distance);
                if (along<join.first || along>join.last) continue;
                for (const auto& pavement:join.crossing)
                    if (const auto cover=jsd::footprintInterval(from,to,pavement)) intersection(*cover);
            }
        };
        const auto outline=[&](const HighwayStation& a,const HighwayStation& b,float side) {
            const float start=outsideLane(section,a,side)-side*edgeInset;
            const float finish=outsideLane(section,b,side)-side*edgeInset;
            span(MotorwayPaint,a,b,{start-edgeHalfWidth,start+edgeHalfWidth},{finish-edgeHalfWidth,finish+edgeHalfWidth},
                highwayPaintLift,white,false,false,true);
        };
        for (std::size_t i=1;i<section.stations.size();++i) {
            const auto& a=section.stations[i-1];
            const auto& b=section.stations[i];
            const bool tunnel=section.covered((a.distance+b.distance)*.5f);
            if (tunnel) {
                // Clip the two faces of the lid to the same shared deck as
                // the asphalt. No coplanar sheets across the exit throat.
                constexpr float height=motorway_tunnel::ceiling;
                const std::array start{section.edge(a,-1.f),section.edge(a,1.f)};
                const std::array end{section.edge(b,-1.f),section.edge(b,1.f)};
                span(HighwayCast,a,b,start,end,height,motorway_tunnel::graphite,true);
                span(HighwayCast,a,b,start,end,height+motorway_tunnel::lidThickness,concrete);
                const V3 rise{0,height+motorway_tunnel::lidThickness,0};
                art.art.rainCover.addQuad(a.at(start[0])+rise,b.at(end[0])+rise,
                    b.at(end[1])+rise,a.at(start[1])+rise);
            }
            // Same footprint as the structural deck, including ramp flares,
            // extra merging lanes and the actual crossfall at each end.
            art.art.rainCover.addQuad(a.at(section.edge(a,-1.f)),b.at(section.edge(b,-1.f)),
                                      b.at(section.edge(b,1.f)),a.at(section.edge(a,1.f)));
            span(CityAsphalt,a,b,{outsideLane(section,a,-1.f),outsideLane(section,a,1.f)},
                {outsideLane(section,b,-1.f),outsideLane(section,b,1.f)},0.f,asphalt);
            span(HighwayCast,a,b,{section.edge(a,-1.f),section.edge(a,1.f)},
                {section.edge(b,-1.f),section.edge(b,1.f)},-Highway::deckThickness,concrete,true);
            for (float side:{-1.f,1.f}) {
                const float aEdge=section.edge(a,side),bEdge=section.edge(b,side);
                const float aLane=outsideLane(section,a,side),bLane=outsideLane(section,b,side);
                span(CityAsphalt,a,b,{aLane,aEdge},{bLane,bEdge},0.f,shoulder);
                const V3 from=a.at(aEdge),to=b.at(bEdge);
                for (const auto& [first,last]:road.exposedEdge(index,unsigned(i-1),from,to)) {
                    const float fromStation=rf::mix(a.distance,b.distance,first);
                    const float toStation=rf::mix(a.distance,b.distance,last);
                    const auto start=rf::mix(from,to,first);
                    const auto end=rf::mix(from,to,last);
                    const V3 thickness{0,Highway::deckThickness,0};
                    const float edgePhase=side*1.37f,lower=edgePhase-Highway::deckThickness;
                    const auto fromNormal=rf::normalized(rf::mix(a.right,b.right,first))*side;
                    const auto toNormal=rf::normalized(rf::mix(a.right,b.right,last))*side;
                    if (section.stadiumBranch())
                        motorway_tunnel::lining(art,city,start,end,fromNormal,toNormal,tunnel);
                    if (rf::flatDistance(start,end)>.12f)
                        deckFlashing(art.bucket[Galvanized],start,end,fromNormal,toNormal,concretePhase);
                    highwayConcreteQuad(art.bucket[HighwayCast],{start,end,end-thickness,start-thickness},
                        rf::normalized(a.right+b.right)*side,concrete,
                        {deckUV(fromStation,edgePhase),deckUV(toStation,edgePhase),
                         deckUV(toStation,lower),deckUV(fromStation,lower)},
                        {.11f,.11f,.56f,.56f},{fromNormal,toNormal,toNormal,fromNormal});
                }
                outline(a,b,side);
                if (section.mainline()) {
                    const float median=side*Highway::innerLaneEdge;
                    span(MotorwayPaint,a,b,{median-.087f,median+.087f},{median-.087f,median+.087f},highwayPaintLift,amber);
                }
            }
            if (i%16==0) art.flush(SceneryLayer::Infrastructure);
        }
        if (section.mainline() && !section.ring()) {
            for (const bool start:{true,false}) {
                const auto& end=start?section.stations.front():section.stations.back();
                const float side=start?-1.f:1.f;
                const auto from=end.at(section.edge(end,side)),to=end.at(section.edge(end,-side));
                const auto adjacent=start?0u:unsigned(section.stations.size()-2u);
                const auto outward=rf::cross(end.right,V3{0,1,0})*side;
                for (const auto& [first,last]:road.exposedEdge(index,adjacent,from,to)) {
                    const auto a=rf::mix(from,to,first),b=rf::mix(from,to,last);
                    const V3 thickness{0,Highway::deckThickness,0};
                    const float width=rf::flatDistance(from,to);
                    const CastCoordinates fascia(width,concretePhase);
                    highwayConcreteQuad(art.bucket[HighwayCast],{a,b,b-thickness,a-thickness},outward,concrete,
                        {fascia(width*first,0),fascia(width*last,0),fascia(width*last,-Highway::deckThickness),
                         fascia(width*first,-Highway::deckThickness)},{.11f,.11f,.56f,.56f});
                }
            }
        }
        art.flush(SceneryLayer::Infrastructure);
        if (section.mainline()) {
            const float lanePitch=dashPitch(13.f);
            for (unsigned dash=0;3.f+float(dash)*lanePitch<section.length()-4.8f;++dash) {
                const float s=3.f+float(dash)*lanePitch;
                const auto a=section.at(s),b=section.at(s+4.8f);
                for (float side:{-1.f,1.f}) {
                    for (unsigned lane=1;lane<Highway::lanesPerDirection;++lane) {
                        const float mark=Highway::innerLaneEdge+float(lane)*Highway::laneWidth;
                        if (std::min(laneEdge(section,a),laneEdge(section,b))>mark+.66f)
                            ribbon(s,s+4.8f,.078f,white,[=](const HighwayStation&) { return side*mark; });
                    }
                    // Draw each collector divider once its outer lane has
                    // opened. The first stops moving at 4 m as M45 adds a third.
                    const float available=std::min(a.auxiliary(side)*terminalBlend(section,a),
                        b.auxiliary(side)*terminalBlend(section,b));
                    for (unsigned lane=1;available>(float(lane)+.30f)*Highway::auxiliaryLaneWidth;++lane) {
                        const auto divider=[&](const HighwayStation& at) {
                            const float width=at.auxiliary(side);
                            const float pitch=std::min(Highway::auxiliaryLaneWidth,width/float(lane+1u));
                            return side*(laneEdge(section,at)+(Highway::auxiliaryBuffer(width)+float(lane)*pitch)*
                                terminalBlend(section,at));
                        };
                        ribbon(s,s+4.8f,.078f,white,divider);
                    }
                }
                if (dash%12u==11u) art.flush();
            }
        }
        if (section.mainline() || (section.stadiumBranch() && section.connector())) {
            // Short, wide dots mark the traversable boundary of the speed-change lane.
            const float mergePitch=dashPitch(4.5f);
            for (unsigned dash=0;1.f+float(dash)*mergePitch<section.length()-1.25f;++dash) {
                const float s=1.f+float(dash)*mergePitch;
                const auto a=section.at(s),b=section.at(s+1.25f);
                for (float side:{-1.f,1.f}) {
                    if (std::min(a.auxiliary(side)*terminalBlend(section,a),
                        b.auxiliary(side)*terminalBlend(section,b))<.64f) continue;
                    const auto divider=[&](const HighwayStation& at) {
                        const float width=at.auxiliary(side);
                        return side*(laneEdge(section,at)+Highway::auxiliaryBuffer(width)*.5f*
                            terminalBlend(section,at));
                    };
                    ribbon(s,s+1.25f,.120f,white,divider);
                }
                if (dash%32u==31u) art.flush();
            }
            // Hatch only a paved gore that has opened up between the two solid outlines.
            const auto gore=[&](const HighwayStation& at,float side) -> std::optional<std::pair<float,float>> {
                const float inner=std::abs(outsideLane(section,at,side));
                const float outer=std::abs(section.edge(at,side))-.16f;
                if (outer-inner<.80f) return {};
                float crossing=2.f;
                intersectJoin(at.distance,at.at(side*inner),at.at(side*outer),[&](auto interval) {
                    crossing=std::min(crossing,interval.first);
                });
                if (crossing>1.f) return {};
                const float end=rf::mix(inner,outer,crossing)-.22f;
                if (end-inner<.62f) return {};
                return std::pair{side*(inner+.18f),side*end};
            };
            for (float s=3.f;s<section.length()-3.f;s+=5.5f) {
                for (float side:{-1.f,1.f}) {
                    const auto a=section.at(s-Highway::travelSign(side)*1.25f);
                    const auto b=section.at(s+Highway::travelSign(side)*1.25f);
                    const auto narrow=gore(a,side),wide=gore(b,side);
                    if (!narrow || !wide) continue;
                    const auto thick=section.at(b.distance+.19f);
                    const auto shortSide=section.at(a.distance+.19f);
                    const auto mark=[&](const HighwayStation& station,float offset) {
                        return roadPaintVertex(station.at(offset)+V3{0,highwayPaintLift,0},station.normal,white,.29f);
                    };
                    art.bucket[MotorwayPaint].smoothQuad(mark(a,narrow->first),mark(b,wide->second),
                        mark(thick,wide->second),mark(shortSide,narrow->first));
                }
                if (unsigned(s/5.5f)%32u==0u) art.flush();
            }
        }
        if (!section.mainline()) {
            for (float s=3.f;section.lanes()>1u && s<section.length()-4.8f;s+=13.f) {
                for (unsigned lane=1;lane<section.lanes();++lane) {
                    const float mark=float(lane)*laneWidth-crown;
                    ribbon(s,s+4.8f,.078f,white,[=](const HighwayStation&) { return mark; });
                }
                if (unsigned(s/13.f)%12u==0u) art.flush();
            }
            for (float s:{.32f,.59f,.79f}) {
                const auto here=section.at(s*section.length());
                const auto next=section.at(s*section.length()+2.f);
                const V3 forward=rf::normalized(next.center-here.center)*(section.entrance?1.f:-1.f);
                for (unsigned lane=0;lane<section.lanes();++lane) {
                    const auto center=here.at((float(lane)+.5f)*laneWidth-crown);
                    const auto mark=[&](float along,float across) {
                        return roadPaintVertex(paintOnDeck(here,center+forward*along+here.right*across),
                            here.normal,white,.49f);
                    };
                    const auto tip=mark(1.12f,0);
                    art.bucket[MotorwayPaint].smoothQuad(tip,mark(-.17f,-.42f),mark(-.17f,.42f),tip);
                    art.bucket[MotorwayPaint].smoothQuad(mark(-.17f,-.14f),mark(-.17f,.14f),mark(-1.15f,.14f),
                        mark(-1.15f,-.14f));
                }
            }
        }
        art.flush();
        if (section.mainline()) {
            const float pitch=dashPitch(13.f);
            for (float s=10.f;s<section.length()-4.f;s+=pitch) {
                auto at=section.at(s);
                for (float side:{-1.f,1.f}) {
                    const auto travel=rf::cross(at.right,at.normal)*Highway::travelSign(side);
                    for (unsigned lane=1;lane<Highway::lanesPerDirection;++lane) {
                        const float edge=Highway::innerLaneEdge+Highway::laneWidth*float(lane);
                        if (laneEdge(section,at)>edge+.66f)
                            laneStud(art.bucket[SignWhite],at.at(side*edge),travel,at.normal,{1,.99f,.94f,1});
                    }
                }
                if (unsigned(s/pitch)%5u==4u) art.flush(SceneryLayer::SurfaceDetail);
            }
            for (float s=106.f;s<section.length()-115.f;s+=17.f) {
                for (float side:{-1.f,1.f}) {
                    if (!road.hasBarrier(index,s,side) || !road.hasBarrier(index,s+13.f,side)) continue;
                    shoulderGrooves(art.bucket[Tar],section,s,side,unsigned(s)*971u);
                }
                if (unsigned(s/17.f)%4u==3u) art.flush(SceneryLayer::SurfaceDetail);
            }
            art.flush(SceneryLayer::SurfaceDetail);
        }
        // Reflectors sit beside the paint. Flush scuppers occupy the outer shoulder.
        const float spacing=section.mainline()?52.f:20.f;
        for (float s=27.f;s<section.length()-26.f;s+=spacing) {
            const auto at=section.at(s);
            const float yaw=std::atan2(-at.right.z,at.right.x);
            for (float side:{-1.f,1.f}) {
                if (!road.hasBarrier(index,s,side)) continue;
                const auto stud=at.at(section.mainline()?section.edge(at,side)-side*1.10f:side*(crown-.13f));
                art.cube(AnodizedTrim,stud+V3{0,.024f,0},{.119f,.043f,.15f},{.88f,.86f,.78f,1},yaw);
                art.cube(White,stud+V3{0,.048f,0},{.081f,.012f,.114f},white,yaw);
                // Fit angled lenses to the stud rather than adding another
                // light source. The outer shoulder and ramp ends read amber.
                const auto tangent=rf::normalized(rf::cross(at.right,at.normal));
                const auto facing=tangent*(-Highway::travelSign(side));
                const Color lens=section.mainline()?Color{.86f,.91f,.96f,1}:Color{.94f,.49f,.11f,1};
                const auto seat=stud+V3{0,.027f,0}+facing*.077f;
                const auto across=at.right*.041f;
                art.bucket[Accent].quad(seat-across,seat+across,
                    seat+across+at.normal*.018f-facing*.012f,seat-across+at.normal*.018f-facing*.012f,
                    lens,facing);
                if (unsigned(s/spacing)%2u==0) continue;
                const auto drain=at.at(section.edge(at,side)-side*.39f);
                art.cube(CastIron,drain+V3{0,.018f,0},{.38f,.019f,.61f},{.68f,.70f,.68f,1},yaw);
                const V3 forward=rf::cross(at.right,{0,1,0});
                for (int bar=-3;bar<=3;++bar)
                    art.cube(Charcoal,drain+V3{0,.029f,0}+forward*(float(bar)*.077f),{.29f,.007f,.028f},{.53f,.52f,.49f,1},yaw);
            }
            art.flush(SceneryLayer::CloseDetail);
        }
        art.flush();
    }
    unsigned lastSection=~0u;
    float lastSeal=0.f;
    for (const auto& support:structure.supports) {
        const auto& section=sections[support.section];
        const float s=support.distance;
        if (s<9.f || s>section.length()-9.f || (lastSection==support.section && s-lastSeal<87.f)) continue;
        if (!road.hasBarrier(support.section,s,-1.f) || !road.hasBarrier(support.section,s,1.f)) continue;
        deckSeal(art.bucket[CastIron],section,s);
        art.flush(SceneryLayer::SurfaceDetail);
        lastSeal=s;
        lastSection=support.section;
    }
    highwaySupports(art,city,road,structure,concrete);
    highwayBridgeGirders(art,road,structure,concrete);

    for (const auto& wall:road.walls()) {
        std::vector<float> stations(wall.joints.size());
        for (std::size_t n=1;n<stations.size();++n)
            stations[n]=stations[n-1]+rf::flatDistance(wall.joints[n-1].center,wall.joints[n].center);
        if (stations.empty() || stations.back()<=0.f) continue;
        const auto origin=wall.joints.front().center;
        const float phase=concreteWeatherField(origin,.05f,8181u);
        const CastCoordinates cast(stations.back(),phase,wall.closed);
        const auto drainage=[&](V3 p,V3 joint) {
            return 1.f-smooth((p.y-joint.y+.035f)/.62f);
        };
        std::vector<bool> rails(wall.joints.size()+1u);
        if (wall.halfWidth<Highway::medianHalfWidth) {
            for (std::size_t n=1;n<wall.joints.size();++n) {
                const auto& a=wall.joints[n-1];
                const auto& b=wall.joints[n];
                if (a.guard>0.f || b.guard>0.f) continue;
                if (rf::dot(a.across,b.across)<.96f || stations[n]-stations[n-1]<1.5f ||
                    rf::length(a.across)>1.05f || rf::length(b.across)>1.05f) continue;
                const auto mid=(a.center+b.center)*.5f;
                rails[n]=mid.y-city.landElevation(mid.x,mid.z)>6.7f;
            }
        }
        float nextPour=5.f+phase*13.f;
        float pourShade=.94f+.12f*phase;
        const auto draw=[&](const HighwayWallFace& face,float shade,const std::array<UV,4>& coordinates,
                            const std::array<float,4>& runOff,const std::array<V3,4>& normals,
                            float jointFraction=0.f) {
            highwayConcreteQuad(art.bucket[HighwayCast],face.corners,face.normal,colored(concrete,shade*pourShade),
                coordinates,runOff,normals,jointFraction);
        };
        constexpr std::array shade{.58f,.84f,1.f,1.07f,.58f,.84f,1.f,1.07f,1.085f};
        for (std::size_t n=1;n<wall.joints.size();++n) {
            const auto faces=wall.span(n-1);
            if (rails[n] && (rails[n-1] || rails[n+1]))
                parapetRail(art,wall,n,!rails[n-1],!rails[n+1]);
            // Resolve the cap in world space, including grade transitions and median tapers.
            // Fixed spacing survives changes in the length of the wall tessellation.
            const float length=stations[n]-stations[n-1];
            // Stagger expansion joints by physical distance. Skip short
            // merge cuts, where a seam could be wider than the panel.
            float jointFraction=0.f;
            if (stations[n-1]>=nextPour && length>.65f) {
                const auto p=wall.joints[n-1].center;
                nextPour=stations[n-1]+15.f+9.f*concreteWeatherField(p,.15f,8389u);
                pourShade=.91f+.16f*concreteWeatherField(p,.16f,1811u);
                jointFraction=(.024f+.012f*concreteWeatherField(p,.23f,2387u))/length;
            }
            for (float marker=12.f*(std::floor(stations[n-1]/12.f)+1.f);
                 marker<=stations[n] && length>.01f;marker+=12.f) {
                const auto& top=faces.back().corners;
                const auto begin=(top[0]+top[3])*.5f,end=(top[1]+top[2])*.5f;
                const auto base=rf::mix(begin,end,(marker-stations[n-1])/length);
                if (base.y-rf::mix(wall.joints[n-1].center.y,wall.joints[n].center.y,
                    (marker-stations[n-1])/length)<.47f) continue;
                const auto tangent=rf::normalized(end-begin);
                const bool median=wall.halfWidth==Highway::medianHalfWidth;
                barrierReflector(art.bucket[CastIron],art.bucket[SignWhite],art.bucket[SignYellow],
                    base,median?tangent:tangent*-1.f);
            }
            // Ties belong to the ends of the pour, not every mesh split.
            if (wall.joints[n-1].guard==0.f && wall.joints[n].guard==0.f && jointFraction>0.f && length>1.3f && wall.joints[n-1].heightScale>.95f &&
                wall.joints[n].heightScale>.95f) {
                const float age=concreteWeatherField(wall.joints[n].center,.71f,3773u);
                const float t=(.24f+.15f*age)/length;
                formTie(art.bucket[CastIron],faces[6],1.f-t,age);
                if (wall.halfWidth==Highway::medianHalfWidth)
                    formTie(art.bucket[CastIron],faces[2],t,age);
            }
            const auto prior=n>1u?wall.span(n-2u):wall.closed?wall.span(wall.joints.size()-2u):faces;
            const auto next=n+1u<wall.joints.size()?wall.span(n):wall.closed?wall.span(0u):faces;
            for (unsigned face=0;face<faces.size();++face) {
                const auto& panel=faces[face];
                const auto& [a,b,c,d]=panel.corners;
                // Replace the inner panel with a pressed, twin-rib steel
                // rail. Recess each flute behind the smooth contact plane.
                // All folds share their end vertices across bends and joins.
                if (face==6u && (wall.joints[n].guard>0.f || wall.joints[n-1].guard>0.f)) {
                    const auto rib=[](V3 lo,V3 hi,const HighwayWall::Joint& joint,float fraction,float recess) {
                        return rf::mix(lo,hi,fraction)-joint.across*(recess*joint.guard);
                    };
                    V3 p=a,q=b;
                    constexpr std::array heights{.10f,.18f,.31f,.45f,.55f,.69f,.82f,.90f,1.f};
                    constexpr std::array inset{.052f,0.f,0.f,.058f,.058f,0.f,0.f,.052f,0.f};
                    for (unsigned i=0;i<heights.size();++i) {
                        const auto nextP=rib(a,d,wall.joints[n],heights[i],inset[i]);
                        const auto nextQ=rib(b,c,wall.joints[n-1],heights[i],inset[i]);
                        const auto normal=rf::normalized(rf::cross(q-p,nextP-p)+rf::cross(q-nextP,nextQ-nextP));
                        const Color steel=i==4u?Color{.25f,.31f,.34f,1}:Color{.77f,.81f,.82f,1};
                        art.bucket[Galvanized].quad(p,q,nextQ,nextP,steel,normal,length*.38f,.16f);
                        p=nextP;
                        q=nextQ;
                    }
                    continue;
                }
                const bool reverse=face>=4u && face<8u;
                const auto first=reverse?n:n-1,last=reverse?n-1:n;
                const auto aJoint=wall.joints[first].center,bJoint=wall.joints[last].center;
                // Unfold the near face, narrow crown and far face around
                // their common lip. At tapered ends the lip follows the grade.
                const auto wallUV=[&](V3 p,std::size_t i,bool farEdge) {
                    const auto& joint=wall.joints[i];
                    const float height=p.y-joint.center.y;
                    const float unfolded=farEdge?2.f*.83f*joint.heightScale+wall.halfWidth*.60f-height:height;
                    return cast(stations[i],unfolded);
                };
                const auto smoothNormal=[&](V3 adjacent) {
                    return rf::dot(adjacent,panel.normal)>.75f?rf::normalized(adjacent+panel.normal):panel.normal;
                };
                const auto firstNormal=smoothNormal((reverse?next:prior)[face].normal);
                const auto lastNormal=smoothNormal((reverse?prior:next)[face].normal);
                draw(panel,shade[face],{wallUV(a,first,reverse),wallUV(b,last,reverse),
                    wallUV(c,last,reverse || face==8u),wallUV(d,first,reverse || face==8u)},
                    {drainage(a,aJoint),drainage(b,bJoint),drainage(c,bJoint),drainage(d,aJoint)},
                    {firstNormal,lastNormal,lastNormal,firstNormal},reverse?-jointFraction:jointFraction);
            }
            if (n%16u==0u) art.flush(SceneryLayer::Infrastructure);
        }
        if (!wall.closed)
            for (const bool start:{true,false}) {
                const auto end=start?std::size_t(0):stations.size()-1u;
                const V3 joint=wall.joints[end].center;
                const V3 across=rf::normalized(wall.joints[end].across);
                for (const auto& face:wall.cap(start)) {
                    std::array<UV,4> uv;
                    std::array<float,4> runOff;
                    for (unsigned i=0;i<face.corners.size();++i) {
                        const auto p=face.corners[i];
                        uv[i]=cast(stations[end]+rf::dot(p-joint,across),p.y-joint.y);
                        runOff[i]=drainage(p,joint);
                    }
                    draw(face,.88f,uv,runOff,{});
                }
            }
        art.flush(SceneryLayer::Infrastructure);
    }

    // Keep the tail aligned to the lane. The shaft only bends toward a
    // real split or a taper. Sample the road frame along each stencil so
    // the paint follows curved, banked and graded approaches.
    const auto paintArrow=[&](const HighwaySection& section,float station,float side,float offset,float bend) {
        auto& paint=art.bucket[MotorwayPaint];
        const auto mark=[&](float along,float across) {
            const auto at=section.atRouteDistance(station+along*Highway::travelSign(side));
            return roadPaintVertex(at.at(side*(offset+across))+V3{0,highwayPaintLift,0},at.normal,white,.58f);
        };
        paint.smoothQuad(mark(-1.96f,-.15f),mark(-1.96f,.15f),mark(-.49f,.15f),mark(-.49f,-.15f));
        paint.smoothQuad(mark(-.49f,-.15f),mark(-.49f,.15f),mark(.76f,bend*.41f+.15f),
            mark(.76f,bend*.41f-.15f));
        const auto tip=mark(2.28f,bend);
        paint.smoothQuad(tip,mark(.76f,bend*.41f-.58f),mark(.76f,bend*.41f+.58f),tip);
    };
    using Arrow=MotorwayLaneArrow::Direction;
    const auto arrows=motorwayLaneArrows(road);
    for (unsigned i=0;i<arrows.size();++i) {
        const auto& mark=arrows[i];
        const auto& section=road.sections()[mark.section];
        const float width=section.at(mark.station).auxiliary(mark.side);
        const float offset=section.laneHalfWidth()+Highway::auxiliaryBuffer(width)+
            Highway::auxiliaryLaneWidth*(float(mark.lane)+.5f);
        const float bend=mark.direction==Arrow::Merge?-.93f:(mark.direction==Arrow::Depart?.93f:0.f);
        paintArrow(section,mark.station,mark.side,offset,bend);
        if (i+1u==arrows.size() || arrows[i+1u].section!=mark.section ||
            arrows[i+1u].station!=mark.station) art.flush();
    }
    for (const auto& ramp:road.sections()) {
        if (!ramp.connector() || !ramp.sourceTerminal) continue;
        const auto& section=road.sections()[ramp.sourceHighway];
        const float side=ramp.sourceMergeSide,travel=Highway::travelSign(side);
        for (const float distance:{80.f,52.f}) {
            paintArrow(section,ramp.sourceMergeDistance-travel*distance,side,
                Highway::laneCenter(Highway::lanesPerDirection-1u),-.93f);
        }
        art.flush();
    }

    const auto lampTint=gfx::lightColorTemperature(3950.f);
    for (unsigned index=0;index<road.sections().size();++index) {
        const auto& section=road.sections()[index];
        if (!section.mainline()) {
            if (section.stadiumBranch()) motorway_tunnel::fixtures(art,city,section);
            else rampChevrons(art,road,index);
            const V3 up{0,1,0};
            const float side=section.entrance?-1.f:1.f;
            // Leave room for the bottom of the case and the distant
            // crossbar even where a banked link joins a main carriageway.
            constexpr float height=Highway::streetClearance+.55f;
            constexpr float shaft=height-.02f-.81f;
            constexpr Color galvanized{.64f,.69f,.73f,1};
            const float length=section.length();
            const unsigned poles=std::max(1u,unsigned(length/41.f));
            for (unsigned pole=0;pole<poles;++pole) {
                const float s=(float(pole)+.5f)*length/float(poles);
                if (section.covered(s) || !road.hasBarrier(index,s,side)) continue;
                const auto station=section.at(s);
                const auto outward=station.right*side;
                const auto foot=station.at(section.edge(station,side)+side*Highway::barrierCenterOffset);
                if (section.stadiumBranch() && city.elevation(foot.x,foot.z)>foot.y+.18f) continue;
                const auto head=foot+up*height-outward*.82f;
                if (!clearAboveRoad(road,foot,height+.14f,index) ||
                    !clearAboveRoad(road,head-up*height,height+.14f,index)) continue;
                const auto arm=foot+up*height;
                const auto mount=FixtureMount::barrier(foot.y);
                if (!art.fixtureFits(foot,.145f,height+.15f,mount) || !art.spanFits(arm,head,.37f)) continue;
                art.reserveFixture(foot,.145f,height+.15f,mount);
                art.reserveSpan(arm,head,.37f);
                const auto forward=rf::cross(station.right,up);
                const float yaw=std::atan2(forward.x,forward.z);
                const unsigned appearance=art.roadsideProp(foot+up*(.81f+shaft*.5f),{.14f,shaft,.14f},yaw,
                    RoadsideKind::StreetLight,true);
                const auto first=art.art.batches.size();
                art.repeatedBevel(Galvanized,foot+up*(.81f+shaft*.5f),{.14f,shaft,.14f},galvanized,yaw);
                art.repeatedBevel(Galvanized,head+outward*.44f,{.94f,.088f,.10f},galvanized,yaw);
                art.repeatedBevel(Charcoal,head,{.38f,.123f,.54f},{.71f,.76f,.81f,1},yaw);
                art.repeatedBevel(WarmDiffuser,head-up*.068f,{.29f,.026f,.44f},{.97f,.92f,.82f,1},yaw);
                art.art.batches.back().lampDiffuser=true;
                for (auto part=first;part<art.art.batches.size();++part)
                    art.art.batches[part].roadsideSign=appearance;
                auto lamp=stripLight(head-up*.096f,V3{0,-1,0}-outward*.48f,forward*.22f,.085f,
                    1370.f,32.f,.55f,1.15f,lampTint);
                lamp.castShadow=false;
                lamp.contactShadowReach=lamp.fogScattering=0.f;
                art.roadsideLight(lamp,appearance,true);
            }
            continue;
        }
        // Drainage shoulders collect narrow streaks of rainwater.
        for (float s=31.f;s<section.length()-31.f;s+=36.f) {
            const unsigned seed=unsigned(s)*3109u+index*2683u;
            for (const float side:{-1.f,1.f}) {
                if (!road.hasBarrier(index,s,side) || random01(seed+unsigned(side>0.f))<.32f) continue;
                const float length=rf::mix(5.f,15.f,random01(seed+61u));
                const float spread=rf::mix(.29f,.80f,random01(seed+91u));
                const auto vertex=[&](unsigned row,float across) {
                    const float t=float(row)/6.f;
                    const auto station=section.at(s+length*(t-.5f));
                    const float width=station.auxiliary(side);
                    const float edge=std::min(Highway::outerLaneEdge+width+Highway::auxiliaryBuffer(width)+.86f,
                        std::abs(section.edge(station,side))-1.0f);
                    const float taper=std::sin(rf::pi*t);
                    const float offset=side*(edge+taper*(across*spread+.15f*std::sin(12.f*t)));
                    const auto world=station.at(offset)+V3{0,.012f,0};
                    return gfx::Vertex{world,station.normal,{.91f,.94f,.99f,1},world.x*.61f,world.z*.61f};
                };
                for (unsigned row=1;row<=6u;++row) {
                    const float left=-side,right=side;
                    art.bucket[StandingWater].smoothQuad(vertex(row-1,left),vertex(row,left),
                        vertex(row,right),vertex(row-1,right));
                }
            }
            art.flush(SceneryLayer::SurfaceDetail);
        }

        for (float s=33.f;s<section.length()-33.f;s+=59.f) {
            if (std::ranges::any_of(road.medianOpenings(),[&](const HighwayMedianOpening& opening) {
                return opening.section==index && s>opening.start-2.f && s<opening.end+2.f;
            })) continue;
            const auto station=section.at(s);
            if (!clearAboveRoad(road,station.at(-3.3f),7.65f,index) ||
                !clearAboveRoad(road,station.center,7.65f,index) ||
                !clearAboveRoad(road,station.at(3.3f),7.65f,index)) continue;
            const auto up=V3{0,1,0};
            const auto forward=rf::cross(station.right,up);
            const auto mast=station.center+up*7.10f;
            const auto heads=mast+up*.37f;
            const auto left=heads-station.right*3.1f,right=heads+station.right*3.1f;
            const auto floor=FixtureMount::barrier(station.center.y);
            if (!art.fixtureFits(station.center,.21f,7.33f,floor) || !art.spanFits(left,right,.68f) ||
                !art.spanFits(mast-up*.87f,mast+station.right*1.53f+up*.16f,.12f) ||
                !art.spanFits(mast-up*.87f,mast-station.right*1.53f+up*.16f,.12f)) continue;
            art.reserveFixture(station.center,.21f,7.33f,floor);
            art.reserveSpan(left,right,.68f);
            for (float side:{-1.f,1.f})
                art.reserveSpan(mast-up*.87f,mast+station.right*(side*1.53f)+up*.16f,.12f);
            const float yaw=std::atan2(forward.x,forward.z);
            const Color galvanized{.64f,.69f,.73f,1};
            const auto appearance=art.roadsideProp(station.center+up*4.235f,{.22f,6.83f,.22f},yaw,
                RoadsideKind::StreetLight);
            const auto opticalId=motorwayLampBase+std::uint64_t(appearance)*2u;
            art.beam(Galvanized,station.center+up*.82f,mast,.155f,.175f,galvanized);
            art.cyl(Galvanized,station.center+up*1.22f,{.261f,.82f,.261f},colored(galvanized,.72f));
            art.cube(Charcoal,station.center+up*.857f,{.27f,.073f,.41f},galvanized,yaw);
            art.cyl(Charcoal,mast-up*.24f,{.222f,.53f,.222f},galvanized);
            for (const float side:{-1.f,1.f}) {
                const auto head=mast+station.right*(side*3.1f)+up*.37f;
                const std::array arm{mast-up*.38f,mast+station.right*(side*.46f),
                    head-station.right*(side*.52f),head};
                art.pipe(Galvanized,arm,.066f,galvanized);
                art.beam(Galvanized,mast-up*.87f,mast+station.right*(side*1.53f)+up*.16f,
                    .073f,.073f,colored(galvanized,.83f));
                art.rounded(Charcoal,head,{.56f,.151f,1.22f},{.71f,.76f,.81f,1},yaw);
                art.cube(WarmDiffuser,head-up*.088f,{.42f,.032f,1.03f},{.98f,.95f,.84f,1},yaw);
                for (float end:{-1.f,1.f})
                    art.cube(Charcoal,head+forward*(end*.23f)-up*.105f,{.449f,.023f,.031f},galvanized,yaw);
                auto lamp=stripLight(head-up*.119f,station.right*(side*.58f)-up,forward*.43f,.16f,
                    4300.f,112.f,.57f,1.486f,lampTint);
                lamp.spotPattern=gfx::SpotPattern::Roadway;
                lamp.shadowId=opticalId+unsigned(side>0.f);
                lamp.castShadow=false;
                lamp.contactShadowReach=0.f;
                lamp.fogScattering=.18f;
                art.roadsideLight(lamp,appearance,true);
            }
            art.flushRoadside(appearance);
        }
    }
}

} // namespace relay::scenery
