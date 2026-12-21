#include "junction_lighting.hpp"
#include "street_optics.hpp"
#include "roads.hpp"
#include "furniture.hpp"
#include "signs.hpp"

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr float armReach=1.87f*1.28f;

void addJunctionLight(Art& art,const CityJunction& node,unsigned junction,V3 foot,V3 head,
                      V3 direction,V3 span,unsigned owner,bool shadow,Color tint) {
    const float size=rf::clamp((node.radius-7.f)/11.f);
    // Cross-light the far approaches from each verge. Use short, wide pools
    // on local streets, reserving the longer throw for wide carriageways.
    const float flux=rf::mix(9550.f,24200.f,size);
    const float reach=rf::mix(36.f,64.f,size);
    auto lamp=stripLight(head,rf::normalized(direction),span,.14f,flux,reach,.84f,1.28f,tint);
    lamp.castShadow=shadow;
    lamp.fogScattering=.42f;
    lamp.shadowId=junctionLampBase+art.art.lights.size();
    lamp.shadowBlendFrames=10;
    art.art.intersectionLamps.push_back({junction,foot,unsigned(art.art.lights.size())});
    art.roadsideLight(lamp,owner,true);
}

bool junctionPoleFits(const Art& art,const CityLayout& city,V3 foot) {
    // The airport reserves the whole precinct from ordinary street furniture.
    // Permit its own road lighting only on clear land-side verges.
    const bool precinct=airport::contains(foot,1.33f);
    if (!precinct && !airport::reservesParkway(foot,1.33f)) return streetFixtureFits(art,city,foot,.48f);
    if (precinct && (airport::toLocal(foot).z>=airport::airsideFenceZ || !airport::vehicleAccess(foot,true) ||
        airport::parkingDriveWeight(foot)>.001f)) return false;
    return !city.railway().reserves(foot,1.33f) && !city.occupiesGarage(foot,1.33f) &&
        std::ranges::none_of(city.fuelSites(),[&](const FuelSite& site){ return site.occupies(foot,1.33f); }) &&
        clearFixtureFootprint(art,city,foot,.48f);
}

void overheadLight(Art& art,const CityLayout& city,unsigned index,V3 center,bool solo) {
    const auto& node=city.junctions()[index];
    const float coverage=node.radius+4.f;
    const float height=std::max(10.f,coverage*.79f);
    const auto deck=city.highway().contact(center+up*(height+Highway::deckThickness),0.f);
    const float ceiling=deck?deck->height-Highway::deckThickness-center.y:0.f;
    const auto tint=streetOptic(districtAt(city,center),true,airport::contains(center,1.f)).spectrum;
    if (deck && ceiling>4.7f && ceiling<height+.28f) {
        // A low central downlight leaves the outer lanes in the dark. Spread
        // four fixtures along the actual underside, following grade and bank.
        const auto& road=city.highway().sections()[deck->section];
        const float spacing=node.radius*.48f;
        const auto before=art.art.intersectionLamps.size();
        for (const float along:{-spacing,spacing}) {
            const auto station=road.atRouteDistance(deck->distance+along);
            const float left=road.edge(station,-1.f)+1.f,right=road.edge(station,1.f)-1.f;
            const float span=std::min(spacing,(right-left)*.49f);
            if (span<.6f) continue;
            const float mid=rf::clamp(deck->offset,left+span,right-span);
            for (const float side:{-span,span}) {
                const auto top=station.at(mid+side)-up*Highway::deckThickness;
                auto foot=top;
                foot.y=art.pavingGrid.elevation(city,foot);
                const float clearance=top.y-foot.y-.24f;
                // Keep the casing clear of the banked soffit and any
                // crossing signal arm. Only its centre bracket touches it.
                const auto bottom=top-up*.26f;
                if (clearance<4.4f || !art.fixtureFits(bottom,.65f,.14f)) continue;
                art.reserveFixture(bottom,.65f,.14f);
                art.cube(BridgeSteel,top-up*.06f,{.14f,.12f,.14f},{.28f,.32f,.35f,1});
                art.cube(Charcoal,top-up*.17f,{1.14f,.10f,.54f},{.28f,.32f,.35f,1});
                art.cube(NeutralDiffuser,top-up*.24f,{1.f,.04f,.42f},{.94f,.97f,1,1});
                const auto out=rf::normalized(deck->direction*along+station.right*side);
                auto lamp=stripLight(top-up*.24f,rf::normalized(out*.10f-up),{.46f,0,0},
                    .17f,1.f,2.1f*coverage+clearance,1.22f,1.51f,tint);
                // Four beams overlap heavily on high, narrow spans. Limit
                // their combined center intensity using the inverse square
                // law and the cosine of incidence at the road surface.
                const float h2=clearance*clearance;
                const float distance2=h2+spacing*spacing+span*span;
                const float centerLimit=(solo?9.f:6.f)*distance2*std::sqrt(distance2)/clearance;
                lamp.intensity=std::min((solo?58.f:38.f)*h2,centerLimit);
                lamp.fogScattering=.18f;
                lamp.shadowId=junctionLampBase+art.art.lights.size();
                art.art.intersectionLamps.push_back({index,foot,unsigned(art.art.lights.size())});
                art.roadsideLight(lamp,~0u,true);
            }
        }
        const auto placed=art.art.intersectionLamps.size()-before;
        if (placed) art.flush(SceneryLayer::Infrastructure);
        if (placed==4u) return;
    }
    const float spread=std::atan2(coverage,height);
    const float inner=std::min(1.34f,spread+.035f);
    const float outer=std::min(1.51f,inner+.31f);
    const auto head=center+up*height;
    // Without a safe mounting point, approximate the combined light from
    // the surrounding approaches. No luminous object or collision in mid-air.
    const float strength=solo?.65f:.40f;
    const float candela=strength*std::min(93.f*height*height,
        14.f*std::pow(height*height+coverage*coverage,1.5f)/height);
    auto lamp=stripLight(head,up*-1.f,{.46f,0,0},.17f,1.f,2.1f*coverage+height,inner,outer,tint);
    lamp.intensity=candela;
    lamp.fogScattering=0.f;
    lamp.shadowId=junctionFillBase+art.art.lights.size();
    art.art.intersectionLamps.push_back({index,center,unsigned(art.art.lights.size())});
    art.roadsideLight(lamp,~0u,true);
}

void intersectionLamp(Art& art,const CityJunction& node,unsigned junction,V3 foot,float height,
                      const std::vector<StaticBatch>& model,bool shadow,StreetOptic optic) {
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
        if (part.lampDiffuser) part.material=optic.diffuser(art);
        part.model=transform;
        part.center=rf::transformPoint(transform,part.center);
        const auto e=part.halfExtent;
        part.halfExtent={scale.x*(e.x*cosine+e.z*sine),scale.y*e.y,scale.z*(e.x*sine+e.z*cosine)};
        part.roadsideSign=owner;
        art.art.batches.push_back(std::move(part));
    }
    const float aim=rf::clamp(.85f*rf::flatDistance(head,node.position)/height,.78f,1.32f);
    addJunctionLight(art,node,junction,foot,head-up*(.096f*scale.y),inward*aim-up,
        tangent*.44f,owner,shadow,optic.spectrum);
}
}

void junctionStreetLights(Art& art,const CityLayout& city,const StreetLampMeshes& lamps) {
    for (unsigned index=0;index<city.junctions().size();++index) {
        const auto& node=city.junctions()[index];
        if (node.streets.size()<3u && node.islandRadius<=0.f) continue;
        const float height=std::clamp(7.5f+.46f*node.radius,10.6f,15.8f);
        auto center=node.position;
        center.y=art.pavingGrid.elevation(city,center);
        const auto optic=streetOptic(districtAt(city,center),true,airport::contains(center,1.f));
        V3 first{};
        unsigned count=0;
        const auto place=[&](V3 foot) {
            const auto offset=center-foot;
            const auto inward=rf::normalized(V3{offset.x,0.f,offset.z});
            if (count && rf::dot(inward,first)>-.60f) return false;
            if (rf::flatDistance(foot,center)>node.radius+10.f || std::abs(foot.y-center.y)>3.f) return false;
            const auto arm=inward*armReach;
            const auto peak=foot+up*height;
            if (!junctionPoleFits(art,city,foot) || !art.fixtureFits(foot,.37f,height+.24f) ||
                !art.spanFits(peak,peak+arm,.78f)) return false;
            art.reserveFixture(foot,.37f,height+.24f);
            art.reserveSpan(peak,peak+arm,.78f);
            intersectionLamp(art,node,index,foot,height,lamps[3],count==0u,optic);
            first=inward;
            ++count;
            return true;
        };
        // Prefer diagonal pairs just behind the crossing. A verge is also
        // valid on rural roads without footways. Never place a post on asphalt.
        for (const float advance:{1.65f,3.8f,6.6f}) {
            if (count>=2u) break;
            for (const auto street:node.streets) {
                if (count>=2u) break;
                const auto& road=city.streets()[street];
                const bool start=road.junctions[0]==index;
                const auto& far=city.junctions()[road.junctions[start?1u:0u]];
                const float along=node.radius+advance;
                if (road.rampDirection || along>road.length-far.radius-1.6f) continue;
                const auto& mark=approachMarkings(city,street,start);
                if (mark.crossing>0.f && along>=mark.crossing-.65f && along<=mark.crossing+mark.depth+.65f) continue;
                const float station=start?along:road.length-along;
                for (float side:{1.f,-1.f}) {
                    const float offset=side*(road.halfWidth+std::clamp(road.sidewalk*.58f,1.55f,2.18f));
                    auto foot=road.at(station,offset);
                    if (road.kind==StreetKind::Bridge) foot=bridgeWalkwayPoint(art,city,road,station,offset);
                    else foot.y=art.pavingGrid.elevation(city,foot);
                    if (place(foot)) break;
                }
            }
        }
        // Search the corners of skewed junctions, starting opposite the first lamp.
        for (float distance=node.radius+1.9f;count<2u && distance<node.radius+10.f;distance+=2.5f) {
            const float bearing=count?std::atan2(first.x,first.z):0.f;
            for (int step=0;step<32 && count<2u;++step) {
                const float angle=bearing+rf::pi/16.f*float(step%2?-(step+1)/2:step/2);
                auto foot=center+V3{std::sin(angle)*distance,0.f,std::cos(angle)*distance};
                foot.y=art.pavingGrid.elevation(city,foot);
                place(foot);
            }
        }
        if (count<2u) overheadLight(art,city,index,center,count==0u);
    }
}
}
