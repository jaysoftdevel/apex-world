#pragma once

#include "art.hpp"
#include "northstar.hpp"
#include "track_lighting.hpp"
#include "road_surface.hpp"

namespace relay::scenery {
namespace northstar_detail {

using northstar::Route;
inline constexpr V3 up{0,1,0};
inline constexpr Color chalk{.96f,.97f,.92f,1},signal{.87f,.045f,.021f,1},
    lagoon{.023f,.46f,.43f,1},ink{.035f,.055f,.076f,1},yellow{1.f,.68f,.038f,1},
    zinc{.71f,.79f,.84f,1};

inline void marking(Art& a,V3 p,V3 q,V3 r,V3 s,Color paint) {
    const auto vertex=[&](V3 point) {return roadPaintVertex(point,northstar::bankNormal(point),paint,.21f);};
    a.bucket[RoadPaint].smoothQuad(vertex(p),vertex(q),vertex(r),vertex(s));
}

inline void grid(Art& a) {
    const auto rectangle=[&](float x,float z,float width,float depth,Color paint) {
        const auto corner=northstar::origin+V3{x,.037f,z};
        const V3 w{width,0,0},d{0,0,depth};
        marking(a,corner,corner+w,corner+w+d,corner+d,paint);
    };
    for (int col=0;col<3;++col)
        for (int row=0;row<36;++row)
            rectangle(55.25f+col*.5f,251.f+row*.5f,.5f,.5f,(col+row)%2?chalk:ink);
    for (int bay=0;bay<20;++bay) {
        const float front=48.f-7.f*bay,mid=260.f+(bay%2?-4.f:4.f);
        rectangle(front,mid-1.42f,.16f,2.84f,chalk);
        for (float z:{mid-1.42f,mid+1.29f}) rectangle(front-4.9f,z,4.9f,.13f,chalk);
        rectangle(front-1.1f,mid-.43f,.12f,.86f,yellow);
    }
    // A solid blend line separates the fast lane from the working apron.
    rectangle(-78.f,230.88f,156.f,.24f,yellow);
    // Bay 08, aligned with the actual service volume, clear of the fast lane.
    for (float z:{225.55f,230.13f}) rectangle(.9f,z,8.2f,.12f,lagoon);
    for (float x:{.9f,8.95f}) rectangle(x,225.67f,.15f,4.46f,yellow);
    for (float x:{3.55f,6.45f}) for (float z:{226.71f,228.83f})
        rectangle(x-.36f,z,.72f,.24f,chalk);
    for (float x=-72.f;x<=72.f;x+=18.f) {
        const auto p=northstar::origin+V3{x,.037f,236.5f};
        rectangle(x-2.f,236.36f,2.4f,.28f,chalk);
        for (float side:{-1.f,1.f}) {
            const V3 tip{1.8f,0,0},wing{-.1f,0,side*.92f},step{-.56f,0,0};
            marking(a,p+tip,p+wing,p+wing+step,p+tip+step,chalk);
        }
    }
}

inline void floodlights(Art& a,V3 foot,V3 inward,V3 tangent) {
    const auto mast=foot+up*13.4f;
    a.cyl(Cement,foot+up*.44f,{.88f,.95f,.88f});
    a.cyl(Galvanized,foot+up*6.86f,{.29f,13.2f,.29f},zinc);
    a.beam(WeatheredMetal,mast-tangent*1.95f,mast+tangent*1.95f,.21f,.21f,zinc);
    const auto aim=rf::normalized(inward*15.f-up*13.4f);
    const auto rise=rf::normalized(inward*13.4f+up*15.f);
    const auto bank=mast+inward*.36f;
    // The emitters and the analytic strip share one tilted plane.
    for (int col=-2;col<=2;++col) for (float row:{-.32f,.32f}) {
        const auto lamp=bank+tangent*(col*.76f)+rise*row;
        auto panel=[&](V3 center,float w,float h,Finish finish,V3 normal) {
            const V3 side=tangent*w,top=rise*h;
            a.bucket[finish].quad(center-side-top,center+side-top,center+side+top,center-side+top,zinc,normal);
        };
        panel(lamp,.369f,.304f,WeatheredMetal,aim);
        panel(lamp-aim*.025f,.369f,.304f,WeatheredMetal,aim*-1.f);
        panel(lamp+aim*.014f,.315f,.246f,NeutralDiffuser,aim);
    }
    auto light=stripLight(bank+aim*.04f,aim,tangent*1.84f,.47f,38000.f,51.f,.49f,1.02f,
                          gfx::lightColorTemperature(5200.f));
    light.lensFlare=.14f;
    addTrackSpotlight(a,light);
}

// Perimeter walls, safety mesh and lighting are all outside the racing surface.
// Test the complete bay with a conservative half-span allowance at the access cut.
inline void wall(Art& a,V3 start,V3 end,unsigned bay,bool extension=false) {
    const auto center=(start+end)*.5f;
    const auto span=rf::distance(start,end);
    if (!extension && northstar::ovalOpening(center)<5.f+span*.5f) return;
    const auto along=(end-start)/span,inward=rf::cross(up,along);
    const auto yaw=std::atan2(along.x,along.z);
    const auto body=center+up*.50f;
    // Narrow expansion joint between panels. Collision volumes overlap
    // slightly so the joint cannot catch a car sliding along the wall.
    a.cube(Cement,body,{.54f,1.09f,span-.009f},{.93f,.94f,.91f,1},yaw);
    a.obstacle(body,{.54f,1.09f,span+.016f},yaw);
    const auto p=start+inward*.282f,q=end+inward*.282f;
    const auto band=[&](float low,float high,Color col) {
        a.bucket[White].quad(p+up*low,q+up*low,q+up*high,p+up*high,col,inward);
    };
    band(.10f,.24f,ink);
    band(.24f,.90f,bay%9u<6?lagoon:chalk);
    if (bay%9u==7u) {
        for (int stripe=-1;stripe<=1;++stripe) {
            const auto corner=center+inward*.295f+up*.24f+along*(stripe*.72f-.34f);
            const auto w=along*.33f,d=up*.66f+along*.36f;
            a.bucket[White].quad(corner,corner+w,corner+w+d,corner+d,signal,inward);
        }
    }
    // Fence uses the filtered diamond mask shared with Orchard Run.
    const auto post=start+up*3.29f,next=end+up*3.29f;
    const auto lip=up*.57f+inward*.42f;
    a.beam(WeatheredMetal,start+up*1.01f,post,.092f,.092f,zinc);
    a.beam(WeatheredMetal,post,post+lip,.073f,.073f,zinc);
    a.beam(WeatheredMetal,post+lip,next+lip,.046f,.046f,zinc);
    a.beam(WeatheredMetal,post,next,.044f,.044f,zinc);
    a.bucket[Fence].quad(start+up*1.04f,end+up*1.04f,next,post,zinc,inward,span/.26f,2.25f/.26f);
    a.bucket[Fence].quad(post,next,next+lip,post+lip,zinc,inward-up*.74f,span/.26f,.71f/.26f);
    if (!extension && bay%11u==0 && northstar::ovalOpening(center)>8.f)
        floodlights(a,center-inward*1.52f,inward,along);
}

struct Section {
    V3 center,side;
    float bend;
    bool oval{};
    V3 at(float offset,float lift) const {
        auto p=center+side*offset+up*lift;
        if (oval) p.y+=northstar::bankRise(p);
        return p;
    }
};

inline Section section(const std::vector<V3>& path,std::size_t i,bool closed) {
    const V3 center=path[i];
    const V3 previous=i?path[i-1]:closed?path[path.size()-2]:center+(center-path[1]);
    const V3 next=i+1<path.size()?path[i+1]:closed?path[1]:center+(center-previous);
    const auto before=rf::normalized(center-previous),after=rf::normalized(next-center);
    // Miter adjacent segments once, including the wraparound, so deck, paint
    // and curbing use identical cross-sections on both sides of each joint.
    const auto side=rf::cross(before+after,up)/std::max(.5f,1.f+rf::dot(before,after));
    // The polish is laid down over many car lengths. Measure the bend over
    // several samples, so local changes in spline subdivision cannot kink it.
    const auto length=path.size()-1;
    constexpr std::size_t look=6;
    const V3 back=path[closed?(i+length-look)%length:i>look?i-look:0];
    const V3 front=path[closed?(i+look)%length:std::min(length,i+look)];
    const auto entry=i==0 && !closed?before:rf::normalized(center-back);
    const auto exit=i==length && !closed?after:rf::normalized(front-center);
    const auto curvature=rf::dot(exit-entry,side)*2.f/std::max(.1f,rf::distance(back,front));
    return {center,side,std::clamp(curvature*58.f,-1.f,1.f),closed};
}

inline void paving(Art& a,const Section& start,const Section& end,Route route,float half) {
    const bool racing=northstar::racing(route);
    constexpr std::array<float,northstar::routes.size()> lifts{.031f,.028f,.025f,.022f,.024f,.024f,.017f};
    const auto vertex=[&](const Section& s,float lane) {
        // Pair of polished tyre runs, eased towards the inside of a corner.
        const float d=lane*half+(1.f-std::abs(lane))*s.bend*half*.43f;
        const V3 p=s.at(d,lifts[unsigned(route)]),uv=asphaltUV(p);
        const float shoulder=smooth((std::abs(lane)-.72f)/.28f);
        const float distance=(std::abs(lane*half)-.88f)/.73f;
        const float wear=std::exp(-distance*distance);
        const auto color=asphaltFinish(p,wear*(racing?.9f:.32f),shoulder,0.f,.3f*shoulder,racing?-.09f:.02f);
        return gfx::Vertex{p,northstar::bankNormal(p),color,uv.x,uv.z};
    };
    auto p=vertex(start,-1.f),q=vertex(end,-1.f);
    for (float lane:{-.94f,-.70f,-.40f,-.21f,-.11f,0.f,.11f,.21f,.40f,.70f,.94f,1.f}) {
        const auto r=vertex(end,lane),s=vertex(start,lane);
        a.bucket[CityAsphalt].smoothQuad(p,q,r,s);
        p=s; q=r;
    }
}

// Do not carry boundary paint, raised kerbs, or gravel across another route.
// The distance-to-pavement query is 1-Lipschitz. Half the span therefore
// bounds how much closer an endpoint can lie than this midpoint.
inline float joinGap(V3 p,V3 q,Route own) {
    const auto mid=(p+q)*.5f;
    float gap=1000.f;
    for (const auto other:northstar::routes)
        if (other!=own) gap=std::min(gap,northstar::edge(mid,other));
    return gap-rf::distance(p,q)*.5f;
}

inline void verge(Art& a,const Section& start,const Section& end,Route route,float half,float side,unsigned bay) {
    const auto left=[&](float distance,float height) {return start.at((half+distance)*side,height);};
    const auto right=[&](float distance,float height) {return end.at((half+distance)*side,height);};
    const auto p=left(0,0),q=right(0,0);
    const auto gap=joinGap(p,q,route);
    if (gap<.4f) return;
    // Close the exposed edges down into the recessed turf, including the
    // open grass strips between adjacent sections of the course.
    const auto skirt=[&](float d,float h) {
        a.bucket[Cement].quad(left(d,h),right(d,h),right(d,-.06f),left(d,-.06f),
                            {.51f,.53f,.52f,1},start.side*side);
    };
    skirt(0.f,.022f);
    const auto line=[&](float inner,float outer,Color color) {
        marking(a,left(inner,.037f),right(inner,.037f),right(outer,.037f),left(outer,.037f),color);
    };
    const auto local=(p+q)*.5f-northstar::origin;
    if (route==Route::Pit && side<0 && std::abs(local.x)<78.f) return;
    line(-.35f,-.17f,chalk);
    if (route==Route::Pit || route==Route::Access || gap<1.6f) return;
    const bool oval=route==Route::Oval;
    const auto turn=(start.bend+end.bend)*.5f;
    // Leave the straight's inner verge clear at the pit entrance and gantry.
    const bool grid=oval && std::abs(local.x)<90.f && local.z>0;
    if (grid && side<0) return;
    const bool kerb=oval?std::abs(local.x)>=90.f:std::abs(turn)>.29f;
    if (kerb) {
        // Three facets across each rumble strip, staggered across the length.
        for (int tile=0;tile<2;++tile) {
            const auto c=(tile==0)?signal:chalk;
            const auto facet=[&](float d0,float h0,float d1,float h1) {
                const auto p0=left(d0,h0),q0=right(d0,h0),p1=left(d1,h1),q1=right(d1,h1);
                const auto mid0=(p0+q0)*.5f,mid1=(p1+q1)*.5f;
                const auto normal=rf::normalized(northstar::bankNormal(p0)*(d1-d0)+start.side*((h0-h1)*side));
                a.bucket[White].quad(tile?mid0:p0,tile?q0:mid0,tile?q1:mid1,tile?mid1:p1,c,normal);
            };
            facet(0,.026f,.27f,.077f);
            facet(.27f,.077f,.80f,.066f);
            facet(.80f,.066f,1.08f,.021f);
        }
    }
    const auto width=oval&&side>0?4.7f:2.55f;
    const auto edge=kerb?1.08f:0.f;
    if (gap<width*2.f+.1f) {
        if (gap>(edge+.45f)*2.f) {
            line(edge,edge+.28f,lagoon);
            skirt(edge+.28f,.037f);
        }
        return;
    }
    line(edge,width-.17f,lagoon);
    line(width-.17f,width,chalk);
    skirt(width,.037f);
    if (oval && side>0 && gap>width+1.4f && bay%3u==0u) {
        // Angled runoff markings are inlaid into the strip's outer edge.
        const auto tip=width+.04f;
        marking(a,left(tip,.037f),rf::mix(left(tip,.037f),right(tip,.037f),.38f),
                right(tip+1.23f,.037f),rf::mix(left(tip+1.23f,.037f),right(tip+1.23f,.037f),.62f),chalk);
    }
    const float trap=oval?12.42f:9.12f;
    if (gap<trap+.1f || (oval && side<0)) return;
    const auto runoff=oval?width+1.38f:width;
    const auto extent=[&](const Section& s) {
        return oval?trap:rf::mix(runoff,trap,smooth((-s.bend*side-.23f)/.26f));
    };
    const auto first=extent(start),last=extent(end);
    if (first==runoff && last==runoff) return;
    const auto material=grid?CircuitApron:GravelShoulder;
    const auto color=grid?Color{.75f,.78f,.77f,1}:Color{1.37f,1.23f,.97f,1};
    const auto stone=[&](V3 point) {
        const auto uv=asphaltUV(point)*2.1f;
        return gfx::Vertex{point,northstar::bankNormal(point),color,uv.x,uv.z};
    };
    const int strips=oval && (start.at(17.f,0.f).y!=start.center.y || end.at(17.f,0.f).y!=end.center.y)?8:1;
    auto l=stone(left(runoff,.020f)),r=stone(right(runoff,.020f));
    for (int i=1;i<=strips;++i) {
        const float u=float(i)/float(strips);
        auto nl=stone(left(rf::mix(runoff,first,u),.020f)),nr=stone(right(rf::mix(runoff,last,u),.020f));
        a.bucket[material].smoothQuad(l,r,nr,nl);
        l=nl; r=nr;
    }
}

inline void brakeBoard(Art& a,const Section& s,std::string_view number) {
    const auto foot=s.at(16.55f,0),center=foot+up*1.41f;
    const auto axis=rf::normalized(s.side);
    const auto normal=rf::cross(axis,up);
    const float yaw=std::atan2(normal.x,normal.z);
    for (const float dir:{-.51f,.51f})
        a.cube(WeatheredMetal,foot+axis*dir+up*.64f,{.058f,1.28f,.06f},zinc,yaw);
    a.cube(White,center,{1.44f,.83f,.09f},chalk,yaw);
    lettering(a,Charcoal,number,center+normal*.052f,axis,up,.073f,ink);
}

} // namespace northstar_detail

inline void northstarTrack(Art& a) {
    using namespace northstar_detail;
    for (const auto route:northstar::routes) {
        const bool oval=route==Route::Oval;
        const auto half=northstar::halfWidth(route);
        const auto& path=northstar::path(route);
        auto start=section(path,0,oval);
        float spacing=0.f;
        for (unsigned i=1;i<path.size();++i) {
            const auto end=section(path,i,oval);
            paving(a,start,end,route,half);
            for (float side:{-1.f,1.f}) verge(a,start,end,route,half,side,i);
            if (oval) {
                wall(a,start.at(22.f,0),end.at(22.f,0),i);
            } else if (northstar::racing(route)) {
                const bool outside=route!=Route::Course;
                // Keep the entire guard panel, its posts and floodlight base
                // out of every crossing, runoff strip and public road.
                if (outside) {
                    const auto p=start.at(19.f,0),q=end.at(19.f,0);
                    const auto mid=(p+q)*.5f;
                    if (northstar::reserved(mid,-3.f) && northstar::pavementEdge(mid)>9.f &&
                        northstar::edge(mid,Route::Oval)>18.f && joinGap(p,q,route)>11.f &&
                        northstar::edge(mid,route)<13.f && cityLayout().roadClearance(mid)>7.f) {
                        wall(a,p,q,i,true);
                    }
                }
                spacing+=rf::distance(start.center,end.center);
                if (spacing>=46.f) {
                    const auto foot=start.at(outside?-20.f:20.f,0);
                    if ((!outside?foot.z<northstar::origin.z+146.f:
                         northstar::reserved(foot,-4.f) && northstar::edge(foot,Route::Oval)>19.f &&
                         cityLayout().roadClearance(foot)>5.f) && northstar::pavementEdge(foot)>11.f) {
                        const auto inward=rf::normalized(start.side)*(outside?1.f:-1.f);
                        floodlights(a,foot,inward,rf::cross(inward,up));
                        a.obstacle(foot+up*.66f,{.84f,1.34f,.84f});
                        spacing=0.f;
                    }
                }
            }
            start=end;
        }
    }
    // Place distance boards in metres, independently of mesh tessellation.
    for (float side:{1.f,-1.f}) {
        auto board=[&](float metres,std::string_view text) {
            const auto at=northstar::origin+V3{(90.f-metres)*side,0,260.f*side};
            if (northstar::ovalOpening(at)>2.f) brakeBoard(a,{at,{0,0,side},0.f},text);
        };
        board(150.f,"150");
        board(100.f,"100");
        board(50.f,"50");
    }
    grid(a);
    // Keep racing surfaces and their barriers resident. Art tiles by spatial
    // cell here and releases the road clusters with the other city meshes.
    a.flush(SceneryLayer::Infrastructure);
}

} // namespace relay::scenery
