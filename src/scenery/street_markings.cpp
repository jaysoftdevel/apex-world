#include "city/parkway.hpp"
#include "roads.hpp"
#include "props.hpp"
#include "city_queue.hpp"
#include "road_surface.hpp"

#include <algorithm>
#include <cmath>

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};

struct Stripe {
    float center,halfWidth;
    Color color;
    bool dashed;
};

struct StreetStripes {
    std::array<Stripe,8> lines{};
    unsigned count{};
    float spacing{};
};

StreetStripes stripesFor(const CityStreet& street) {
    StreetStripes result;
    const bool broad=street.kind==StreetKind::Avenue || street.kind==StreetKind::Bridge;
    const auto lanes=street.lanesPerDirection();
    const float laneWidth=street.laneWidth();
    result.spacing=broad?12.f:9.f;
    const auto add=[&](float center,float halfWidth,Color color,bool dashed) {
        result.lines[result.count++]={center,halfWidth,color,dashed};
    };
    if (broad) {
        add(-.1375f,.0585f,yellowPaint,false);
        add(.1375f,.0585f,yellowPaint,false);
    } else if (!street.travelDirection()) {
        add(0.f,.070f,yellowPaint,true);
    }
    for (const float side:{-1.f,1.f}) {
        for (unsigned lane=1;lane<lanes;++lane) add(side*float(lane)*laneWidth,.074f,whitePaint,true);
        if (broad || street.kind==StreetKind::Orchard || street.travelDirection()) {
            const float edge=street.circleRadius>0.f || street.oneWay?street.halfWidth-.32f:
                street.rampDirection?Highway::rampLaneWidth*.5f-.085f:float(lanes)*laneWidth+.10f;
            add(side*edge,.071f,whitePaint,false);
        }
    }
    return result;
}

V3 paintPoint(const Art& art,const CityLayout& city,const CityStreet& street,float station,float offset) {
    auto point=street.at(station,offset);
    point.y=(street.kind==StreetKind::Bridge?bridgePavementHeight(art,city,street,station,offset):
        art.pavingGrid.elevation(city,point))+paintLift;
    return point;
}
}

void paintStreetStrip(Art& art,const CityLayout& city,const CityStreet& street,unsigned id,float begin,float end,
                      float left,float right,Color color,float abrasion) {
    if (end-begin<.012f || begin<0.f || end>street.length ||
        std::max(std::abs(left),std::abs(right))>street.halfWidth-.07f) return;
    const auto fits=[&](float at) {
        return street.circuitWeight(at)<.68f && city.markingFits(id,street.at(at,left)) &&
            city.markingFits(id,street.at(at,right));
    };
    // Tire scrub and turning traffic fade the final metres into a junction.
    // Evaluate in street coordinates so wear matches at cluster boundaries.
    const float age=random01(id*3097u+661u);
    const auto vertex=[&](float at,float across) {
        const float distance=std::min(at,street.length-at);
        const float scuff=1.f-smooth((distance-8.f)/21.f);
        const float wear=std::clamp(abrasion+.29f*scuff+.30f*(age-.48f),.05f,.89f);
        return roadPaintVertex(paintPoint(art,city,street,at,across),up,color,wear);
    };
    auto& mesh=art.bucket[RoadPaint];
    const auto section=[&](auto&& split,float a,float b,bool first,bool last,unsigned remaining)->void {
        const float middle=(a+b)*.5f;
        const bool inside=fits(middle);
        if (first && last && inside) {
            mesh.smoothQuad(vertex(a,left),vertex(b,left),vertex(b,right),vertex(a,right));
        } else if (remaining && (first || last || inside)) {
            // Clip the end of the stripe at the actual crossing or pavement edge.
            split(split,a,middle,first,inside,remaining-1u);
            split(split,middle,b,inside,last,remaining-1u);
        }
    };
    const unsigned pieces=unsigned(std::ceil((end-begin)/(street.curved()?.36f:1.55f)));
    float a=begin;
    bool first=fits(a);
    for (unsigned i=1;i<=pieces;++i) {
        const float b=i==pieces?end:rf::mix(begin,end,float(i)/float(pieces));
        const bool last=fits(b);
        section(section,a,b,first,last,5u);
        a=b;
        first=last;
    }
}

void streetLaneMarkings(Art& art,const CityLayout& city,const CityStreet& street,unsigned id) {
    const auto strip=[&](float from,float to,float left,float right,Color color) {
        paintStreetStrip(art,city,street,id,from,to,left,right,color,.13f);
    };
    if (street.kind==StreetKind::Drag) {
        constexpr Color bright{.92f,.94f,.88f,1.f}, amber{.94f,.67f,.33f,1};
        for (int lane=-4;lane<=4;++lane) {
            const float offset=3.56f*float(lane);
            strip(18.f,street.length-17.f,offset-.064f,offset+.064f,bright);
        }
        for (float station:{72.f,168.f,474.336f,972.672f}) {
            const bool start=station<200.f;
            for (int lane=-4;lane<4;++lane) {
                const float edge=3.56f*float(lane);
                const float offset=edge+1.78f;
                strip(station-.12f,station+.13f,edge+.06f,edge+3.49f,start?amber:bright);
                if (start) {
                    for (float side:{-1.f,1.f})
                        strip(station-7.85f,station-.72f,offset+side*1.23f-.066f,offset+side*1.23f+.066f,bright);
                    strip(station-7.85f,station-7.70f,offset-1.23f,offset+1.23f,bright);
                } else {
                    for (unsigned box=0;box<8;++box) {
                        const float x=edge+.445f*float(box);
                        const float from=station+.14f+(box%2u?.46f:0.f);
                        strip(from,from+.43f,x+.02f,x+.429f,bright);
                    }
                }
            }
        }
        art.flush();
        return;
    }

    const auto& start=approachMarkings(city,id,true);
    const auto& end=approachMarkings(city,id,false);
    const float first=start.start,last=street.length-(street.rampDirection?0.f:end.start);
    if (last-first<.25f) return;
    const auto stripes=stripesFor(street);
    const auto& median=city.airportMedianOpening();
    const auto& source=city.junctions()[street.junctions[0]];
    const bool fork=street.airportExpress && source.motorwayFork && !airport::throughParkway(city,source);
    const auto forkShoulder=[&](float station) {
        return rf::mix(street.laneWidth()+.10f,3.f*street.laneWidth()+.10f,smooth((station-first)/140.f));
    };
    const float halfDash=stripes.spacing*.125f;
    const float firstDash=start.continues?first:std::min(first+halfDash,(first+last)*.5f);
    const float lastDash=end.continues?last:std::max(last-halfDash,(first+last)*.5f);
    const float dashRun=lastDash-firstDash;
    const int intervals=std::max(1,int(std::lround(dashRun/stripes.spacing)));
    const float pitch=dashRun>.1f?dashRun/float(intervals):stripes.spacing;
    const int dashCount=dashRun>.1f?intervals+1:1;
    constexpr float clusterLength=42.f;
    for (float from=first;from<last;) {
        const float to=std::min(from+clusterLength,last);
        const int startDash=std::max(0,int(std::ceil((from-halfDash-firstDash)/pitch)));
        for (const auto& line:std::span(stripes.lines).first(stripes.count)) {
            const float left=line.center-line.halfWidth,right=line.center+line.halfWidth;
            if (!line.dashed) {
                if (fork && std::abs(line.center)>1.f) {
                    const auto vertex=[&](float station,float side) {
                        const float edge=std::copysign(forkShoulder(station),line.center);
                        return roadPaintVertex(paintPoint(art,city,street,station,edge+side*line.halfWidth),
                            up,line.color,.26f);
                    };
                    const unsigned segments=unsigned(std::ceil((to-from)/.94f));
                    for (unsigned i=0;i<segments;++i) {
                        const float a=rf::mix(from,to,float(i)/float(segments));
                        const float b=rf::mix(from,to,float(i+1u)/float(segments));
                        art.bucket[RoadPaint].smoothQuad(vertex(a,-1.f),vertex(b,-1.f),vertex(b,1.f),vertex(a,1.f));
                    }
                    continue;
                }
                if (id==median.section && std::abs(line.center)<.5f) {
                    strip(from,std::min(to,median.start),left,right,line.color);
                    strip(std::max(from,median.end),to,left,right,line.color);
                } else paintStreetStrip(art,city,street,id,from,to,left,right,line.color,.26f);
                continue;
            }
            // Hold the lane for the last vehicle lengths before a stop bar.
            // A broken approach becomes a solid stripe. Do not double-paint
            // the ends of the first and last dashes.
            const float reserve=std::min(13.5f,(last-first)*.38f);
            const float in=first+(start.stop>0.f && line.center<=0.f?reserve:0.f);
            const float out=last-(end.stop>0.f && line.center>=0.f?reserve:0.f);
            if (from<in) strip(from,std::min(to,in),left,right,line.color);
            if (to>out) strip(std::max(from,out),to,left,right,line.color);
            for (int i=startDash;i<dashCount;++i) {
                const float center=firstDash+float(i)*pitch;
                if (center-halfDash>=to) break;
                if (fork && forkShoulder(std::max(from,center-halfDash))<std::abs(line.center)+.91f) continue;
                paintStreetStrip(art,city,street,id,std::max({from,in,center-halfDash}),std::min({to,out,center+halfDash}),
                    left,right,line.color,.45f);
            }
        }
        art.flush();
        from=to;
    }
    // Two-sided amber studs in the dark gap of the double centre line.
    // Keep the parkway median, junctions and circuit overlays clear.
    if ((street.kind==StreetKind::Bridge || street.kind==StreetKind::Avenue) &&
        !street.dividedParkway() && !street.travelDirection() && id!=median.section) {
        for (float s=first+7.f;s<last-6.f;s+=15.f) {
            if (street.circuitWeight(s)>=.68f || !city.markingFits(id,street.at(s))) continue;
            const auto base=paintPoint(art,city,street,s,0.f)-up*paintLift;
            laneStud(art.bucket[SignYellow],base,street.tangent(s),up,{1,.94f,.82f,1},true);
            if (s-first>61.f && unsigned((s-first)/15.f)%5u==4u)
                art.flush(SceneryLayer::SurfaceDetail);
        }
        art.flush(SceneryLayer::SurfaceDetail);
    }
    if (!street.travelDirection() || street.circleRadius>0.f || last-first<=7.f) return;
    const float heading=float(street.travelDirection()),station=(first+last)*.5f;
    const auto at=[&](float along,float across) {
        return roadPaintVertex(paintPoint(art,city,street,station+along*heading,across*heading),up,whitePaint,.42f);
    };
    auto& mesh=art.bucket[RoadPaint];
    const auto tip=at(1.12f,0.f);
    mesh.smoothQuad(tip,at(-.17f,-.42f),at(-.17f,.42f),tip);
    mesh.smoothQuad(at(-.17f,-.14f),at(-.17f,.14f),at(-1.15f,.14f),at(-1.15f,-.14f));
    art.flush();
}

void airportForkMarkings(Art& art,const CityLayout& city,unsigned junction) {
    const auto& roads=city.streets();
    const auto& legs=city.junctions()[junction].streets;
    const auto main=std::ranges::find_if(legs,[&](unsigned index) {
        return roads[index].airportExpress && roads[index].junctions[0]==junction;
    });
    if (main==legs.end()) return;
    const auto& parkway=roads[*main];
    const float s=approachMarkings(city,*main,true).start;
    const bool through=airport::throughParkway(city,city.junctions()[junction]);
    for (const unsigned index:legs) {
        const auto& slip=roads[index];
        if (!slip.rampDirection || slip.junctions[0]!=junction) continue;
        const float side=slip.rampDirection>0?-1.f:1.f;
        const float from=approachMarkings(city,index,true).start;
        const auto arrival=slip.heading(from,false),departure=parkway.heading(s,true);
        const auto join=parkway.at(s,parkway.laneCenter(slip.rampDirection<0,0u));
        const float arm=airport::forkControl(rf::flatDistance(slip.at(from),join),arrival,departure);
        for (const bool outer:{false,true}) {
            // Broken guides across live lanes. Solid edges remain at the Y fork.
            const auto ink=through || outer?whitePaint:yellowPaint;
            const float edge=Highway::rampLaneWidth*.5f-.085f;
            const float begin=side*(outer?-edge:edge);
            const float end=side*(outer?parkway.laneWidth()+.10f:.1375f);
            const auto vertex=[&](float across,float t) {
                const auto p=paintPoint(art,city,slip,from,begin-across*.068f);
                const auto q=paintPoint(art,city,parkway,s,end+across*.068f);
                const float v=1.f-t;
                auto result=p*(v*v*v)+(p+arrival*arm)*(3.f*t*v*v)+
                    (q-departure*arm)*(3.f*t*t*v)+q*(t*t*t);
                result.y=art.pavingGrid.elevation(city,result)+paintLift;
                return roadPaintVertex(result,up,ink,.26f);
            };
            for (unsigned i=0;i<72u;++i) {
                if (through && (i/6u)%2u) continue;
                const float u=float(i)/72.f,v=float(i+1u)/72.f;
                art.bucket[RoadPaint].smoothQuad(vertex(-1.f,u),vertex(-1.f,v),vertex(1.f,v),vertex(1.f,u));
            }
        }
    }
}

void throughJunctionMarkings(Art& art,const CityLayout& city,unsigned junction) {
    const auto& node=city.junctions()[junction];
    const auto& a=city.streets()[node.streets[0]];
    const auto& b=city.streets()[node.streets[1]];
    const bool atFirstA=a.junctions[0]==junction,atFirstB=b.junctions[0]==junction;
    const auto& markA=approachMarkings(city,node.streets[0],atFirstA);
    if (!markA.continues) return;
    const auto& markB=approachMarkings(city,node.streets[1],atFirstB);
    const float sa=atFirstA?markA.start:a.length-markA.start;
    const float sb=atFirstB?markB.start:b.length-markB.start;
    const float directionA=atFirstA?-1.f:1.f,directionB=atFirstB?1.f:-1.f;
    const auto tangentA=a.heading(sa,!atFirstA),tangentB=b.heading(sb,atFirstB);
    const float run=rf::flatDistance(a.at(sa),b.at(sb));
    if (run<.01f) return;
    const float reach=run*.35f;
    const auto stripesA=stripesFor(a),stripesB=stripesFor(b);
    const auto curve=[](V3 from,V3 controlA,V3 controlB,V3 to,float t) {
        const float u=1.f-t;
        return from*(u*u*u)+controlA*(3.f*u*u*t)+controlB*(3.f*u*t*t)+to*(t*t*t);
    };
    auto& mesh=art.bucket[RoadPaint];
    for (unsigned i=0;i<stripesA.count;++i) {
        const auto& lineA=stripesA.lines[i];
        const auto& lineB=stripesB.lines[i];
        const auto edge=[&](float across,float t) {
            const auto from=paintPoint(art,city,a,sa,(lineA.center+across*lineA.halfWidth)*directionA);
            const auto to=paintPoint(art,city,b,sb,(lineB.center+across*lineB.halfWidth)*directionB);
            auto point=curve(from,from+tangentA*reach,to-tangentB*reach,to,t);
            const float blend=smooth(run*std::min(t,1.f-t)*.65f);
            point.y=rf::mix(point.y,art.pavingGrid.elevation(city,point)+paintLift,blend);
            return point;
        };
        const auto fill=[&](float start,float end) {
            const unsigned steps=std::max(1u,unsigned(std::ceil((end-start)*run/.34f)));
            const auto vertex=[&](float side,float t) {
                return roadPaintVertex(edge(side,t),up,lineA.color,lineA.dashed?.45f:.26f);
            };
            for (unsigned k=0;k<steps;++k) {
                const float from=rf::mix(start,end,float(k)/float(steps));
                const float to=rf::mix(start,end,float(k+1u)/float(steps));
                if (city.roadClearance(edge(-1.f,(from+to)*.5f))>0.f ||
                    city.roadClearance(edge(1.f,(from+to)*.5f))>0.f) continue;
                mesh.smoothQuad(vertex(-1.f,from),vertex(-1.f,to),vertex(1.f,to),vertex(1.f,from));
            }
        };
        if (!lineA.dashed) {
            fill(0.f,1.f);
            continue;
        }
        const unsigned periods=std::max(1u,unsigned(std::lround(run/stripesA.spacing)));
        const float halfDash=std::min(.48f/float(periods),stripesA.spacing*.125f/run);
        for (unsigned mark=0;mark<=periods;++mark) {
            const float center=float(mark)/float(periods);
            fill(std::max(0.f,center-halfDash),std::min(1.f,center+halfDash));
        }
    }
}
}
