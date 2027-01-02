#include "city_destinations.hpp"
#include "city_monuments.hpp"
#include "monument_lights.hpp"
#include "parcels.hpp"

namespace relay::scenery {
namespace {

constexpr Color limestone{.93f,.87f,.73f,1};
constexpr Color bronze{.48f,.65f,.56f,1}, trim{.71f,.78f,.76f,1};
constexpr Color warmWhite{.92f,.88f,.74f,1}, roadWhite{.85f,.88f,.81f,1};
constexpr float hotelFront=-18.7f,hotelBack=-43.2f,hotelPortalHalf=4.23f;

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
    const Finish wall=regent?HonedConcrete:SilkSpandrel;
    const float height=regent?35.f:44.f;
    constexpr float front=hotelFront,back=hotelBack,lobbyTop=4.35f,lobbyBack=front-3.85f;
    const float building=(front+back)*.5f;
    a.cube(wall,{0,(height+lobbyTop)*.5f,building},{49.f,height-lobbyTop,front-back},tone);
    a.obstacle({0,(height+lobbyTop)*.5f,building},{49.f,height-lobbyTop,front-back});
    const float wingWidth=24.5f-hotelPortalHalf;
    for (const float side:{-1.f,1.f}) {
        const float x=side*(hotelPortalHalf+wingWidth*.5f);
        a.cube(wall,{x,lobbyTop*.5f,building},{wingWidth,lobbyTop+.01f,front-back},tone);
        a.obstacle({x,lobbyTop*.5f,building},{wingWidth,lobbyTop,front-back});
        a.rounded(FoundryStone,{x+side*.725f,2.6f,front-.13f},{wingWidth+1.45f,5.5f,.66f},tone);
    }
    a.cube(wall,{0,lobbyTop*.5f,(lobbyBack+back)*.5f},
        {hotelPortalHalf*2.f,lobbyTop,lobbyBack-back},tone);
    a.obstacle({0,lobbyTop*.5f,(lobbyBack+back)*.5f},{hotelPortalHalf*2.f,lobbyTop,lobbyBack-back});
    a.rounded(FoundryStone,{0,4.87f,front-.13f},{hotelPortalHalf*2.f,1.05f,.66f},tone);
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
            windowBay(a,{x,y,z+face*.12f},regent?2.57f:2.94f,regent?2.40f:2.81f,
                face>0.f?0.f:rf::pi,seed,tone);
        }
        for (int bay=-3;bay<=3;++bay) for (const float side:{-1.f,1.f}) {
            const auto seed=unsigned(bay+3)*377u+level*49u;
            windowBay(a,{side*24.61f,y,building+float(bay)*3.10f},2.63f,2.58f,side*rf::pi*.5f,seed,tone);
        }
    }
    for (int bay=-6;bay<=6;++bay) {
        if (std::abs(bay)<=1) continue;
        const float x=float(bay)*3.58f;
        windowBay(a,{x,2.47f,front+.18f},3.09f,4.06f,0.f,unsigned(bay+8),trim);
    }
    // Columns stay by the footway so the taxi lane remains clear beneath the porte cochere.
    a.art.rainCover.addRoof(site.at(0,-13.65f)+V3{0,4.965f,0},site.right*17.05f,site.outward*5.30f);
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

void hotelEntrance(Art& a,const CityDestination& site) {
    const bool regent=site.design==0u;
    const Color metal=regent?Color{.99f,.74f,.43f,1}:Color{.83f,.83f,.72f,1};
    const Color stone=regent?Color{.87f,.79f,.66f,1}:Color{.71f,.81f,.81f,1};
    const Color light=gfx::lightColorTemperature(regent?2950.f:3350.f);
    constexpr float portal=hotelFront+.19f,doors=hotelFront-.77f;
    a.rounded(FoundryStone,{0,.073f,hotelFront-1.10f},{8.44f,.14f,5.21f},stone);
    a.cube(FoundryStone,{0,2.07f,hotelFront-3.81f},{8.42f,4.12f,.09f},stone);
    a.rounded(AnodizedTrim,{0,3.98f,portal},{8.20f,.57f,.37f},metal);
    a.rounded(Charcoal,{0,3.98f,portal+.19f},{7.97f,.46f,.07f});
    lettering(a,AmberLamp,regent?"THE REGENT":"RIVERSIDE GRAND",{0,3.98f,portal+.238f},
        {1,0,0},{0,1,0},.045f,metal);
    for (float side:{-1.f,1.f}) {
        a.rounded(FoundryStone,{side*3.94f,1.96f,portal},{.45f,3.90f,.47f},stone);
        a.rounded(AnodizedTrim,{side*3.70f,1.96f,portal+.095f},{.15f,3.83f,.30f},metal);
        a.cube(WarmDiffuser,{side*3.70f,1.96f,portal+.252f},{.040f,3.32f,.022f},warmWhite);
        // A fixed sidelight flanks the two pairs of glazed doors.
        a.cube(ArchitecturalGlass,{side*3.03f,1.88f,doors},{1.19f,3.45f,.046f},{.86f,.88f,.86f,1});
        for (const float x:{2.405f,3.64f})
            a.rounded(AnodizedTrim,{side*x,1.90f,doors},{.071f,3.57f,.12f},metal);
        a.rounded(AnodizedTrim,{side*2.08f,2.53f,hotelFront-3.72f},{.18f,.91f,.19f},metal);
        a.cube(WarmDiffuser,{side*2.08f,2.53f,hotelFront-3.604f},{.096f,.69f,.038f},warmWhite);
    }
    for (float x:{-1.79f,-.60f,.60f,1.79f}) {
        a.cube(ArchitecturalGlass,{x,1.858f,doors},{1.11f,3.37f,.044f},{.94f,.92f,.88f,1});
        for (const float edge:{-.575f,.575f})
            a.rounded(AnodizedTrim,{x+edge,1.855f,doors},{.038f,3.42f,.107f},metal);
        a.rounded(AnodizedTrim,{x,1.21f,doors+.088f},{.68f,.048f,.088f},metal);
        a.cube(AnodizedTrim,{x,.316f,doors+.043f},{1.09f,.224f,.058f},metal);
        for (float u:{-.29f,.29f})
            a.cube(AnodizedTrim,{x+u,1.21f,doors+.052f},{.045f,.055f,.116f},metal);
        a.cube(AnodizedTrim,{x,3.42f,doors+.07f},{.57f,.105f,.141f},metal);
    }
    for (float y:{.16f,3.57f})
        a.rounded(AnodizedTrim,{0,y,doors},{7.36f,.076f,.127f},metal);
    a.obstacle({0,1.86f,doors},{7.36f,3.50f,.12f});
    a.rounded(regent?CopperPanel:BridgeSteel,{0,3.70f,hotelFront-2.27f},{7.7f,.17f,2.92f},metal);
    for (float x:{-2.78f,0.f,2.78f}) {
        a.cyl(WarmDiffuser,{x,3.603f,hotelFront-1.93f},{.27f,.045f,.27f},warmWhite);
        a.art.hotelEntranceLights.push_back(unsigned(a.art.lights.size()));
        a.art.lights.push_back(stripLight({x,3.57f,hotelFront-1.93f},{0,-1,.27f},{.24f,0,0},.09f,
            405.f,9.f,.43f,1.12f,light));
    }
    a.rounded(Charcoal,{0,.151f,hotelFront-1.48f},{3.74f,.025f,3.96f},{.68f,.33f,.27f,1});
}

// Both retail formats share a clear cross aisle between their two curb
// cuts. The centre walk leads from the customer bays to the sliding doors.
constexpr float storeFront=-17.f;
float shopWidth(const CityDestination& site) { return site.halfWidth*2.f-12.f; }
float shopDepth(const CityDestination& site) { return site.depth+storeFront-3.f; }
float shopHeight(const CityDestination& site) { return site.kind==DestinationKind::Supermarket?7.2f:5.85f; }

void retailFrontage(Art& a,const CityDestination& site) {
    const bool market=site.kind==DestinationKind::Supermarket;
    const auto trimColor=std::array{Color{.25f,.53f,.43f,1},Color{.85f,.42f,.16f,1},
        Color{.25f,.46f,.69f,1}}[site.design%3u];
    const auto cladding=market?HonedConcrete:BoardConcrete;
    const float width=shopWidth(site),depth=shopDepth(site),height=shopHeight(site);
    const float mid=storeFront-depth*.5f;
    a.cube(cladding,{0,height*.5f-.20f,mid},{width,height+.40f,depth},limestone);
    a.obstacle({0,height*.5f,mid},{width,height,depth});
    a.cube(MarineSteel,{0,height+.14f,mid},{width+.56f,.31f,depth+.53f},trim);
    for (float side:{-1.f,1.f}) {
        for (int i=0;i<(market?3:1);++i) {
            const float x=side*(8.f+6.f*i);
            a.cube(WeatheredMetal,{x,height+.93f,mid-3.f},{4.32f,1.31f,2.1f},trim);
            for (int slat=0;slat<6;++slat)
                a.cube(Charcoal,{x,height+.46f+.164f*slat,mid-1.94f},{3.94f,.065f,.045f});
        }
        const int bays=market?9:7;
        for (int i=0;i<bays;++i) {
            const float x=side*(4.88f+3.55f*i);
            windowBay(a,{x,1.99f,storeFront+.11f},3.29f,3.38f,0.f,17u*site.design+i,trim);
            a.cube(AnodizedTrim,{x,1.17f,storeFront+.35f},{3.32f,.11f,.06f},trimColor);
        }
        windowBay(a,{side*1.41f,1.86f,storeFront+.26f},2.68f,3.64f,0.f,3u,bronze);
        a.cube(WeatheredMetal,{side*.27f,1.21f,storeFront+.53f},{.08f,.82f,.11f},trim);
        for (float y:{.86f,1.56f})
            a.cube(WeatheredMetal,{side*.27f,y,storeFront+.428f},{.064f,.061f,.235f},trim);
        a.cube(AnodizedTrim,{side*1.41f,.254f,storeFront+.49f},{2.67f,.265f,.075f},trim);
        a.cube(White,{side*1.41f,1.403f,storeFront+.47f},{2.61f,.083f,.043f},trimColor);
        a.cube(BridgeSteel,{side*1.41f,3.53f,storeFront+.485f},{2.85f,.28f,.212f},bronze);
        a.cube(AnodizedTrim,{side*1.41f,3.53f,storeFront+.617f},{.45f,.204f,.113f},trim);
        a.cube(Glass,{side*1.41f,3.51f,storeFront+.685f},{.28f,.111f,.064f},trim);
        // Keep the welcome panels on the existing canopy posts.
        const V3 tag{side*3.38f,1.58f,storeFront+2.39f};
        a.cube(AnodizedTrim,tag,{.39f,1.14f,.133f},trimColor);
        for (int line=0;line<4;++line)
            a.cube(White,tag+V3{0,.17f-float(line)*.126f,.077f},{.28f,.037f,.031f},limestone);
        for (int i=0;i<6;++i) {
            const float x=side*(3.25f+3.06f*i);
            wheelLine(a,x,-10.51f,.11f,5.25f);
            if (i==5) continue;
            const V3 stop{x+side*1.53f,.082f,-12.63f};
            a.rounded(Cement,stop,{1.71f,.16f,.22f},limestone);
        }
        for (float x:{3.38f,18.75f}) {
            const V3 post{side*x,2.02f,storeFront+2.25f};
            a.cube(AnodizedTrim,post,{.22f,4.04f,.22f},bronze);
            a.obstacle(post,{.23f,4.04f,.23f});
        }
        a.cube(WarmDiffuser,{side*8.9f,3.94f,storeFront+1.79f},{16.f,.048f,.13f},warmWhite);
        a.art.lights.push_back(stripLight({side*6.8f,3.86f,storeFront+1.84f},{0,-1,.27f},{2.f,0,0},
            .12f,1230.f,14.f,.61f,1.22f,gfx::lightColorTemperature(3500.f)));
    }
    for (int i=-2;i<=2;++i) wheelLine(a,.72f*i,-4.f,.37f,5.5f);
    a.cube(AnodizedTrim,{0,4.15f,storeFront+1.31f},{width-.9f,.36f,2.84f},trimColor);
    a.cube(MarineSteel,{0,4.97f,storeFront+.15f},{width+.21f,1.42f,.34f},trimColor);
    std::string label(site.name);
    for (auto& ch:label) if (ch>='a' && ch<='z') ch=char(ch-'a'+'A');
    nameboard(a,label,{0,5.24f,storeFront+.42f},market?21.f:17.f,1.54f);
    if (market) {
        // Trolley shelter flanks the pedestrian path, outside the turning aisle.
        a.cube(SatinGlass,{-12.f,2.53f,-14.91f},{4.54f,.081f,2.16f},trim);
        for (float x:{-14.14f,-9.86f}) {
            a.cube(WeatheredMetal,{x,1.22f,-14.91f},{.11f,2.57f,1.96f},trimColor);
            a.obstacle({x,1.22f,-14.91f},{.12f,2.57f,1.96f});
        }
    }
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
    a.art.rainCover.addRoof(site.at(aisleX,center)+V3{0,8.54f,0},site.right*5.685f,site.outward*((front-back+.65f)*.5f));
    a.rounded(BridgeSteel,{aisleX,8.30f,center},{11.37f,.48f,front-back+.65f},tone);
    for (unsigned rib=0;rib<12u;++rib) {
        const float z=front-float(rib)*4.47f;
        a.beam(BridgeSteel,{aisleX-4.9f,7.85f,z},{aisleX+4.9f,7.85f,z},.28f,.42f,trim);
        a.cube(NeutralDiffuser,{aisleX,7.565f,z},{6.8f,.078f,.16f});
        if (rib%3u==1u) a.art.lights.push_back(stripLight({aisleX,7.49f,z},{0,-1,0},{2.6f,0,0},.08f,
            1750.f,20.f,.28f,.95f,gfx::lightColorTemperature(3860.f)));
    }
    // Both ends of the valet arcade have recessed vertical light strips
    // and steel corner guards mounted on the existing wing walls.
    for (float end:{-1.f,1.f}) {
        const float z=end>0.f?front:back;
        for (float side:{-1.f,1.f}) {
            const float x=aisleX+side*5.36f;
            a.cube(AnodizedTrim,{x,3.94f,z+end*.092f},{.83f,7.88f,.30f},trim);
            a.cube(NeutralDiffuser,{x,4.34f,z+end*.253f},{.19f,6.10f,.048f},tone);
            for (float y:{.26f,.64f,1.02f})
                a.cube(WeatheredMetal,{x,y,z+end*.287f},{.86f,.13f,.106f},tone);
            a.beam(BridgeSteel,{x,6.51f,z},{aisleX+side*3.67f,8.18f,z},.21f,.31f,trim);
        }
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
            case DestinationKind::MemorialArch: case DestinationKind::FoundersColumn:
            case DestinationKind::BeaconTower: case DestinationKind::TreatyPavilion:
                buildCityMonument(a,site.kind,false);
                buildMonumentLights(a,site);
                break;
            case DestinationKind::Observatory: case DestinationKind::Windmill:
            case DestinationKind::RailViaduct: case DestinationKind::WaterTower:
                buildOuterLandmark(a,site,false);
                buildMonumentLights(a,site);
                break;
            case DestinationKind::Hotel: cityHotel(a,site); break;
            case DestinationKind::Store: case DestinationKind::Supermarket: retailFrontage(a,site); break;
            case DestinationKind::Mall: cityMall(a,site); break;
            // These sites have dedicated scenery passes.
            case DestinationKind::Salvage: case DestinationKind::Airport: case DestinationKind::MotorPark: case DestinationKind::Stadium: case DestinationKind::Port: case DestinationKind::RidgeSign: case DestinationKind::RailStation: break;
            }
        });
        const float yaw=std::atan2(site.outward.x,site.outward.z);
        if (site.kind==DestinationKind::Hotel) {
            placeParcel(a,plot,SceneryLayer::Buildings,[&] { hotelEntrance(a,site); });
            markBuilding(a,city,site,0.f,-30.8f,49.f,24.5f,site.at(0.f,-18.48f));
            a.art.reflectionBoxes.push_back({site.at(0.f,-30.8f)+V3{0,18.f,0},{24.5f,18.f,12.25f},yaw,
                {.37f,.42f,.45f,1},.33f});
        } else if (site.retail()) {
            const float depth=shopDepth(site),width=shopWidth(site),height=shopHeight(site);
            const float mid=storeFront-depth*.5f;
            markBuilding(a,city,site,0.f,mid,width,depth,site.at(0.f,storeFront+.55f));
            a.art.reflectionBoxes.push_back({site.at(0.f,mid)+V3{0,height*.5f,0},
                {width*.5f,height*.5f,depth*.5f},yaw,{.45f,.48f,.44f,1},.28f});
        } else if (site.kind==DestinationKind::Mall) {
            buildDestinationParking(a,site);
            markBuilding(a,city,site,-42.3f,-32.4f,24.f,51.4f,site.at(-25.5f,-6.7f));
            markBuilding(a,city,site,-11.5f,-32.4f,18.4f,51.4f,site.at(-25.5f,-6.7f));
            markBuilding(a,city,site,26.5f,-33.f,50.f,50.f,site.at(26.5f,-7.77f));
            a.art.reflectionBoxes.push_back({site.at(-42.3f,-32.4f)+V3{0,6.4f,0},{12.f,6.4f,25.7f},yaw,
                {.43f,.47f,.49f,1},.16f});
        } else {
            const bool outlying=outerLandmark(site.kind);
            placeParcel(a,plot,SceneryLayer::ArchitectureDetail,[&] {
                if (outlying) buildOuterLandmark(a,site,true);
                else buildCityMonument(a,site.kind,true);
            });
            if (outlying) {
                const float width=site.kind==DestinationKind::RailViaduct?23.2f:
                    site.kind==DestinationKind::Observatory?15.8f:9.6f;
                const float depth=site.kind==DestinationKind::Observatory?15.2f:
                    site.kind==DestinationKind::RailViaduct?5.4f:9.6f;
                markBuilding(a,city,site,0.f,-14.f,width,depth,site.at(0.f,-14.f+depth*.5f));
            } else markBuilding(a,city,site,0.f,-12.f,9.f,9.f,site.at(0.f,-7.45f));
        }
    }
    a.finishClusters();
}

} // namespace relay::scenery
