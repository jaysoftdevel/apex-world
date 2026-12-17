#include "roads.hpp"
#include "furniture.hpp"
#include "signs.hpp"

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr float poleHeight=10.35f;
constexpr float armReach=1.87f*1.28f;

void intersectionLamp(Art& art,const CityJunction& node,unsigned junction,V3 foot,float height,
                      const std::vector<StaticBatch>& model) {
    const auto offset=node.position-foot;
    const auto inward=rf::normalized(V3{offset.x,0.f,offset.z});
    const auto tangent=rf::cross(inward,up);
    const auto head=foot+inward*armReach+up*height;
    const float yaw=std::atan2(tangent.x,tangent.z);
    const float fixtureHeight=height+.12f;
    const auto owner=art.roadsideProp(foot+up*(fixtureHeight*.5f),{.29f,fixtureHeight,.29f},yaw,
        RoadsideKind::StreetLight);
    const V3 scale{1.28f,height/7.92f,1.28f};
    const auto transform=objectBasis(foot,yaw)*rf::compose({}, {}, scale);
    const float sine=std::abs(std::sin(yaw)),cosine=std::abs(std::cos(yaw));
    for (auto part:model) {
        if (part.lampDiffuser) part.material=art.finish[NeutralDiffuser];
        part.model=transform;
        part.center=rf::transformPoint(transform,part.center);
        const auto e=part.halfExtent;
        part.halfExtent={scale.x*(e.x*cosine+e.z*sine),scale.y*e.y,scale.z*(e.x*sine+e.z*cosine)};
        part.roadsideSign=owner;
        art.art.batches.push_back(std::move(part));
    }
    static const auto tint=gfx::lightColorTemperature(4430.f);
    auto lamp=stripLight(head-up*.16f,inward*.48f-up,tangent*.44f,.14f,5700.f,56.f,.59f,1.12f,tint);
    lamp.castShadow=true;
    lamp.shadowId=5200000u+art.art.lights.size();
    lamp.shadowBlendFrames=10;
    art.art.intersectionLamps.push_back({junction,foot,unsigned(art.art.lights.size())});
    art.roadsideLight(lamp,owner,true);
}
}

void junctionStreetLights(Art& art,const CityLayout& city,const StreetLampMeshes& lamps) {
    for (unsigned index=0;index<city.junctions().size();++index) {
        const auto& node=city.junctions()[index];
        if (node.streets.size()<3u || !city.insideBeltway(node.position)) continue;
        const auto place=[&](V3 foot,float height) {
            if (!streetFixtureFits(art,city,foot,.48f)) return false;
            const auto offset=node.position-foot;
            const auto arm=rf::normalized(V3{offset.x,0.f,offset.z})*armReach;
            for (float t:{0.f,.5f,1.f})
                if (!clearAboveRoad(city.highway(),foot+arm*t,height+.30f,~0u)) return false;
            intersectionLamp(art,node,index,foot,height,lamps[3]);
            return true;
        };
        bool placed=false;
        const auto alongStreet=[&](float advance) {
            for (const auto street:node.streets) {
                const auto& road=city.streets()[street];
                const bool first=road.junctions[0]==index;
                const auto& far=city.junctions()[road.junctions[first?1u:0u]];
                const float along=node.radius+advance;
                if (road.rampDirection || along>road.length-far.radius-1.6f || road.sidewalk<1.6f) continue;
                const auto& mark=approachMarkings(city,street,first);
                if (mark.crossing>0.f && along>=mark.crossing-.65f && along<=mark.crossing+mark.depth+.65f) continue;
                const float station=first?along:road.length-along;
                for (float side:{1.f,-1.f}) {
                    const float offset=side*(road.halfWidth+std::clamp(road.sidewalk*.58f,1.49f,2.18f));
                    auto foot=road.at(station,offset);
                    foot=road.kind==StreetKind::Bridge?bridgeWalkwayPoint(art,city,road,station,offset):foot;
                    if (road.kind!=StreetKind::Bridge) foot.y=art.pavingGrid.elevation(city,foot);
                    if (place(foot,poleHeight)) return true;
                }
            }
            return false;
        };
        for (const float advance:{3.6f,6.8f,9.1f,12.6f,16.3f,20.5f,25.f,31.f}) {
            if (alongStreet(advance)) { placed=true; break; }
        }
        if (placed) continue;
        // Bent approaches can share their pavement corners. Look for an adjacent verge instead.
        for (float distance=node.radius+2.f;!placed && distance<=node.radius+37.f;distance+=2.9f) {
            for (unsigned bearing=0;bearing<32u;++bearing) {
                const float angle=2.f*rf::pi*float(bearing)/32.f;
                auto foot=node.position+V3{std::sin(angle)*distance,0.f,std::cos(angle)*distance};
                if (city.sidewalkClearance(foot)>.35f) continue;
                foot.y=art.pavingGrid.elevation(city,foot);
                if (place(foot,poleHeight)) { placed=true; break; }
            }
        }
    }
}
}
