#include "airport_art.hpp"
#include "airport/air_traffic.hpp"

namespace relay::scenery {
namespace {

using namespace airfield;
using airport::LampType;
using airport::Rectangle;

void registerLamp(Art& a,V3 position,LampType type,unsigned sequence=0) {
    a.art.airportLamps.push_back({position,type,sequence});
    a.cube(AnodizedTrim,position-up*.12f,{.28f,.22f,.28f},dark);
}

std::vector<Rectangle> cutout(std::span<const Rectangle> pieces,Rectangle cut) {
    std::vector<Rectangle> result;
    for (const auto piece:pieces) {
        const float west=std::max(piece.west,cut.west),east=std::min(piece.east,cut.east);
        const float south=std::max(piece.south,cut.south),north=std::min(piece.north,cut.north);
        if (west>=east || south>=north) {
            result.push_back(piece);
            continue;
        }
        if (piece.west<west) result.push_back({piece.west,piece.south,west,piece.north});
        if (east<piece.east) result.push_back({east,piece.south,piece.east,piece.north});
        if (piece.south<south) result.push_back({west,piece.south,east,south});
        if (north<piece.north) result.push_back({west,north,east,piece.north});
    }
    return result;
}

void asphaltStrip(Art& a,Rectangle road,Color tint) {
    constexpr float tile=128.f;
    for (float x=road.west;x<road.east;x+=tile) for (float z=road.south;z<road.north;z+=tile) {
        surface(a,CityAsphalt,{x,z,std::min(x+tile,road.east),std::min(z+tile,road.north)},
            airport::grade+pavementLift,tint);
        a.flush();
    }
}

void apron(Art& a,Rectangle area) {
    // The apron uses poured slabs with slight colour variation and expansion seams.
    for (float x=area.west;x<area.east;x+=32.f) for (float z=area.south;z<area.north;z+=24.f) {
        const float east=std::min(x+32.f,area.east),north=std::min(z+24.f,area.north);
        const float tone=.78f+.11f*pattern(x,z,27,1353u);
        surface(a,CircuitApron,{x,z,east,north},airport::grade+pavementLift,{tone,tone,tone*.96f,1});
        if (x>area.west)
            surface(a,Tar,{x-.037f,z,x+.037f,north},airport::grade+pavementLift+.005f,dark);
        if (z>area.south)
            surface(a,Tar,{x,z-.028f,east,z+.028f},airport::grade+pavementLift+.005f,dark);
    }
    a.flush();
    const float stand=area.south+50.f;
    for (float x=area.west+40.f;x<area.east-34.f;x+=70.f) {
        stripe(a,x,stand+22.f,.22f,52.f,yellow);
        stripe(a,x,stand,13.f,.22f,yellow);
        stripe(a,x-24.f,stand+19.f,.23f,69.f,white);
        stripe(a,x+24.f,stand+19.f,.23f,69.f,white);
        a.cube(AnodizedTrim,point(x+23.f,stand-30.f,5.25f),{.27f,10.5f,.27f},steel);
        boxWithCollision(a,BoardConcrete,point(x+23.f,stand-30.f,.40f),{.77f,.8f,.77f},concrete);
        downlight(a,point(x+23.f,stand-30.f,10.67f),2.6f,3500.f,31.f,4090.f);
        a.beam(BridgeSteel,point(x+23.f,stand-30.f,10.33f),
            point(x+23.f,stand-28.49f,10.33f),.17f,.20f,steel);
        scenicSpot(a,point(x+23.f,stand-28.46f,10.31f),point(x+17.f,stand-5.f),
            2480.f,40.f,4050.f);
    }
    a.flush();
}

void runway(Art& a,const airport::Runway& data) {
    const auto area=data.pavement;
    const auto center=area.center();
    const auto w=area.width();
    asphaltStrip(a,area,{.76f,.76f,.74f,1});
    for (float x=area.west+8.f;x<area.east;x+=104.f) {
        const float end=std::min(x+104.f,area.east-8.f);
        if (end<=x) break;
        for (const auto z:{area.south+1.6f,area.north-1.6f}) {
            stripe(a,(x+end)*.5f,z,end-x,.78f,white);
            registerLamp(a,point(x,z< center.z?area.south-.28f:area.north+.28f,.25f),LampType::Edge);
            if (end-x>55.f)
                registerLamp(a,point(x+52.f,z<center.z?area.south-.28f:area.north+.28f,.25f),LampType::Edge);
        }
        a.flush();
    }
    for (float x=area.west+177.f;x<area.east-162.f;x+=44.f) {
        stripe(a,x,center.z,21.6f,.68f,white);
        if (int((x-area.west)/44.f)%3==0) a.flush();
    }
    const auto threshold=[&](float start,float heading,std::string_view number) {
        for (int i=-5;i<=5;++i) {
            const float across=float(i)*3.95f;
            if (i) stripe(a,start+heading*13.f,center.z+across,19.f,1.31f,white);
            registerLamp(a,point(start+heading*1.3f,center.z+across,pavementLift+.042f),LampType::Threshold);
            registerLamp(a,point(start-heading*.38f,center.z+across,.12f),LampType::RunwayEnd);
        }
        const V3 right=north*heading;
        lettering(a,SignWhite,number,point(start+heading*44.f,center.z,pavementLift+.034f),right,east*heading,1.22f);
        for (float side:{-1.f,1.f}) {
            stripe(a,start+heading*128.f,center.z+side*12.6f,30.f,3.8f,white);
            for (float distance:{84.f,186.f,230.f})
                stripe(a,start+heading*distance,center.z+side*13.f,13.f,1.32f,white);
        }
        for (unsigned i=0;i<7u;++i) {
            const float beyond=18.f+float(6u-i)*16.4f;
            const auto beacon=point(start-heading*beyond,center.z,.52f);
            registerLamp(a,beacon,LampType::Approach,i);
            a.cube(Galvanized,beacon-up*.30f,{.12f,.6f,.12f},steel);
            if (i==3u) for (float z:{-8.f,-4.f,4.f,8.f})
                registerLamp(a,beacon+north*z,LampType::Approach,i);
        }
        a.flush();
    };
    threshold(area.west,1.f,data.eastbound);
    threshold(area.east,-1.f,data.westbound);
    for (float x=area.west+258.f;x<area.east-258.f;x+=91.f) {
        const float aspect=std::sin((x-area.west)/w*8.6f);
        surface(a,RoadRepair,{x,center.z-4.1f-aspect,x+52.f,center.z-2.7f-aspect},
            airport::grade+pavementLift+.003f,{.42f,.42f,.42f,1});
    }
    a.flush(SceneryLayer::SurfaceDetail);
}

void taxiway(Art& a,Rectangle area,unsigned index) {
    std::vector<Rectangle> pieces{area};
    for (const auto& runway:airport::runways) pieces=cutout(pieces,runway.pavement);
    for (const auto& stand:airport::aprons) pieces=cutout(pieces,stand);
    const bool across=area.width()>area.depth();
    constexpr std::array taxiNames{"A","B","A1","A2","B1","B2","B3","A3","P","Q","T1","T2","C1"};
    static_assert(taxiNames.size()==airport::taxiways.size());
    const auto id=taxiNames[index];
    for (const auto piece:pieces) {
        asphaltStrip(a,piece,{.91f,.89f,.81f,1});
        const auto p=piece.center();
        const float length=across?piece.width():piece.depth();
        if (length<.5f) continue;
        stripe(a,p.x,p.z,across?length:.28f,across?.28f:length,yellow);
        const unsigned positions=std::max(1u,static_cast<unsigned>(std::ceil(length/53.f)));
        for (unsigned i=0;i<positions;++i) {
            const float pass=(float(i)+.5f)/float(positions);
            for (float side:{-1.f,1.f}) {
                const float x=across?rf::mix(piece.west,piece.east,pass):p.x+side*(piece.width()*.5f+.21f);
                const float z=across?p.z+side*(piece.depth()*.5f+.21f):rf::mix(piece.south,piece.north,pass);
                registerLamp(a,point(x,z,.24f),LampType::Taxi);
            }
            if ((i+1u)%5u==0u) a.flush();
        }
        if (!across && length>19.f) {
            const auto board=point(piece.east+1.26f,piece.north-9.f,.51f);
            a.rounded(SignYellow,board,{2.1f,.60f,.18f},yellow);
            lettering(a,SignBlack,id,board-north*.10f,east*-1.f,up,.12f);
            for (float z:{piece.north-2.8f,piece.north-3.5f})
                stripe(a,p.x,z,piece.width()-.7f,.28f,yellow);
        }
        a.flush();
    }
}

void standMarkings(Art& a,const airport::Stand& gate) {
    const float x=gate.aircraftX,z=airport::standZ;
    const float length=airport::apronSpine-z+12.f;
    stripe(a,x,z-12.f+length*.5f,.22f,length,yellow);
    stripe(a,x,z-12.f,5.75f,.36f,yellow);
    for (float side:{-1.f,1.f}) {
        stripe(a,x+side*22.05f,z,.18f,38.2f,white);
        stripe(a,x+side*19.68f,z-18.9f,4.6f,.18f,white);
    }
    lettering(a,SignWhite,gate.number,point(x,z+13.f,pavementLift+.034f),east,north*-1.f,.56f,white);
    a.flush();
}

} // namespace

void airportRunways(Art& a) {
    for (const auto& area:airport::aprons) apron(a,area);
    for (const auto& specification:airport::runways) runway(a,specification);
    for (unsigned index=0;index<airport::taxiways.size();++index) taxiway(a,airport::taxiways[index],index);
    for (const auto& gate:airport::stands) standMarkings(a,gate);
}

} // namespace relay::scenery
