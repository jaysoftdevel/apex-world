#include "signs.hpp"
#include "highway_panel.hpp"
#include "mesh_lettering.hpp"
#include "furniture.hpp"
#include "props.hpp"
#include "road_rules.hpp"
#include "roads.hpp"

#include <cstdio>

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
                base=place;
                break;
            }
            if (base) break;
        }
        if (!base) continue;
        const auto district=districtAt(city,*base);
        const auto finish=district==District::Eastbank?Color{.34f,.64f,.88f,1}:Color{.35f,.73f,.58f,1};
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
            a.rounded(district==District::Eastbank?RouteBlue:GuideBoard,blade.center,{blade.width,.185f,.041f},finish,yaw);
            a.rounded(Steel,blade.center+up*.091f,{blade.width-.037f,.020f,.047f},galvanised,yaw);
        }
        for (const auto& blade:blades) {
            const float size=std::min(.0205f,(blade.width-.12f)/(6.f*float(blade.name.size())));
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

RoadPanel roadPanel(Art& art,V3 center,V3 normal,float width,float height,Finish color,Finish border) {
    const float yaw=std::atan2(normal.x,normal.z);
    art.rounded(Galvanized,center,{width+.04f,height+.04f,.092f},{.70f,.76f,.79f,1},yaw);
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
    const auto size=std::min(height/7.f,(sign.width-.22f)/(float(text.size())*6.f));
    const auto at=[&](float horizontal,float vertical) {
        return sign.at(x+horizontal*size,y+vertical*size)+sign.normal*.023f;
    };
    art::stencilRuns(text,[&](float left,float right,float top,float bottom) {
        art.bucket[ink].quad(at(left-.16f,top+.036f),at(right+.22f,top+.036f),
            at(right+.22f,bottom-.090f),at(left-.16f,bottom-.090f),{},sign.normal);
    });
}

void signArrow(Art& art,const RoadPanel& panel,float x,float y,V3 direction,float length,Finish ink) {
    const auto center=panel.at(x,y)+panel.normal*.023f;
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

RoadPanel speedSign(Art& art,V3 foot,V3 direction,unsigned kph) {
    signPost(art,foot,2.38f);
    const auto panel=roadPanel(art,foot+V3{0,2.42f,0},direction*-1.f,.72f,.91f,SignWhite,SignBlack);
    signText(art,panel,"SPEED",0,.291f,.131f,SignBlack);
    signText(art,panel,"LIMIT",0,.138f,.131f,SignBlack);
    signText(art,panel,std::to_string(kph),0,-.083f,.234f,SignBlack);
    signText(art,panel,"KM/H",0,-.295f,.102f,SignBlack);
    return panel;
}

std::string_view highwayRouteNumber(const HighwaySection& highway) {
    return highway.ring()?"BELTWAY 40":highway.name.substr(0,highway.name.find(' '));
}

std::string highwayDestination(const HighwaySection& road,float station,float side) {
    std::string destination(highwayRouteNumber(road));
    if (road.ring()) {
        destination+=side>0.f?" INNER":" OUTER";
        return destination;
    }
    const auto forward=rf::cross(road.at(station).right,V3{0,1,0})*Highway::travelSign(side);
    destination+=std::abs(forward.x)>std::abs(forward.z)?(forward.x>0.f?" EAST":" WEST"):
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
                art.flush();
                speedSign(art,foot,road.heading(station,forward),streetSpeedLimitKph(city,road.at(station)));
                ++art.art.streetSigns;
                auto& post=art.art.obstacles.back();
                post.position=foot+V3{0,1.44f,0};
                post.halfExtent.y=1.44f;
                art.registerRoadsideSign();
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
            art.flush();
            signPost(art,foot,2.44f,false);
            const auto normal=direction*-1.f;
            const unsigned owner=art.roadsideProp(foot+V3{0,1.42f,0},{.17f,2.84f,.17f},
                std::atan2(normal.x,normal.z),RoadsideKind::Sign);
            HighwayPanel panel(art,foot+V3{0,2.43f,0},normal,
                ramp.entrance?1.66f:.84f,ramp.entrance?.90f:.84f,
                ramp.entrance?GuideBoard:Vermilion,SignWhite);
            if (ramp.entrance) {
                panel.text(destination,0,.205f,.16f);
                panel.text("ENTRANCE",-.18f,-.163f,.13f);
                panel.arrow(.52f,-.139f,{0,1,0},.26f);
            } else {
                panel.text("DO NOT",0,.215f,.126f);
                panel.rectangle(SignWhite,0,0,.60f,.121f);
                panel.text("ENTER",0,-.218f,.126f);
            }
            panel.publish(owner);
            lightHighwaySign(art,panel.face(),false,owner);
            ++art.art.streetSigns;
            break;
        }
    }
}

} // namespace relay::scenery
