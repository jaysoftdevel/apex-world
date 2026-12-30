#include "advertising.hpp"
#include "airport.hpp"
#include "sign_atlas.hpp"
#include "signs.hpp"
#include "roads.hpp"
#include "furniture.hpp"
#include "workshop_advertising.hpp"
#include "obstacle_grid.hpp"

#include <limits>

namespace relay::scenery {
namespace {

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

class WorkshopCampaigns {
public:
    explicit WorkshopCampaigns(const CityLayout& city):city_(city) {}

    const GarageSite* pick(V3 position,unsigned seed) {
        if (seed%5u==0u) return nullptr;
        const GarageSite* selected=nullptr;
        float score=std::numeric_limits<float>::max();
        for (const auto& site:city_.garages()) {
            const auto idx=unsigned(site.workshopBranch());
            if (idx>=counts_.size()) continue;
            const auto cost=rf::flatDistance(site.door,position)+float(counts_[idx])*1710.f;
            if (cost>=score) continue;
            score=cost;
            selected=&site;
        }
        if (selected) ++counts_[unsigned(selected->workshopBranch())];
        return selected;
    }

private:
    const CityLayout& city_;
    std::array<unsigned,unsigned(WorkshopBranch::Count)> counts_{};
};

unsigned workshopId(const GarageSite* site) {
    return site?unsigned(site->workshopBranch()):~0u;
}

void streetPoster(Art& art,V3 base,V3 front,unsigned campaign,const GarageSite* workshop) {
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
        if (workshop) {
            atlasSignFace(art,workshopPosterAtlas,workshopId(workshop),CitySignType::StreetPoster,
                face+panel.normal*.024f,panel.normal,width*.941f,height*.945f);
            continue;
        }
        atlasSignFace(art,adAtlas,campaign,CitySignType::StreetPoster,
            face+up*.29f+panel.normal*.024f,front*side,width*.941f,width*.47f);
        art.bucket[SignLightTrim].quad(panel.at(-.49f,-.09f)+panel.normal*.01f,panel.at(.49f,-.09f)+panel.normal*.01f,
            panel.at(.49f,-.058f)+panel.normal*.01f,panel.at(-.49f,-.058f)+panel.normal*.01f,design.accent,panel.normal);
        signText(art,panel,"GLASSPORT",0,-.265f,.091f,BacklitSign);
        signText(art,panel,design.caption,0,-.48f,.057f,BacklitSign);
    }
    art.obstacle(base+up*1.36f,{width+.108f,1.79f,.19f},yaw);
    art.obstacle(base+up*.32f,{.41f,.64f,.25f},yaw);
    art.art.signs.push_back({center+front*.098f,front,width,height,CitySignType::StreetPoster,campaign,{},workshopId(workshop)});
    art.flush(SceneryLayer::Advertising);
}

// Test the whole illuminated face and maintenance gallery, not only
// ground samples at the edge of the lot. Commit both feet together.
bool reserveBoard(Art& art,const CityLayout& city,const Parcel& site,float height,float bottom) {
    constexpr V3 up{0,1,0};
    const auto middle=site.center-site.front*.27f;
    const auto half=site.right*(site.width*.5f+.10f);
    const auto base=middle+up*(bottom+.12f);
    const int bands=std::max(1,int(std::ceil(height/1.1f)));
    const auto band=[&](int i) { return base+up*((height-.27f)*float(i)/bands); };
    for (int i=0;i<=bands;++i)
        if (!art.spanFits(band(i)-half,band(i)+half,.91f)) return false;
    const auto footing=[&](float side) {
        auto p=site.at(side*site.width,-.31f);
        p.y=city.elevation(p.x,p.z);
        return p;
    };
    const std::array feet{footing(-.29f),footing(.29f)};
    for (auto foot:feet)
        if (!art.fixtureFits(foot,.65f,base.y-foot.y)) return false;
    for (auto foot:feet) art.reserveFixture(foot,.65f,base.y-foot.y);
    for (int i=0;i<=bands;++i) art.reserveSpan(band(i)-half,band(i)+half,.91f);
    return true;
}

void commercialBoard(Art& art,const CityLayout& city,const Parcel& site,float height,float bottom,unsigned campaign,
                     CitySignType type,const GarageSite* workshop,std::optional<V3> approachView={},unsigned motorway=~0u) {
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
    if (workshop) {
        // Preserve the artwork aspect on both wide gantries and town boards.
        constexpr float ratio=float(workshopBoardAtlas.width)/float(workshopBoardAtlas.height);
        const float h=std::min(creativeHeight,width*.966f/ratio);
        atlasSignFace(art,workshopBoardAtlas,workshopId(workshop),type,
            panel.face+front*.054f,front,h*ratio,h);
    } else atlasSignFace(art,large?billboardAtlas:adAtlas,campaign,type,panel.at(visual,0)+front*.054f,
        front,creativeWidth,creativeHeight);
    if (highway && !workshop) {
        constexpr std::array<std::string_view,advertisements.size()> headlines{
            "RACE LIVE","HARBOR","TOURING","FRESH DAILY","TUNING","RIVER ROOMS",
            "TRACK HIRE","LOCAL APPLE","BODY SHOP","BIKE HIRE","NEW MUSIC","ART SHOWS"
        };
        const auto headline=headlines[campaign];
        const float divider=visual+creativeWidth*.5f+.22f;
        const float x=(divider+width*.50f)*.5f,span=width*.50f-divider;
        const RoadPanel caption{panel.face+front*.046f,front,right,width,height};
        const auto paint=caption.face;
        art.bucket[neon(campaign)].quad(paint+right*(divider+.08f)+up*.54f,paint+right*(width*.5f-.21f)+up*.54f,
            paint+right*(width*.5f-.21f)+up*.63f,paint+right*(divider+.08f)+up*.63f,design.accent,front);
        const float letters=std::min(.68f,(span-.18f)*7.f/(6.f*float(headline.size())));
        signText(art,caption,headline,x,-.086f,letters,neon(campaign));
        signText(art,caption,"GLASSPORT",x,-.76f,.31f,BacklitSign);
    }
    for (float end:{-1.f,1.f}) {
        const auto axis=site.center+right*(end*width*.29f)-front*.31f;
        const V3 foot{axis.x,city.elevation(axis.x,axis.z),axis.z};
        const float upright=axis.y+bottom+height*.45f-foot.y;
        const float post=large?.46f:.29f;
        art.rounded(BoardConcrete,foot+up*.17f,{post+.45f,.40f,post+.44f},zinc,yaw);
        art.cube(Galvanized,foot+up*(upright*.5f),{post,upright,post},zinc,yaw);
        art.beam(WeatheredMetal,axis+up*(bottom-.65f),axis-front*.43f+up*(bottom+height*.74f),
            post*.36f,post*.34f,frame);
        art.obstacle((foot+axis+up*bottom)*.5f,{post+.11f,axis.y+bottom-foot.y,post+.10f},yaw);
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
    art.art.signs.push_back({panel.face,front,width,height,type,campaign,approachView,workshopId(workshop),motorway});
    art.flush(large?SceneryLayer::Billboard:SceneryLayer::Advertising);
}

bool boardVisibleFrom(ObstacleGrid& obstacles,V3 eye,V3 target) {
    const auto middle=(eye+target)*.5f;
    const auto delta=target-eye;
    const float halfX=std::abs(delta.x)*.50f,halfZ=std::abs(delta.z)*.50f;
    return !obstacles.any(middle,halfX,halfZ,[&](const WorldObstacle& obstacle) {
        const auto relative=obstacle.position-middle;
        const float reach=obstacle.halfExtent.x+obstacle.halfExtent.z;
        if (std::abs(relative.x)>halfX+reach || std::abs(relative.z)>halfZ+reach) return false;
        const auto hit=rf::rayBox(rf::rotate(eye-obstacle.position,-obstacle.yaw),rf::rotate(delta,-obstacle.yaw),
            {obstacle.halfExtent*-1.f,obstacle.halfExtent});
        return hit>=0.f && hit<=1.f;
    });
}

} // namespace

void cityAdvertising(Art& art,const CityLayout& city,const Parcels& lots) {
    ObstacleGrid obstacles(art.art.obstacles);
    std::vector<V3> posters,boards,largeBoards;
    WorkshopCampaigns workshops(city);
    const auto spaced=[](const auto& points,V3 p,float distance) {
        return std::ranges::none_of(points,[&](V3 other) { return rf::flatDistance(other,p)<distance; });
    };
    const auto vacant=[&](const Parcel& plot,float reach,bool express=false) {
        if ((!express || !airport::reservesParkway(plot.center,2.f)) && lots.occupied(plot)) return false;
        if (city.occupiesService(plot.center,1.4f)) return false;
        if (express) {
            for (float end:{-.29f,.29f})
                if (!streetFixtureFits(art,city,plot.at(end*plot.width,-.31f),.61f)) return false;
        }
        for (const float x:{-.52f,0.f,.52f}) {
            for (const float z:{-.55f,.55f}) {
                const auto p=plot.at(x*plot.width,z*plot.depth);
                if (city.sidewalkClearance(p)<.88f || city.waterDistance(p.x,p.z)<7.f ||
                    city.occupiesService(p,reach) || !streetFixtureFits(art,city,p,reach) ||
                    std::abs(city.elevation(p.x,p.z)-plot.center.y)>(express?1.95f:1.08f)) return false;
            }
        }
        return true;
    };
    const auto& roads=city.streets();
    // The airport expressway is built from city streets rather than elevated
    // highway sections. Give it its own roadside placements and street approaches.
    for (unsigned i=0;i<roads.size();++i) {
        const auto& road=roads[i];
        if (!road.airportExpress) continue;
        const float first=city.junctions()[road.junctions[0]].radius+32.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-32.f;
        if (last<first+18.f) continue;
        for (const float bank:{-1.f,1.f}) {
            for (float station=first+12.f;station<last;station+=35.f) {
                const V3 front=rf::normalized((road.lateral(station)+road.heading(station,true)*.87f)*-bank);
                const auto lane=road.laneCenter(bank>0.f,road.lanesPerDirection()-1u);
                const float upstream=std::clamp(station-bank*39.f,first-21.f,last+21.f);
                auto eye=road.at(upstream,lane);
                eye.y=city.streetElevation(road,upstream,lane)+1.62f;
                for (const float setback:{6.f,10.f,15.f,21.f,32.f}) {
                    auto p=road.at(station,bank*(road.halfWidth+road.vergeWidth(station,bank)+setback));
                    const auto land=city.landUse(p);
                    if (land==LandUse::Airport || land==LandUse::Civic || city.highway().reserves(p,14.f) ||
                        !spaced(largeBoards,p,132.f)) continue;
                    p.y=city.elevation(p.x,p.z);
                    constexpr float width=10.4f,signHeight=4.84f,bottom=4.62f;
                    const Parcel plot{p,front,rf::cross({0,1,0},front),width,2.38f};
                    const auto center=p+V3{0,bottom+signHeight*.5f,0};
                    if (!vacant(plot,.65f,true) || !boardVisibleFrom(obstacles,eye,center) ||
                        rf::dot(rf::normalized(eye-center),front)<.45f) continue;
                    const unsigned seed=i*7751u+unsigned(station)+unsigned(bank>0.f);
                    if (!reserveBoard(art,city,plot,signHeight,bottom)) continue;
                    commercialBoard(art,city,plot,signHeight,bottom,districtCampaign(districtAt(city,p),seed),
                        CitySignType::IlluminatedBillboard,workshops.pick(p,seed),eye);
                    largeBoards.push_back(p);
                    break;
                }
            }
        }
    }
    std::array<unsigned,5> districtBillboards{};
    for (unsigned i=0;i<roads.size();++i) {
        const auto& road=roads[i];
        if (road.rampDirection || road.airportExpress ||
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
                    if (count>=8u || city.landUse(p)==LandUse::Civic || !spaced(largeBoards,p,150.f) ||
                        city.highway().reserves(p,14.f)) continue;
                    p.y=city.elevation(p.x,p.z);
                    const float density=city.urbanDensity(p);
                    const float width=rf::mix(8.65f,13.50f,smooth((density-.25f)/.58f));
                    const float bottom=rf::mix(3.42f,5.68f,density);
                    const Parcel plot{p,front,rf::cross({0,1,0},front),width,2.44f};
                    const auto face=p+V3{0,bottom+width*.25f,0}+front*.22f;
                    if (!vacant(plot,.76f) || !boardVisibleFrom(obstacles,eye,face)) continue;
                    if (!reserveBoard(art,city,plot,width*.50f,bottom)) continue;
                    commercialBoard(art,city,plot,width*.50f,bottom,
                        districtCampaign(district,seed+count),CitySignType::IlluminatedBillboard,workshops.pick(p,seed+count),eye);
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
        if (road.rampDirection || road.kind==StreetKind::Bridge ||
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
                if (art.fixtureFits(p,.73f,2.38f)) {
                    art.reserveFixture(p,.73f,2.38f);
                    streetPoster(art,p,onLevel,campaign,workshops.pick(p,seed));
                    posters.push_back(p);
                }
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
            const float bottom=rf::mix(1.7f,3.10f,random01(seed+71u));
            if (!vacant(plot,.55f) || !reserveBoard(art,city,plot,width*.50f,bottom)) continue;
            commercialBoard(art,city,plot,width*.50f,bottom,campaign,
                CitySignType::DistrictBoard,workshops.pick(p,seed+26u));
            boards.push_back(p);
            break;
        }
    }
    const auto& highway=city.highway();
    for (unsigned index=0;index<highway.sections().size();++index) {
        const auto& road=highway.sections()[index];
        if (!road.mainline()) continue;
        const float pitch=road.ring()?300.f:415.f;
        for (float nominal=194.f;nominal<road.length()-136.f;nominal+=pitch) {
            const unsigned seed=unsigned(nominal)*3701u+index*619u;
            const float preferred=unsigned(nominal/pitch)%2u?1.f:-1.f;
            const auto place=[&](float distance,float side) {
                if (!highway.hasBarrier(index,distance,side)) return false;
                const auto station=road.at(distance);
                const float direction=Highway::travelSign(side);
                const V3 heading=rf::cross(station.right,V3{0,1,0})*direction;
                const V3 front=rf::normalized(heading*-1.f-station.right*(side*.58f));
                const V3 right=rf::cross(V3{0,1,0},front);
                const auto upstream=road.atRouteDistance(distance-direction*54.f);
                const V3 eye=upstream.at(side*Highway::laneCenter(Highway::lanesPerDirection-1u))+V3{0,1.58f,0};
                for (const float setback:{13.4f,19.f,27.f,36.f}) {
                    auto p=station.at(road.edge(station,side)+side*setback);
                    if (!spaced(boards,p,road.ring()?128.f:105.f) || !spaced(largeBoards,p,73.f) ||
                        city.landUse(p)==LandUse::Civic) continue;
                    p.y=city.elevation(p.x,p.z);
                    const auto district=districtAt(city,p);
                    const float width=district==District::Orchard || city.urbanDensity(p)<.31f?10.65f:14.40f;
                    const Parcel plot{p,front,right,width,2.25f};
                    const float bottom=std::max(width>12.f?6.28f:5.21f,station.center.y-p.y+2.25f);
                    const float height=width*(width>12.f?.295f:.315f);
                    if (!vacant(plot,3.35f) || !boardVisibleFrom(obstacles,eye,p+V3{0,bottom+height*.5f,0})) continue;
                    const bool clear=std::ranges::all_of(std::array{-.52f,0.f,.52f},[&](float x) {
                        return !highway.reserves(plot.at(x*width,0),5.2f);
                    });
                    if (!clear || !reserveBoard(art,city,plot,height,bottom)) continue;
                    commercialBoard(art,city,plot,height,bottom,districtCampaign(district,seed+unsigned(nominal/27.f)),
                        CitySignType::BeltwayBillboard,workshops.pick(p,seed),eye,index);
                    boards.push_back(p);
                    return true;
                }
                return false;
            };
            for (const float offset:{0.f,43.f,-47.f,88.f,-91.f})
                if (place(nominal+offset,preferred) || place(nominal+offset,-preferred)) break;
        }
    }
}

} // namespace relay::scenery
