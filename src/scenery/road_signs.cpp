#include "signs.hpp"
#include "highway_panel.hpp"
#include "mesh_lettering.hpp"
#include "furniture.hpp"
#include "props.hpp"
#include "road_markings.hpp"
#include "road_rules.hpp"
#include "roads.hpp"

#include <numbers>

namespace relay::scenery {

void streetNameSigns(Art& a,const CityLayout& city) {
    const V3 up{0,1,0};
    const auto& roads=city.streets();
    for (unsigned i=0;i<city.junctions().size();++i) {
        const auto& junction=city.junctions()[i];
        if (junction.streets.size()<3) continue;
        const bool landmark=i==foundryWestJunction || i==12u || i==277u;
        if (!landmark && i%3u!=0u) continue;
        const auto main=std::find_if(junction.streets.begin(),junction.streets.end(),[&](unsigned id) {
            return roads[id].kind==StreetKind::Avenue && roads[id].sidewalk>=2.46f && !roads[id].name.empty();
        });
        if (main==junction.streets.end()) continue;
        const auto& avenue=roads[*main];
        const auto sideRoad=std::find_if(junction.streets.begin(),junction.streets.end(),[&](unsigned id) {
            return !roads[id].name.empty() && roads[id].name!=avenue.name && roads[id].kind!=StreetKind::Orchard;
        });
        if (sideRoad==junction.streets.end()) continue;
        const auto& cross=roads[*sideRoad];
        const bool forward=avenue.junctions[0]==i;
        std::optional<V3> base;
        float station=0.f;
        for (float advance:{8.3f,12.4f,16.2f}) {
            const float along=junction.radius+advance;
            if (along>avenue.length*.48f) break;
            station=forward?along:avenue.length-along;
            for (float side:{1.f,-1.f}) {
                auto place=avenue.at(station,side*(avenue.halfWidth+1.43f));
                if (city.sidewalkClearance(place)>-.38f || !streetFixtureFits(a,city,place,.39f)) continue;
                place.y=city.elevation(place.x,place.z);
                if (!a.fixtureFits(place,.97f,2.68f)) continue;
                a.reserveFixture(place,.97f,2.68f);
                base=place;
                break;
            }
            if (base) break;
        }
        if (!base) continue;
        const Color galvanised{.69f,.76f,.79f,1};
        a.flush();
        a.cyl(WeatheredMetal,*base+up*1.099f,{.077f,2.198f,.077f},galvanised);
        a.cyl(CastIron,*base+up*.031f,{.192f,.062f,.192f},galvanised);
        a.cyl(Steel,*base+up*2.396f,{.061f,.057f,.061f},galvanised);
        a.obstacle(*base+up*1.29f,{.106f,2.58f,.106f});
        struct Blade {
            std::string_view name;
            V3 center,right,normal;
            float width;
        };
        const auto describe=[&](const CityStreet& road,float along,float height) {
            const V3 right=road.heading(along,true),normal=rf::cross(right,up);
            const float width=std::clamp(.080f*float(road.name.size())+.20f,1.04f,1.85f);
            return Blade{road.name,*base+up*height,right,normal,width};
        };
        const float crossStation=cross.junctions[0]==i?0.f:cross.length;
        const std::array blades{describe(avenue,station,2.51f),describe(cross,crossStation,2.28f)};
        for (const auto& blade:blades) {
            const float yaw=std::atan2(blade.normal.x,blade.normal.z);
            a.rounded(RouteBlue,blade.center,{blade.width,.185f,.041f},{},yaw);
            // These are lettered on both sides. Retain both legends inside a
            // double-sided perimeter extrusion instead of covering one face.
            for (float side:{-1.f,1.f}) {
                a.cube(BrushedAluminum,blade.center+up*(side*.091f),{blade.width+.02f,.017f,.048f},{},yaw);
                a.cube(BrushedAluminum,blade.center+blade.right*(side*blade.width*.50f),{.020f,.165f,.048f},{},yaw);
            }
        }
        for (const auto& blade:blades) {
            const float size=std::min(.0205f,(blade.width-.12f)/art::signWidth(blade.name));
            for (float side:{-1.f,1.f})
                lettering(a,SignWhite,blade.name,blade.center+blade.normal*(side*.029f),blade.right*side,up,size,
                    {.92f,.99f,.93f,1});
        }
        a.registerRoadsideSign();
        a.art.streetSigns+=unsigned(blades.size());
    }
}

void signRectangle(Art& art,const RoadPanel& sign,Finish finish,float x,float y,float width,float height) {
    const float w=width*.5f,h=height*.5f;
    art.bucket[finish].quad(sign.at(x-w,y-h),sign.at(x+w,y-h),sign.at(x+w,y+h),sign.at(x-w,y+h),{},sign.normal);
}

namespace {
// A panel-local frame keeps the brushing horizontal even on curved ramps.
// One material batch includes the rolled lip, reinforcing channels and clips.
struct SignBack {
    MeshBuilder& mesh;
    V3 center,back,right;
    static constexpr V3 up{0,1,0};
    static constexpr Color rim{.92f,.95f,.97f,1}, channel{.66f,.71f,.73f,1}, seam{.25f,.29f,.31f,1};
    V3 at(float x,float y,float depth) const { return center+right*x+up*y+back*depth; }
    UV uv(V3 p) const { return {rf::dot(p-center,right)*.57f,(p.y-center.y)*.93f}; }

    void strip(float x,float y,float halfWidth,float halfHeight,float depth,Color tint) const {
        mesh.quad(at(x-halfWidth,y-halfHeight,depth),at(x+halfWidth,y-halfHeight,depth),
            at(x+halfWidth,y+halfHeight,depth),at(x-halfWidth,y+halfHeight,depth),
            tint,back,halfWidth*1.14f,halfHeight*1.86f);
    }

    void rail(float y,float span) const {
        const float h=span>1.f?.039f:.026f;
        const float depth=span>1.f?.092f:.081f;
        strip(0,y,span,h,depth,channel);
        for (float sign:{-1.f,1.f}) {
            const float edge=y+sign*h,end=span*sign;
            mesh.quad(at(-span,edge,.035f),at(span,edge,.035f),at(span,edge,depth),
                at(-span,edge,depth),sign>0?rim:seam,up*sign,span,.06f);
            mesh.quad(at(end,y-h,.035f),at(end,y+h,.035f),at(end,y+h,depth),
                at(end,y-h,depth),seam,right*sign,.05f,.07f);
        }
        strip(0,y,span-.014f,h*.24f,depth+.003f,seam);
        // Two bright clamp heads straddle each support. Widths match the
        // roadside twin-post pattern and the hangers of the wider gantries.
        const float pitch=span>1.92f?span*.82f:span>1.05f?.94f:0.f;
        for (float side:{-1.f,1.f}) {
            const float x=side*(pitch+.074f);
            strip(x,y,.019f,h*.85f,depth+.006f,rim);
            strip(x,y,.010f,.010f,depth+.009f,seam);
        }
    }

    void curvedEdge(V3 a,V3 b) const {
        const auto rear=center+back*.035f;
        const auto ea=a+back*.089f,eb=b+back*.089f;
        const auto ia=rf::mix(rear,a+back*.072f,.928f),ib=rf::mix(rear,b+back*.072f,.928f);
        mesh.quad(a,b,eb,ea,channel,(a+b)*.5f-center);
        mesh.quad(ea,eb,ib,ia,rim,back);
        mesh.triangle(ia,ib,rear,{},back,uv(ia),uv(ib),uv(rear));
    }
};
}

void signTray(Art& art,V3 center,V3 normal,float width,float height) {
    const SignBack plate{art.bucket[BrushedAluminum],center,normal*-1.f,rf::cross(V3{0,1,0},normal)};
    const float w=width*.5f+.020f,h=height*.5f+.020f;
    const float lip=std::min(.045f,height*.045f);
    // Recessed rear skin and four folded edges. Unlike a scaled bevelled
    // cube, the lip keeps a constant width on 10 m wide motorway signs.
    plate.strip(0,0,w-lip,h-lip,.035f,{});
    const auto ring=[&](float inset,float depth) {
        return std::array{plate.at(inset-w,inset-h,depth),plate.at(w-inset,inset-h,depth),
                          plate.at(w-inset,h-inset,depth),plate.at(inset-w,h-inset,depth)};
    };
    const auto front=ring(0,-.046f),edge=ring(0,.055f),inside=ring(lip,.035f);
    plate.mesh.quad(front[0],front[1],front[2],front[3],SignBack::rim,normal,width*.57f,height*.93f);
    for (unsigned i=0;i<4;++i) {
        const auto j=(i+1u)%4u;
        const float length=i%2u?height:width;
        plate.mesh.quad(front[i],front[j],edge[j],edge[i],SignBack::channel,
            (edge[i]+edge[j])*.5f-center,length*.57f,.10f);
        plate.mesh.quad(edge[i],edge[j],inside[j],inside[i],SignBack::rim,plate.back,length*.57f,lip);
    }
    const auto sheets=unsigned(std::ceil(width/1.76f));
    for (unsigned i=1;i<sheets;++i) {
        const float seam=width*(float(i)/float(sheets)-.5f);
        plate.strip(seam,0,.006f,h-lip,.039f,SignBack::seam);
    }
    for (float side:{-1.f,1.f}) plate.rail(side*height*.28f,width*.441f);
}

RoadPanel roadPanel(Art& art,V3 center,V3 normal,float width,float height,Finish color,Finish border) {
    const float yaw=std::atan2(normal.x,normal.z);
    signTray(art,center,normal,width,height);
    art.rounded(color,center+normal*.048f,{width,height,.026f},{},yaw);
    const RoadPanel panel{center+normal*.064f,normal,rf::cross(V3{0,1,0},normal),width,height};
    const float line=std::min(.045f,height*.040f);
    for (const float side:{-1.f,1.f}) {
        signRectangle(art,panel,border,0,side*(height*.5f-2.f*line),width-4.f*line,line);
        signRectangle(art,panel,border,side*(width*.5f-2.f*line),0,line,height-5.f*line);
    }
    return panel;
}

void signText(Art& art,const RoadPanel& sign,std::string_view text,float x,float y,float height,Finish ink) {
    const float advance=relay::art::signWidth(text);
    if (advance<=0.f) return;
    const float size=std::min(height/7.f,(sign.width-.22f-2.f*std::abs(x))/advance);
    if (size<=0.f) return;
    lettering(art,ink,text,sign.at(x,y)+sign.normal*.004f,sign.right,{0,1,0},size);
}

void signArrow(Art& art,const RoadPanel& panel,float x,float y,V3 direction,float length,Finish ink) {
    const auto center=panel.at(x,y)+panel.normal*.004f;
    const auto wing=rf::cross(direction,panel.normal);
    const auto tail=center-direction*(length*.5f),neck=center+direction*(length*.12f);
    art.bucket[ink].quad(tail-wing*(length*.11f),neck-wing*(length*.11f),
        neck+wing*(length*.11f),tail+wing*(length*.11f),{},panel.normal);
    art.bucket[ink].triangle(neck-wing*(length*.31f),center+direction*(length*.5f),
        neck+wing*(length*.31f),{},panel.normal);
}

void signPost(Art& art,V3 foot,float height,bool collision) {
    art.cyl(Galvanized,foot+V3{0,height*.50f,0},{.083f,height,.083f});
    art.cyl(Steel,foot+V3{0,.073f,0},{.152f,.146f,.152f}, {.77f,.81f,.82f,1});
    if (collision) art.obstacle(foot+V3{0,height*.43f,0},{.12f,height*.86f,.12f});
}

namespace {
RoadPanel roundel(Art& art,V3 center,V3 normal,float diameter,bool speed) {
    const V3 right=rf::cross(V3{0.f,1.f,0.f},normal);
    const RoadPanel panel{center+normal*.037f,normal,right,diameter,diameter};
    constexpr unsigned segments=48u;
    const float radius=diameter*.5f,inner=radius*(speed?.77f:0.f);
    const SignBack rear{art.bucket[BrushedAluminum],center,normal*-1.f,right};
    for (float sign:{-1.f,1.f}) rear.rail(sign*diameter*.20f,diameter*.344f);
    const auto at=[&](unsigned i,float scale) {
        const float angle=2.f*std::numbers::pi_v<float>*float(i)/float(segments);
        return panel.at(std::cos(angle)*scale,std::sin(angle)*scale);
    };
    for (unsigned i=0;i<segments;++i) {
        const auto a=at(i,radius),b=at(i+1u,radius);
        rear.curvedEdge(a,b);
        if (speed) {
            const auto c=at(i+1u,inner),d=at(i,inner);
            art.bucket[Vermilion].quad(a,b,c,d,{},normal);
            art.bucket[SignWhite].triangle(d,c,panel.face,{},normal);
        } else art.bucket[Vermilion].triangle(a,b,panel.face,{},normal);
    }
    return panel;
}

void yieldSign(Art& art,V3 foot,V3 normal) {
    signPost(art,foot-normal*.119f,2.59f,false);
    const V3 center=foot+V3{0.f,2.42f,0.f};
    const V3 right=rf::cross(V3{0.f,1.f,0.f},normal);
    const RoadPanel panel{center+normal*.037f,normal,right,.85f,.74f};
    const std::array edge{panel.at(-.425f,.245f),panel.at(0.f,-.49f),panel.at(.425f,.245f)};
    const SignBack rear{art.bucket[BrushedAluminum],center,normal*-1.f,right};
    rear.rail(.113f,.286f);
    rear.rail(-.12f,.144f);
    for (std::size_t i=0;i<edge.size();++i) {
        const auto a=edge[i],b=edge[(i+1u)%edge.size()];
        const auto c=rf::mix(panel.face,b,.69f),d=rf::mix(panel.face,a,.69f);
        rear.curvedEdge(a,b);
        art.bucket[Vermilion].quad(a,b,c,d,{},normal);
        art.bucket[SignWhite].triangle(d,c,panel.face,{},normal);
    }
}
}

RoadPanel speedRoundel(Art& art,V3 center,V3 normal,float diameter,unsigned kph) {
    const auto panel=roundel(art,center,normal,diameter,true);
    signText(art,panel,std::to_string(kph),0.f,.005f,diameter*.344f,SignBlack);
    return panel;
}

RoadPanel noEntryRoundel(Art& art,V3 center,V3 normal,float diameter) {
    const auto panel=roundel(art,center,normal,diameter,false);
    RoadPanel marking=panel;
    marking.face+=normal*.004f;
    signRectangle(art,marking,SignWhite,0.f,0.f,diameter*.69f,diameter*.19f);
    return panel;
}

std::string metricSignDistance(float metres) {
    if (metres>=1000.f) {
        const int tenths=int(std::lround(metres/100.f));
        if (tenths%10==0) return std::to_string(tenths/10)+" KM";
        return std::to_string(tenths/10)+"."+std::to_string(tenths%10)+" KM";
    }
    return std::to_string(std::max(10,int(std::lround(metres/10.f))*10))+" M";
}

std::string_view highwayRouteNumber(const HighwaySection& highway) {
    return highway.ring()?"M40":highway.name.substr(0,highway.name.find(' '));
}

std::string highwayDestination(const HighwaySection& road,float station,float side) {
    std::string destination(highwayRouteNumber(road));
    if (road.stadiumBranch() && road.connector())
        return destination+(road.interchange==70u?" TO M5":" TO M40");
    if (road.ring()) {
        destination+=side>0.f?" INNER":" OUTER";
        return destination;
    }
    // Give bends a stable destination. A compass reading at the gore can
    // be perpendicular to the actual return junction.
    if (destination=="M3") return side<0.f?"M3 WEST":"M3 NORTH";
    if (destination=="M4") return side<0.f?"M4 EAST":"M4 CITY";
    if (destination=="M6") return side<0.f?"M6 SOUTH":"M6 WEST";
    if (destination=="M5") return side<0.f?"M5 EAST":"M5 NORTH";
    const auto forward=rf::cross(road.at(station).right,V3{0,1,0})*Highway::travelSign(side);
    destination+=std::abs(forward.x)>std::abs(forward.z)?(forward.x<0.f?" EAST":" WEST"):
        (forward.z>0.f?" NORTH":" SOUTH");
    return destination;
}

bool clearAboveRoad(const Highway& highway,V3 foot,float height,unsigned ownSection) {
    const auto deck=highway.contact(foot+V3{0,height+Highway::deckThickness,0},0.f);
    return !deck || deck->section==ownSection || deck->height<foot.y+.10f;
}

void streetTrafficSigns(Art& art,const CityLayout& city) {
    const auto& roads=city.streets();
    for (unsigned i=0;i<roads.size();++i) {
        const auto& road=roads[i];
        const bool avenue=road.kind==StreetKind::Avenue;
        if (road.rampDirection || road.sidewalk<1.78f || i%(avenue?3u:8u)!=0u || road.length<69.f) continue;
        for (const bool forward:{true,false}) {
            const auto& origin=city.junctions()[road.junctions[forward?0u:1u]];
            const float offset=(forward?1.f:-1.f)*(road.halfWidth+std::min(1.82f,road.sidewalk-.28f));
            for (float distance:{21.f,27.f,34.f}) {
                const float along=origin.radius+distance;
                if (along>road.length*.66f) break;
                const float station=forward?along:road.length-along;
                auto foot=road.at(station,offset);
                if (!streetFixtureFits(art,city,foot,.35f) || city.sidewalkClearance(foot)>-.22f) continue;
                foot.y=art.pavingGrid.elevation(city,foot);
                if (!art.fixtureFits(foot,.46f,2.90f)) continue;
                art.reserveFixture(foot,.46f,2.90f);
                art.flush();
                const auto normal=road.heading(station,forward)*-1.f;
                signPost(art,foot-normal*.119f,2.63f);
                speedRoundel(art,foot+V3{0.f,2.42f,0.f},normal,
                    .78f,streetSpeedLimitKph(city,road.at(station)));
                ++art.art.streetSigns;
                auto& post=art.art.obstacles.back();
                post.position=foot-normal*.119f+V3{0,1.44f,0};
                post.halfExtent.y=1.44f;
                art.registerRoadsideSign();
                break;
            }
        }
    }
    for (unsigned i=0;i<roads.size();++i) {
        const auto& road=roads[i];
        if (road.length<41.f || road.kind==StreetKind::Drag || road.sidewalk<.8f) continue;
        for (const bool forward:{true,false}) {
            if (road.travelDirection() && forward!=(road.travelDirection()>0)) continue;
            const unsigned end=road.junctions[forward?1u:0u];
            const auto& junction=city.junctions()[end];
            const auto& markings=approachMarkings(city,i,!forward);
            if (!markings.giveWay) continue;
            for (float setback:{1.8f,3.8f,6.f}) {
                const float along=junction.radius+setback;
                if (along>road.length*.43f) break;
                const float station=forward?road.length-along:along;
                const float offset=(forward?1.f:-1.f)*(road.halfWidth+std::min(1.37f,road.sidewalk-.23f));
                auto foot=road.at(station,offset);
                if (!streetFixtureFits(art,city,foot,.38f) || !clearAboveRoad(city.highway(),foot,3.f)) continue;
                foot.y=art.pavingGrid.elevation(city,foot);
                const auto normal=road.heading(station,forward)*-1.f;
                if (!art.fixtureFits(foot,.53f,3.05f)) continue;
                art.reserveFixture(foot,.53f,3.05f);
                art.flush();
                yieldSign(art,foot,normal);
                const auto owner=art.roadsideProp(foot-normal*.119f+V3{0.f,1.43f,0.f},{.15f,2.86f,.15f},
                    std::atan2(normal.x,normal.z),RoadsideKind::Sign);
                art.flushRoadside(owner);
                ++art.art.streetSigns;
                break;
            }
        }
    }
    const auto& highways=city.highway().sections();
    for (const auto& ramp:highways) {
        if (ramp.mainline() || ramp.connector()) continue;
        const auto& feeder=roads[ramp.street];
        const auto& junction=city.junctions()[feeder.junctions[0]];
        const auto destination=highwayDestination(highways[ramp.mergeHighway],ramp.mergeDistance,ramp.mergeSide);
        const float base=std::min(feeder.length*.69f,junction.radius+7.f);
        for (const float adjustment:{0.f,5.f,-5.f,10.f,-9.f}) {
            const float station=base+adjustment;
            if (station<3.f || station>feeder.length-3.f) continue;
            const auto direction=feeder.heading(station,true);
            auto foot=feeder.at(station,feeder.halfWidth+1.82f);
            if (!streetFixtureFits(art,city,foot,.38f)) continue;
            foot.y=art.pavingGrid.elevation(city,foot);
            const float radius=ramp.entrance?.91f:.49f;
            if (!art.fixtureFits(foot,radius,3.f)) continue;
            art.reserveFixture(foot,radius,3.f);
            art.flush();
            const auto normal=direction*-1.f;
            signPost(art,foot-normal*.119f,2.74f,false);
            const unsigned owner=art.roadsideProp(foot-normal*.119f+V3{0,1.42f,0},{.17f,2.84f,.17f},
                std::atan2(normal.x,normal.z),RoadsideKind::Sign);
            if (ramp.entrance) {
                HighwayPanel panel(art,foot+V3{0,2.43f,0},normal,1.66f,.90f);
                panel.text(destination,0,.205f,.16f);
                panel.motorway(-.48f,-.147f,.31f);
                panel.arrow(.48f,-.139f,{0,1,0},.29f);
                panel.publish(owner);
                lightHighwaySign(art,panel.face(),false,owner);
            } else {
                const auto panel=noEntryRoundel(art,foot+V3{0,2.43f,0},normal,.84f);
                lightHighwaySign(art,panel,false,owner);
            }
            ++art.art.streetSigns;
            break;
        }
    }
}

} // namespace relay::scenery
