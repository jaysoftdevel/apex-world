#include "city_destinations.hpp"
#include "parcels.hpp"

namespace relay::scenery {
namespace {

constexpr Color limestone{.93f,.87f,.73f,1}, sandstone{.86f,.70f,.53f,1};
constexpr Color bronze{.48f,.65f,.56f,1}, trim{.71f,.78f,.76f,1};
constexpr Color warmWhite{.92f,.88f,.74f,1}, roadWhite{.85f,.88f,.81f,1};

void nameboard(Art& a,std::string_view label,V3 center,float width,float height,Color ink=warmWhite) {
    a.rounded(WeatheredMetal,center,{width,height,.16f},{.70f,.63f,.50f,1});
    a.rounded(Charcoal,center+V3{0,0,.085f},{width-.16f,height-.16f,.037f});
    const float size=std::min(height*.088f,width/(6.f*float(label.size())));
    lettering(a,AmberLamp,label,center+V3{0,0,.110f},{1,0,0},{0,1,0},size,ink);
}

void wheelLine(Art& a,float x,float z,float width,float length,Color color=roadWhite) {
    const V3 p{x,.039f,z},u{width*.5f,0,0},v{0,0,length*.5f};
    a.bucket[RoadPaint].quad(p-u-v,p-u+v,p+u+v,p+u-v,color,{0,1,0});
}

void monumentSpots(Art& a,const CityDestination& site,float x,float z,float height) {
    const bool tall=height>13.f;
    for (float side:{-1.f,1.f}) for (float depth:{-1.f,1.f}) {
        const V3 housing{side*x,.21f,depth*z-12.f};
        const auto aim=V3{side*x*.53f,height*(depth>0.f?.60f:.49f),-12.f};
        const V3 direction=rf::normalized(aim-housing);
        a.rounded(WeatheredMetal,housing,{.44f,.42f,.47f},{.73f,.70f,.63f,1});
        a.cube(WarmDiffuser,housing+V3{0,.216f,0},{.31f,.032f,.30f});
        a.obstacle(housing,{.44f,.42f,.47f});
        const auto source=site.at(housing.x,housing.z)+V3{0,.46f,0};
        const V3 beam=site.right*direction.x+V3{0,direction.y,0}+site.outward*direction.z;
        // The narrow cone keeps the stone bright at short throw with a softer highlight.
        auto spotlight=gfx::spotLightLumens(source,beam,tall?285.f:155.f,
            tall?32.f:22.f,.255f,.57f,gfx::lightColorTemperature(depth>0.f?2960.f:3450.f));
        spotlight.fogScattering=.18f;
        a.art.monumentSpots.push_back(spotlight);
    }
}

void memorialArch(Art& a,const CityDestination& site) {
    constexpr float base=-12.f,spring=5.1f,inner=3.45f,outer=4.98f,front=1.62f;
    for (float side:{-1.f,1.f}) {
        const float x=side*4.28f;
        for (int course=0;course<9;++course) {
            const float size=course==0?2.36f:1.75f;
            a.rounded(RusticatedStone,{x,.29f+float(course)*.565f,base},{size,.568f,front*2.f+.14f},
                colored(limestone,.88f+.10f*random01(unsigned(course)*27u+117u)));
        }
        a.obstacle({x,2.52f,base},{1.91f,5.04f,3.55f});
        a.rounded(FoundryStone,{x,4.92f,base},{2.18f,.31f,3.51f},sandstone);
        for (float z:{-1.f,1.f}) {
            a.rounded(FoundryStone,{x,2.46f,base+z*front},{.88f,3.43f,.39f},limestone);
            a.rounded(OxidizedZinc,{x,2.95f,base+z*(front+.205f)},{.70f,1.08f,.062f},bronze);
        }
    }
    auto& ring=a.bucket[FoundryStone];
    constexpr unsigned stones=19;
    const auto at=[&](float radius,float theta,float z) {
        return V3{radius*std::cos(theta),spring+radius*std::sin(theta),base+z};
    };
    for (unsigned i=0;i<stones;++i) {
        const float begin=rf::pi*float(i)/stones+.003f,end=rf::pi*float(i+1u)/stones-.003f;
        const float depth=i==stones/2u?front+.14f:front;
        const Color stone=colored(limestone,.86f+.12f*random01(i*39u+25u));
        for (float face:{-1.f,1.f})
            ring.quad(at(inner,begin,face*depth),at(outer,begin,face*depth),
                at(outer,end,face*depth),at(inner,end,face*depth),stone,{0,0,face});
        ring.quad(at(inner,begin,-depth),at(inner,end,-depth),at(inner,end,depth),at(inner,begin,depth),
            sandstone,{-std::cos((begin+end)*.5f),-std::sin((begin+end)*.5f),0});
        ring.quad(at(outer,begin,-depth),at(outer,end,-depth),at(outer,end,depth),at(outer,begin,depth),
            sandstone,{std::cos((begin+end)*.5f),std::sin((begin+end)*.5f),0});
    }
    a.rounded(FoundryStone,{0,9.79f,base},{10.24f,.53f,3.71f},limestone);
    a.rounded(FoundryStone,{0,10.18f,base},{10.62f,.34f,3.88f},sandstone);
    a.rounded(CopperPanel,{0,10.44f,base},{9.32f,.21f,3.02f},bronze);
    nameboard(a,"MARINERS' MEMORIAL  1874",{0,9.60f,base+1.93f},7.4f,.55f);
    monumentSpots(a,site,6.85f,4.2f,10.55f);
}

void foundersColumn(Art& a,const CityDestination& site) {
    constexpr V3 center{0,0,-12};
    for (int stair=0;stair<5;++stair) {
        const float width=8.6f-.82f*float(stair);
        a.rounded(FoundryStone,center+V3{0,.11f+float(stair)*.22f,0},{width,.224f,width},limestone);
    }
    for (float side:{-1.f,1.f}) {
        a.rounded(FoundryStone,center+V3{0,1.51f+side*.38f,0},{4.24f,.31f,4.24f},sandstone);
        a.cyl(FoundryStone,center+V3{0,2.65f+side*.37f,0},{3.47f,.20f,3.47f},limestone);
    }
    a.rounded(RusticatedStone,center+V3{0,1.49f,0},{3.84f,1.32f,3.84f},limestone);
    a.obstacle(center+V3{0,.60f,0},{6.95f,1.20f,6.95f});
    a.cyl(FoundryStone,center+V3{0,8.52f,0},{2.74f,11.44f,2.74f},limestone);
    for (unsigned flute=0;flute<16u;++flute) {
        const float phase=2.f*rf::pi*float(flute)/16.f;
        const auto offset=V3{1.35f*std::cos(phase),0,1.35f*std::sin(phase)};
        a.cyl(RusticatedStone,center+offset+V3{0,8.43f,0},{.17f,10.96f,.17f},sandstone);
    }
    for (float collar:{3.07f,13.43f,14.01f,14.35f})
        a.cyl(FoundryStone,center+V3{0,collar,0},{3.15f,.25f,3.15f},limestone);
    a.rounded(FoundryStone,center+V3{0,14.64f,0},{3.20f,.34f,3.20f},sandstone);
    a.cyl(OxidizedZinc,center+V3{0,14.91f,0},{1.72f,.24f,1.72f},bronze);
    a.pipe(CopperPanel,std::array{center+V3{0,15,0},center+V3{0,17.4f,0}},.14f,bronze);
    for (float side:{-1.f,1.f}) {
        const V3 p=center+V3{0,15.38f,0},q=center+V3{0,17.28f,0};
        a.bucket[CopperPanel].triangle(p,q,center+V3{side*1.03f,15.38f,0},{.73f,.70f,.48f,1},{0,0,side});
    }
    nameboard(a,"FOUNDERS' COLUMN  1828",{0,1.57f,center.z+2.10f},3.45f,.73f);
    monumentSpots(a,site,5.2f,4.95f,17.4f);
}

void beaconTower(Art& a,const CityDestination& site) {
    constexpr V3 center{0,0,-12};
    a.rounded(RusticatedStone,center+V3{0,1.28f,0},{6.6f,2.56f,6.6f},sandstone);
    a.obstacle(center+V3{0,1.35f,0},{6.58f,2.70f,6.58f});
    a.rounded(FoundryStone,center+V3{0,6.06f,0},{4.83f,9.68f,4.83f},limestone);
    a.cyl(RusticatedStone,center+V3{0,14.30f,0},{5.22f,8.98f,5.22f},limestone);
    for (float level:{2.50f,10.83f,18.48f})
        a.rounded(FoundryStone,center+V3{0,level,0},{5.44f,.43f,5.44f},sandstone);
    a.cyl(CopperPanel,center+V3{0,18.76f,0},{7.25f,.31f,7.25f},bronze);
    for (unsigned bay=0;bay<12u;++bay) {
        const float phase=float(bay)*rf::pi/6.f;
        const auto edge=rf::rotate({0,0,2.52f},phase);
        a.cyl(OxidizedZinc,center+edge+V3{0,20.02f,0},{.23f,2.86f,.23f},bronze);
        a.cyl(Steel,center+edge*1.34f+V3{0,19.24f,0},{.082f,.95f,.082f},trim);
        a.beam(Steel,center+edge*1.34f+V3{0,19.73f,0},
            center+rf::rotate(edge,rf::pi/6.f)*1.34f+V3{0,19.73f,0},.091f,.091f,trim);
    }
    a.cyl(WarmWindow,center+V3{0,20.11f,0},{4.80f,2.44f,4.80f},{.98f,.80f,.58f,1});
    a.cyl(CopperPanel,center+V3{0,21.58f,0},{5.60f,.30f,5.60f},bronze);
    a.bucket[CopperPanel].add(a.crown,rf::compose(center+V3{0,21.68f,0},{},{4.96f,2.08f,4.96f}),bronze);
    a.cyl(CopperPanel,center+V3{0,23.12f,0},{.18f,1.43f,.18f},bronze);
    nameboard(a,"EASTBANK BEACON  1891",{0,1.44f,center.z+3.41f},5.35f,1.f);
    monumentSpots(a,site,4.85f,4.85f,23.8f);
}

void treatyPavilion(Art& a,const CityDestination& site) {
    constexpr V3 center{0,0,-12};
    for (unsigned tier=0;tier<3u;++tier) {
        const float width=11.2f-.73f*float(tier);
        a.cyl(FoundryStone,center+V3{0,.106f+.21f*float(tier),0},{width,.224f,width},limestone);
    }
    a.obstacle(center+V3{0,.31f,0},{8.9f,.62f,8.9f});
    for (unsigned column=0;column<10u;++column) {
        const float angle=2.f*rf::pi*float(column)/10.f;
        const auto pier=center+rf::rotate({0,0,4.25f},angle);
        a.cyl(FoundryStone,pier+V3{0,2.69f,0},{.47f,4.08f,.47f},limestone);
        for (float level:{.76f,4.78f}) a.cyl(FoundryStone,pier+V3{0,level,0},{.79f,.25f,.79f},sandstone);
    }
    a.cyl(FoundryStone,center+V3{0,5.05f,0},{10.22f,.46f,10.22f},limestone);
    a.cyl(CopperPanel,center+V3{0,5.38f,0},{9.68f,.27f,9.68f},bronze);
    a.bucket[CopperPanel].add(a.crown,rf::compose(center+V3{0,5.51f,0},{},{9.30f,4.6f,9.30f}),bronze);
    for (unsigned rib=0;rib<10u;++rib) {
        std::array<V3,11> roof;
        for (unsigned point=0;point<roof.size();++point) {
            const float theta=rf::pi*.5f*float(point)/float(roof.size()-1u);
            roof[point]=center+rf::rotate({0,5.51f+2.32f*std::sin(theta),4.66f*std::cos(theta)},
                2.f*rf::pi*float(rib)/10.f);
        }
        a.pipe(OxidizedZinc,roof,.055f,{.80f,.72f,.57f,1});
    }
    a.cyl(CopperPanel,center+V3{0,8.23f,0},{.29f,.95f,.29f},bronze);
    nameboard(a,"TREATY GARDEN  1912",{0,.82f,center.z+4.0f},2.70f,.61f);
    monumentSpots(a,site,5.65f,4.95f,8.8f);
}

void windowBay(Art& a,V3 center,float width,float height,float yaw,unsigned seed,Color border) {
    const auto glass=rf::rotate({0,0,.14f},yaw);
    a.rounded(WeatheredMetal,center,{width+.14f,height+.15f,.18f},border,yaw);
    a.cube(seed%7u<2u?WarmWindow:Glass,center+glass,{width,height,.092f},
        seed%7u<2u?Color{.55f,.52f,.40f,1}:Color{.60f,.72f,.77f,1},yaw);
    a.cube(WeatheredMetal,center+glass*1.53f,{.071f,height,.063f},border,yaw);
}

void cityHotel(Art& a,const CityDestination& site) {
    const bool regent=site.design==0u;
    const Color tone=regent?limestone:Color{.67f,.77f,.78f,1};
    const Finish wall=regent?CreamBrick:RibbedConcrete;
    const float height=regent?35.f:44.f;
    constexpr float front=-18.7f,back=-43.2f;
    const float building=(front+back)*.5f;
    a.cube(wall,{0,height*.5f-.19f,building},{49.f,height+.40f,back*-1.f+front+.12f},tone);
    a.obstacle({0,height*.5f,building},{49.f,height,front-back});
    a.rounded(FoundryStone,{0,2.6f,front-.13f},{51.9f,5.5f,.66f},tone);
    a.rounded(TowerBand,{0,5.76f,building},{50.25f,.82f,front-back+1.37f},tone);
    a.rounded(TowerBand,{0,height-.32f,building},{50.4f,.74f,front-back+1.48f},tone);
    if (regent) {
        a.rounded(CopperPanel,{0,height+1.61f,building},{45.3f,3.15f,front-back-2.11f},bronze);
        a.rounded(MarineSteel,{0,height+3.32f,building},{33.2f,.31f,front-back-6.02f},bronze);
    } else {
        a.rounded(BridgeSteel,{0,height+.63f,building},{41.3f,1.18f,front-back-2.7f},{.69f,.75f,.73f,1});
        a.cube(SpandrelGlass,{0,height+1.75f,building},{25.7f,2.13f,front-back-6.f},{.57f,.71f,.76f,1});
    }
    const unsigned levels=regent?8u:11u;
    for (unsigned level=0;level<levels;++level) {
        const float y=8.28f+float(level)*3.11f;
        for (int bay=-7;bay<=7;++bay) for (const float face:{-1.f,1.f}) {
            const float x=float(bay)*3.12f,z=face>0.f?front:back;
            const unsigned seed=unsigned(bay+9)*181u+level*37u+unsigned(face>0)*71u;
            windowBay(a,{x,y,z+face*.12f},regent?1.84f:2.79f,regent?2.12f:2.57f,
                face>0.f?0.f:rf::pi,seed,tone);
        }
        for (int bay=-3;bay<=3;++bay) for (const float side:{-1.f,1.f}) {
            const auto seed=unsigned(bay+3)*377u+level*49u;
            windowBay(a,{side*24.61f,y,building+float(bay)*3.10f},1.87f,2.25f,side*rf::pi*.5f,seed,tone);
        }
    }
    for (int bay=-6;bay<=6;++bay) {
        const float x=float(bay)*3.58f;
        windowBay(a,{x,2.47f,front+.18f},3.09f,4.06f,0.f,unsigned(bay+8),trim);
    }
    // Columns stay by the footway so the taxi lane remains clear beneath the porte cochere.
    a.rounded(regent?CopperPanel:BridgeSteel,{0,4.72f,-13.65f},{34.1f,.49f,10.6f},tone);
    for (float x:{-15.5f,15.5f}) for (float z:{-17.5f,-9.24f}) {
        a.rounded(FoundryStone,{x,2.20f,z},{.53f,4.4f,.53f},tone);
        a.obstacle({x,2.20f,z},{.53f,4.4f,.53f});
    }
    for (float x:{-10.6f,0.f,10.6f}) {
        a.cube(WarmDiffuser,{x,4.442f,-13.33f},{2.36f,.04f,.21f});
        a.art.lights.push_back(stripLight({x,4.39f,-13.33f},{0,-1,0},{1.18f,0,0},.1f,910.f,12.f,
            .38f,1.13f,gfx::lightColorTemperature(3200.f)));
    }
    nameboard(a,regent?"THE REGENT HOTEL":"RIVERSIDE GRAND HOTEL",{0,5.08f,-8.38f},18.45f,1.05f);
    for (float side:{-1.f,1.f}) {
        const float x=side*site.throatOffset();
        wheelLine(a,x,-2.16f,.105f,4.32f);
        wheelLine(a,side*10.f,-12.56f,3.1f,.105f);
        for (int stripe=0;stripe<4;++stripe)
            wheelLine(a,x+(.36f*float(stripe)-.54f),-5.3f,.21f,1.3f);
        a.rounded(FoundryStone,{side*25.8f,.46f,-9.f},{3.12f,.88f,5.51f},tone);
        a.obstacle({side*25.8f,.46f,-9.f},{3.12f,.88f,5.51f});
    }
    // The lane marks distinguish the street-side entrance and exit of the drop-off loop.
    nameboard(a,"DROP OFF",{21.86f,1.29f,-1.05f},2.04f,.38f);
    nameboard(a,"EXIT",{-21.86f,1.29f,-1.05f},1.65f,.38f);
    for (float side:{-1.f,1.f}) a.cube(Steel,{side*21.86f,.55f,-1.05f},{.13f,1.10f,.13f},trim);
}

void cityMall(Art& a,const CityDestination& site) {
    const bool meridian=site.design==0u;
    const Finish wall=meridian?BoardConcrete:TerracottaRoof;
    const Color tone=meridian?Color{.74f,.85f,.89f,1}:Color{.85f,.70f,.58f,1};
    constexpr float top=12.8f,front=-6.7f,back=-58.1f,center=(front+back)*.5f;
    for (const auto& wing:std::array{std::pair{-42.3f,24.f},std::pair{-11.5f,18.4f}}) {
        const auto [x,width]=wing;
        a.rounded(wall,{x,top*.5f-.12f,center},{width,top+.29f,front-back},tone);
        a.obstacle({x,top*.5f,center},{width,top,front-back});
        a.rounded(MarineSteel,{x,top+.25f,center},{width+.62f,.65f,front-back+1.03f},trim);
        for (int floor=0;floor<3;++floor) for (int bay=-2;bay<=2;++bay) {
            const float bx=x+float(bay)*width*.177f,y=2.23f+float(floor)*3.66f;
            windowBay(a,{bx,y,front+.19f},width*.147f,2.86f,0.f,unsigned(bay+2+floor*9),trim);
        }
        const float side=x<-25.f?1.f:-1.f;
        for (int bay=0;bay<12;++bay) {
            const float z=front-2.15f-float(bay)*4.08f;
            windowBay(a,{x+side*(width*.5f+.18f),2.08f,z},3.60f,3.25f,side*rf::pi*.5f,
                unsigned(bay)+1u,trim);
            a.cube(TowerBand,{x+side*(width*.5f+.26f),3.88f,z},{.35f,.17f,3.88f},tone);
        }
        a.cube(CorrugatedMetal,{x,top+.83f,center-5.9f},{width*.47f,.81f,21.8f},trim);
    }
    constexpr float aisleX=-25.5f;
    // Entry and rear portal open into a sheltered two-way valet and retail arcade.
    a.rounded(BridgeSteel,{aisleX,8.30f,center},{11.37f,.48f,front-back+.65f},tone);
    for (unsigned rib=0;rib<12u;++rib) {
        const float z=front-float(rib)*4.47f;
        a.beam(BridgeSteel,{aisleX-4.9f,7.85f,z},{aisleX+4.9f,7.85f,z},.28f,.42f,trim);
        a.cube(NeutralDiffuser,{aisleX,7.565f,z},{6.8f,.078f,.16f});
        if (rib%3u==1u) a.art.lights.push_back(stripLight({aisleX,7.49f,z},{0,-1,0},{2.6f,0,0},.08f,
            1750.f,20.f,.28f,.95f,gfx::lightColorTemperature(3860.f)));
    }
    nameboard(a,meridian?"MERIDIAN GALLERIA":"HARBOUR EXCHANGE",{aisleX,6.26f,front+.38f},10.8f,1.30f);
    nameboard(a,"VALET / GALLERIA",{aisleX,4.72f,front+.38f},8.3f,.61f);
    for (int i=0;i<11;++i) wheelLine(a,aisleX,front-2.1f-float(i)*4.35f,.115f,2.45f);
    const auto floor=[&](float x,float z) { return site.at(aisleX+x,z)+V3{0,.018f,0}; };
    a.art.promenade.addStackedQuad(floor(-4.3f,front),floor(-4.3f,back),floor(4.3f,back),floor(4.3f,front),true);
}

void markBuilding(Art& a,const CityLayout& city,const CityDestination& site,float x,float z,float width,float depth,V3 door) {
    const auto& street=city.streets()[site.approach.street];
    const auto along=street.project(door).along;
    auto curb=street.at(along,site.streetSide*(street.halfWidth+street.vergeWidth(along,site.streetSide)-.23f));
    curb.y=a.pavingGrid.elevation(city,curb)+.022f;
    MapBuilding plot{};
    plot.center=site.at(x,z);
    plot.front=site.outward;
    plot.right=site.right;
    plot.halfWidth=width*.5f;
    plot.halfDepth=depth*.5f;
    plot.landmark=true;
    plot.sourceStreet=site.approach.street;
    plot.streetAccess=MapStreetAccess{door,curb};
    plot.commercial=site.commercial();
    a.art.mapBuildings.push_back(plot);
    ++a.art.buildings;
    if (city.landUse(plot.center)!=LandUse::City) ++a.art.outerBuildings;
    if (!site.commercial()) {
        const Parcel walk{(door+curb)*.5f,site.outward,site.right,2.4f,rf::flatDistance(door,curb)};
        paveStreetAccess(a,city,Frontage{{door,curb},walk},FoundryPaving,false);
    }
}

} // namespace

void buildCityDestinations(Art& a,const CityLayout& city) {
    for (const auto& site:city.destinationSites()) {
        const Parcel plot{site.front,site.outward,site.right,site.halfWidth*2.f,site.depth};
        placeParcel(a,plot,SceneryLayer::Buildings,[&] {
            switch (site.kind) {
            case DestinationKind::MemorialArch: memorialArch(a,site); break;
            case DestinationKind::FoundersColumn: foundersColumn(a,site); break;
            case DestinationKind::BeaconTower: beaconTower(a,site); break;
            case DestinationKind::TreatyPavilion: treatyPavilion(a,site); break;
            case DestinationKind::Hotel: cityHotel(a,site); break;
            case DestinationKind::Mall: cityMall(a,site); break;
            }
        });
        const float yaw=std::atan2(site.outward.x,site.outward.z);
        if (site.kind==DestinationKind::Hotel) {
            markBuilding(a,city,site,0.f,-30.8f,49.f,24.5f,site.at(0.f,-18.48f));
            a.art.reflectionBoxes.push_back({site.at(0.f,-30.8f)+V3{0,18.f,0},{24.5f,18.f,12.25f},yaw,
                {.37f,.42f,.45f,1},.33f});
        } else if (site.kind==DestinationKind::Mall) {
            buildDestinationParking(a,site);
            markBuilding(a,city,site,-42.3f,-32.4f,24.f,51.4f,site.at(-25.5f,-6.7f));
            markBuilding(a,city,site,-11.5f,-32.4f,18.4f,51.4f,site.at(-25.5f,-6.7f));
            markBuilding(a,city,site,26.5f,-33.f,50.f,50.f,site.at(26.5f,-7.77f));
            a.art.reflectionBoxes.push_back({site.at(-42.3f,-32.4f)+V3{0,6.4f,0},{12.f,6.4f,25.7f},yaw,
                {.43f,.47f,.49f,1},.16f});
        } else markBuilding(a,city,site,0.f,-12.f,9.f,9.f,site.at(0.f,-7.45f));
    }
    a.finishClusters();
}

} // namespace relay::scenery
