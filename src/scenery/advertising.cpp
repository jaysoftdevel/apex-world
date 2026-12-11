#include "advertising.hpp"
#include "sign_atlas.hpp"
#include "signs.hpp"
#include "roads.hpp"
#include "furniture.hpp"

#include <cstdio>

namespace relay::scenery {

struct Advertisement {
    std::string_view caption;
    Color accent;
};
constexpr std::array advertisements{
    Advertisement{"RACE WEEKEND",{.73f,.90f,.30f,1}}, Advertisement{"HARBOR TERMINAL",{.31f,.85f,.81f,1}},
    Advertisement{"TAKE THE LONG WAY",{.50f,.75f,.91f,1}}, Advertisement{"SHOP LOCAL",{.91f,.65f,.28f,1}},
    Advertisement{"SERVICE AND TUNING",{.94f,.57f,.30f,1}}, Advertisement{"RIVERSIDE ROOMS",{.78f,.57f,.88f,1}},
    Advertisement{"BOOK A SESSION",{.48f,.86f,.57f,1}}, Advertisement{"GLASSPORT ORCHARD",{.90f,.81f,.35f,1}},
    Advertisement{"PAINT AND BODY",{.88f,.47f,.70f,1}}, Advertisement{"RIVER DISTRICT",{.44f,.84f,.92f,1}},
    Advertisement{"FOUNDRY QUAY",{.65f,.47f,.87f,1}}, Advertisement{"EVENING SHOWS",{.88f,.50f,.44f,1}}
};
static_assert(advertisements.size()==adAtlas.size());

unsigned districtCampaign(District district,unsigned seed) {
    constexpr std::array choices{
        std::array{0u,2u,4u,6u}, std::array{4u,8u,9u,10u}, std::array{3u,5u,10u,11u},
        std::array{1u,2u,5u,9u}, std::array{2u,3u,6u,7u}
    };
    const auto& local=choices[unsigned(district)];
    return local[seed%local.size()];
}

void streetPoster(Art& art,V3 base,V3 front,unsigned campaign) {
    const V3 up{0,1,0},right=rf::cross(up,front);
    constexpr float width=1.19f,height=1.73f;
    const float yaw=std::atan2(front.x,front.z);
    const V3 center=base+up*1.35f;
    art.rounded(CastIron,base+up*.091f,{.81f,.16f,.32f},{.70f,.75f,.77f,1},yaw);
    art.rounded(SignHousing,base+up*.42f,{.37f,.79f,.207f},{.66f,.73f,.77f,1},yaw);
    art.rounded(SignHousing,center,{width+.108f,height+.107f,.179f},{.73f,.76f,.76f,1},yaw);
    const auto& design=advertisements[campaign];
    for (const float side:{-1.f,1.f}) {
        const auto face=center+front*(side*.098f);
        const RoadPanel panel{face,front*side,right*side,width,height};
        signRectangle(art,panel,Charcoal,0,0,width,height);
        atlasSignFace(art,adAtlas,campaign,CitySignType::StreetPoster,
            face+up*.29f+front*(side*.008f),front*side,width*.941f,width*.47f);
        art.bucket[SignWhite].quad(panel.at(-.49f,-.09f)+panel.normal*.01f,panel.at(.49f,-.09f)+panel.normal*.01f,
            panel.at(.49f,-.058f)+panel.normal*.01f,panel.at(-.49f,-.058f)+panel.normal*.01f,design.accent,panel.normal);
        signText(art,panel,"GLASSPORT",0,-.265f,.091f);
        signText(art,panel,design.caption,0,-.48f,.057f);
    }
    art.obstacle(base+up*1.36f,{width+.108f,1.79f,.19f},yaw);
    art.obstacle(base+up*.32f,{.41f,.64f,.25f},yaw);
    art.art.signs.push_back({center+front*.098f,front,width,height,CitySignType::StreetPoster,campaign});
    art.flush(SceneryLayer::Advertising);
}

void commercialBoard(Art& art,const Parcel& site,float height,float bottom,unsigned campaign,CitySignType type,
                     std::optional<V3> approachView={}) {
    const bool highway=type==CitySignType::BeltwayBillboard;
    const bool large=highway || type==CitySignType::IlluminatedBillboard;
    const auto& design=advertisements[campaign];
    const V3 up{0,1,0},front=site.front,right=site.right;
    const float width=site.width,yaw=std::atan2(front.x,front.z);
    const V3 center=site.center+up*(bottom+height*.50f);
    const Color zinc{.60f,.68f,.71f,1},frame{.39f,.48f,.52f,1};
    art.rounded(BridgeSteel,center,{width+.18f,height+.18f,.31f},frame,yaw);
    const RoadPanel panel{center+front*.176f,front,right,width,height};
    signRectangle(art,panel,Charcoal,0,0,width,height);
    const float creativeHeight=height*.937f;
    const float creativeWidth=std::min(width*.97f,creativeHeight*2.f);
    const float visual=highway?(creativeWidth-width)*.5f+.135f:0.f;
    const auto& atlas=large?billboardAtlas:campaign%3u!=1u?printAtlas:adAtlas;
    atlasSignFace(art,atlas,campaign,type,panel.at(visual,0)+front*.038f,front,creativeWidth,creativeHeight);
    if (highway) {
        constexpr std::array<std::string_view,advertisements.size()> headlines{
            "RACE LIVE","HARBOR","TOURING","FRESH DAILY","TUNING","RIVER ROOMS",
            "TRACK HIRE","LOCAL APPLE","BODY SHOP","BIKE HIRE","NEW MUSIC","ART SHOWS"
        };
        const auto headline=headlines[campaign];
        const float divider=visual+creativeWidth*.5f+.22f;
        const float x=(divider+width*.50f)*.5f,span=width*.50f-divider;
        const auto paint=panel.face+front*.014f;
        art.bucket[SignWhite].quad(paint+right*(divider+.08f)+up*.54f,paint+right*(width*.5f-.21f)+up*.54f,
            paint+right*(width*.5f-.21f)+up*.63f,paint+right*(divider+.08f)+up*.63f,design.accent,front);
        const float letters=std::min(.68f,(span-.18f)*7.f/(6.f*float(headline.size())));
        signText(art,panel,headline,x,-.086f,letters);
        signText(art,panel,"GLASSPORT",x,-.76f,.31f);
    }
    const float upright=bottom+height*.45f;
    for (float end:{-1.f,1.f}) {
        const auto axis=site.center+right*(end*width*.29f)-front*.31f;
        const float post=large?.46f:.29f;
        art.rounded(BoardConcrete,axis+up*.17f,{post+.45f,.40f,post+.44f},zinc,yaw);
        art.cube(Galvanized,axis+up*(upright*.5f),{post,upright,post},zinc,yaw);
        art.beam(WeatheredMetal,axis+up*(bottom-.65f),axis-front*.43f+up*(bottom+height*.74f),
            post*.36f,post*.34f,frame);
        art.obstacle(axis+up*(bottom*.48f),{post+.11f,bottom*.96f,post+.10f},yaw);
    }
    const auto deck=site.center+up*(bottom-.30f)-front*.54f;
    art.cube(PressedSteel,deck,{width*.94f,.10f,.69f},frame,yaw);
    for (const float y:{.30f,.88f})
        art.beam(Galvanized,deck-right*(width*.47f)-front*.29f+up*y,
            deck+right*(width*.47f)-front*.29f+up*y,.064f,.066f,zinc);
    for (const float x:{-.45f,-.23f,0.f,.23f,.45f})
        art.beam(WeatheredMetal,deck+right*(x*width)-front*.29f,
            deck+right*(x*width)-front*.29f+up*.89f,.049f,.052f,zinc);
    for (const float y:{-.34f,.34f})
        art.cube(WeatheredMetal,center+up*(height*y)-front*.24f,{width*.94f,.122f,.28f},frame,yaw);
    art.art.signs.push_back({panel.face,front,width,height,type,campaign,approachView});
    art.flush(highway?SceneryLayer::Billboard:SceneryLayer::Advertising);
}

bool boardVisibleFrom(const Art& art,V3 eye,V3 target) {
    const auto middle=(eye+target)*.5f;
    const auto delta=target-eye;
    const float halfX=std::abs(delta.x)*.50f,halfZ=std::abs(delta.z)*.50f;
    return std::ranges::none_of(art.art.obstacles,[&](const WorldObstacle& obstacle) {
        const auto relative=obstacle.position-middle;
        const float reach=obstacle.halfExtent.x+obstacle.halfExtent.z;
        if (std::abs(relative.x)>halfX+reach || std::abs(relative.z)>halfZ+reach) return false;
        const auto hit=rf::rayBox(rf::rotate(eye-obstacle.position,-obstacle.yaw),rf::rotate(delta,-obstacle.yaw),
            {obstacle.halfExtent*-1.f,obstacle.halfExtent});
        return hit>=0.f && hit<=1.f;
    });
}

void cityAdvertising(Art& art,const CityLayout& city,const Parcels& lots) {
    std::vector<V3> posters,boards,largeBoards;
    const auto spaced=[](const auto& points,V3 p,float distance) {
        return std::ranges::none_of(points,[&](V3 other) { return rf::flatDistance(other,p)<distance; });
    };
    const auto vacant=[&](const Parcel& plot,float reach) {
        if (lots.occupied(plot) || city.occupiesService(plot.center,1.4f)) return false;
        for (const float x:{-.52f,0.f,.52f}) {
            for (const float z:{-.55f,.55f}) {
                const auto p=plot.at(x*plot.width,z*plot.depth);
                if (city.sidewalkClearance(p)<.88f || city.waterDistance(p.x,p.z)<7.f ||
                    city.occupiesService(p,reach) || !streetFixtureFits(art,city,p,reach) ||
                    std::abs(city.elevation(p.x,p.z)-plot.center.y)>1.08f) return false;
            }
        }
        return true;
    };
    const auto& roads=city.streets();
    std::array<unsigned,5> districtBillboards{};
    for (unsigned i=0;i<roads.size();++i) {
        const auto& road=roads[i];
        if (road.plannedNeighborhood || road.rampDirection ||
            (road.kind!=StreetKind::Avenue && road.kind!=StreetKind::Local) || road.length<80.f)
            continue;
        const float first=city.junctions()[road.junctions[0]].radius+25.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-25.f;
        if (last<first+18.f) continue;
        const unsigned seed=i*35317u+571u;
        const float side=i%2u?1.f:-1.f;
        bool built=false;
        for (const float portion:{.48f,.32f,.68f}) {
            const float station=rf::mix(first,last,portion);
            for (const float bank:{side,-side}) {
                const V3 front=rf::normalized((road.lateral(station)+road.heading(station,true)*.74f)*-bank);
                const float upstream=std::clamp(station-bank*42.f,first-10.f,last+10.f);
                const float lane=road.laneCenter(bank>0.f,0u);
                auto eye=road.at(upstream,lane);
                eye.y=city.streetElevation(road,upstream,lane)+1.62f;
                for (const float setback:{4.8f,8.5f,14.f,19.f}) {
                    auto p=road.at(station,bank*(road.halfWidth+road.vergeWidth(station,bank)+setback));
                    const auto district=districtAt(city,p);
                    auto& count=districtBillboards[unsigned(district)];
                    if (count>=5u || city.landUse(p)==LandUse::Civic || !spaced(largeBoards,p,168.f) ||
                        city.highway().reserves(p,14.f)) continue;
                    p.y=city.elevation(p.x,p.z);
                    const float density=city.urbanDensity(p);
                    const float width=rf::mix(8.65f,13.50f,smooth((density-.25f)/.58f));
                    const float bottom=rf::mix(3.42f,5.68f,density);
                    const Parcel plot{p,front,rf::cross({0,1,0},front),width,2.44f};
                    const auto face=p+V3{0,bottom+width*.25f,0}+front*.22f;
                    if (!vacant(plot,.76f) || !boardVisibleFrom(art,eye,face)) continue;
                    commercialBoard(art,plot,width*.50f,bottom,
                        districtCampaign(district,seed+count),CitySignType::IlluminatedBillboard,eye);
                    largeBoards.push_back(p);
                    ++count;
                    built=true;
                    break;
                }
                if (built) break;
            }
            if (built) break;
        }
    }
    for (unsigned i=0;i<roads.size();++i) {
        const auto& road=roads[i];
        if (road.plannedNeighborhood || road.rampDirection || road.kind==StreetKind::Bridge ||
            road.kind==StreetKind::Drag || road.length<45.f)
            continue;
        const bool arterial=road.kind==StreetKind::Avenue;
        if (!arterial && i%4u!=0u) continue;
        const unsigned seed=i*5131u+977u;
        const float first=city.junctions()[road.junctions[0]].radius+11.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-11.f;
        if (last<first+5.f) continue;
        const float station=rf::mix(first,last,rf::mix(.26f,.75f,random01(seed)));
        const float side=i%2u?1.f:-1.f;
        const float verges=road.vergeWidth(station,side);
        const V3 normal=road.lateral(station)*-side;
        const auto campaign=districtCampaign(districtAt(city,road.at(station)),seed+i/3u);
        if (verges>=3.30f && city.urbanDensity(road.at(station))>.43f) {
            auto p=road.at(station,side*(road.halfWidth+verges-.45f));
            const auto eye=road.at(station-7.f);
            const auto front=rf::normalized(normal+rf::normalized(eye-p)*.21f);
            const V3 onLevel=rf::normalized({front.x,0.f,front.z});
            if (spaced(posters,p,65.f) && city.sidewalkClearance(p)<-.22f &&
                !city.highway().reserves(p,1.18f) && streetFixtureFits(art,city,p,.69f)) {
                p.y=art.pavingGrid.elevation(city,p)+.011f;
                streetPoster(art,p,onLevel,campaign);
                posters.push_back(p);
            }
        }
        if (!arterial && (city.urbanDensity(road.at(station))>.58f || i%3u!=0u)) continue;
        const float width=rf::mix(4.85f,6.65f,random01(seed+39u));
        for (const float offset:{3.55f,7.35f,11.4f}) {
            auto p=road.at(station,side*(road.halfWidth+verges+offset));
            if (!spaced(boards,p,112.f) || !spaced(largeBoards,p,45.f) || city.landUse(p)==LandUse::Civic) break;
            p.y=city.elevation(p.x,p.z);
            const V3 front=rf::normalized(normal-road.heading(station,true)*side*.40f);
            const Parcel plot{p,front,rf::cross({0,1,0},front),width,1.61f};
            if (!vacant(plot,.55f)) continue;
            commercialBoard(art,plot,width*.50f,rf::mix(1.7f,3.10f,random01(seed+71u)),campaign,CitySignType::DistrictBoard);
            boards.push_back(p);
            break;
        }
    }
    const auto& highway=city.highway();
    const auto& ring=highway.sections().front();
    for (float nominal=229.f;nominal<ring.length()-165.f;nominal+=356.f) {
        const unsigned seed=unsigned(nominal)*3701u;
        const float side=unsigned(nominal/356.f)%2u?1.f:-1.f;
        for (const float offset:{0.f,43.f,-47.f,88.f,-91.f}) {
            const float distance=nominal+offset;
            if (!highway.hasBarrier(0,distance,side)) continue;
            const auto station=ring.at(distance);
            const V3 heading=rf::cross(station.right,V3{0,1,0})*Highway::travelSign(side);
            const V3 front=rf::normalized(heading*-1.f-station.right*(side*.63f));
            bool built=false;
            for (const float setback:{15.2f,23.5f,35.6f}) {
                auto p=station.at(ring.edge(station,side)+side*setback);
                if (!spaced(boards,p,150.f) || !spaced(largeBoards,p,108.f) || city.landUse(p)==LandUse::Civic) continue;
                p.y=city.elevation(p.x,p.z);
                const auto district=districtAt(city,p);
                const float width=district==District::Orchard || city.urbanDensity(p)<.31f?10.65f:14.40f;
                const Parcel plot{p,front,rf::cross({0,1,0},front),width,2.25f};
                if (!vacant(plot,3.35f)) continue;
                const float bottom=std::max(width>12.f?6.28f:5.21f,station.center.y-p.y+2.25f);
                commercialBoard(art,plot,width*(width>12.f?.295f:.315f),bottom,
                    districtCampaign(district,seed+unsigned(nominal/27.f)),CitySignType::BeltwayBillboard);
                boards.push_back(p);
                built=true;
                break;
            }
            if (built) break;
        }
    }
}

} // namespace relay::scenery
