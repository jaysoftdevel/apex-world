#include "roads.hpp"
#include "road_surface.hpp"
#include "signs.hpp"
#include "furniture.hpp"
#include "bridge_structure.hpp"
#include "bridge_geometry.hpp"
#include "entries.hpp"

#include <cstdio>

namespace relay::scenery {

namespace {
// Curved, double-sided woven pennants on the mast. The brackets share its
// damage ID so a knocked-down streetlight cannot leave a floating banner.
void regattaStandard(Art& a,V3 foot,V3 lateral,V3 along,float yaw,unsigned owner,unsigned seed) {
    constexpr V3 up{0,1,0};
    const Color zinc{.67f,.81f,.86f,1};
    for (float h:{3.97f,6.21f}) {
        const auto corner=foot+up*h;
        a.beam(Galvanized,corner,corner+lateral*1.38f,.072f,.071f,zinc);
        a.cube(FlutedZinc,corner,{.28f,.22f,.28f},zinc,yaw);
    }
    const auto cloth=[&](float u,float v,V3 face)->gfx::Vertex {
        const float bow=std::sin(v*rf::pi)*(.095f+.041f*std::sin(u*9.f+float(seed%7u)+v*3.f));
        const V3 pos=foot+up*(3.994f+2.192f*v)+lateral*(.165f+u*1.148f)+along*bow;
        return {pos,face,{.95f,.97f,1.f,1.f},u,v};
    };
    for (auto face:{along,along*(-1.f)}) {
        for (int j=0;j<4;++j) for (int k=0;k<4;++k) {
            const float u=float(j)*.25f,v=float(k)*.25f;
            a.bucket[RegattaCanvas].smoothQuad(cloth(u,v,face),cloth(u+.25f,v,face),
                cloth(u+.25f,v+.25f,face),cloth(u,v+.25f,face));
        }
    }
    a.cube(CoolDiffuser,foot+up*6.156f+lateral*.74f,{1.14f,.041f,.076f},{.32f,.92f,.97f,1},yaw);
    a.flushRoadside(owner);
}

// A paired harbour entrance light mounted on the existing crash barrier.
// Braces lean away from the footpath and never span the carriageway.
void harbourBeacon(Art& art,V3 shoe,V3 outward,V3 along,float yaw,bool port) {
    constexpr V3 up{0,1,0};
    const auto lens=port?WarmDiffuser:CoolDiffuser;
    const Color signal=port?Color{1,.38f,.12f,1}:Color{.16f,.84f,1,1};
    const Color frame{.57f,.62f,.70f,1};
    const auto tip=shoe+up*10.88f+outward*1.52f;
    const auto root=shoe+up*.62f;
    art.cube(RibbedConcrete,shoe+up*1.17f,{.59f,1.34f,1.27f},frame,yaw);
    art.cube(FlutedZinc,shoe+up*1.94f,{.64f,.24f,1.33f},frame,yaw);
    for (float face:{-1.f,1.f}) {
        const auto start=root+along*(face*.45f),end=tip+along*(face*.18f);
        art.beam(MarineSteel,start,end,.35f,.35f,frame);
        art.beam(lens,rf::mix(start,end,.14f)+along*(face*.181f),end+along*(face*.181f),.146f,.128f,signal);
        art.beam(CoatedGirder,root+up*1.5f,rf::mix(start,end,.73f)+outward*1.01f,.19f,.17f);
        art.beam(CoatedGirder,rf::mix(start,end,.73f)+outward*1.01f,end,.19f,.17f);
    }
    for (int i=0;i<8;++i) {
        const float u=.2f+float(i)*.098f;
        const auto hub=rf::mix(root,tip,u);
        art.cube(AnodizedTrim,hub,{.39f,.14f,1.01f-.49f*u},frame,yaw);
        if (i%2==1) art.cube(lens,hub-outward*.22f,{.075f,.15f,.63f},signal,yaw);
    }
    art.cube(FlutedZinc,tip+up*.14f,{.75f,.36f,.84f},frame,yaw);
    art.cube(lens,tip+up*.76f,{.59f,.9f,.65f},signal,yaw);
    art.cube(MarineSteel,tip+up*1.27f,{.72f,.13f,.85f},frame,yaw);
    art.art.lights.push_back(stripLight(root+up*3.68f-outward*.21f,outward*(-.72f)-up,
        up*.71f,.16f,1280.f,14.f,.56f,1.24f,signal));
}

void quaysideRail(Art& a,V3 p,V3 r,V3 inward,V3 forward,float yaw,unsigned span) {
    // All supports sit on the outer parapet, with no wire over a live lane.
    constexpr V3 up{0,1,0};
    const float top=3.63f;
    a.beam(FlutedZinc,p+up*.37f,p+up*top,.127f,.128f);
    a.beam(FlutedZinc,r+up*.37f,r+up*top,.127f,.128f);
    for (const auto base:{p,r}) {
        a.cube(WeatheredMetal,base+up*1.17f,{.25f,.40f,.25f},{},yaw);
        a.cube(CoolDiffuser,base+up*3.65f,{.171f,.123f,.171f},{.41f,.84f,1,1},yaw);
    }
    const auto cable=[&](float t) {
        return rf::mix(p,r,t)+up*(top-.09f-1.74f*t*(1.f-t));
    };
    for (int i=0;i<8;++i) {
        const float t=float(i)*.125f;
        a.beam(Charcoal,cable(t),cable(t+.125f),.032f,.032f);
        if (i%2==1) {
            auto mount=cable(t);
            a.beam(WeatheredMetal,mount,mount-up*.12f,.048f,.048f);
            a.cube(WarmDiffuser,mount-up*.175f,{.122f,.157f,.122f},{.91f,.66f,.32f,1},yaw);
        }
    }
    if (span%3u==0u)
        a.art.lights.push_back(stripLight(cable(.5f)-up*.22f,inward*.54f-up,forward*1.4f,.12f,
            586.f,10.6f,.37f,1.08f,{.99f,.60f,.26f,1}));
}
} // namespace

void streetMesh(Art& art,const CityLayout& city,const CityStreet& street,unsigned id,const StreetLampMeshes& lamps) {
    const float width=street.halfWidth;
    const bool foundry=street.junctions[0]==foundryWestJunction || street.junctions[1]==foundryWestJunction;
    const bool orchard=street.kind==StreetKind::Orchard;
    const auto district=districtAt(city,street.at(street.length*.5f));
    const auto paved=[&art,&city,&street](float distance,float offset,float lift) {
        V3 p=street.at(distance,offset);
        p.y=(street.kind==StreetKind::Bridge?bridgePavementHeight(art,city,street,distance,offset):
            art.pavingGrid.elevation(city,p))+lift;
        return p;
    };
    streetLaneMarkings(art,city,street,id);
    if (street.kind==StreetKind::Drag) return;
    const bool broad=street.kind==StreetKind::Avenue || street.kind==StreetKind::Bridge;
    const auto middle=street.at(street.length*.5f);
    const bool waterfront=broad && !street.airportAccess && !street.rampDirection &&
        !street.outskirts && city.waterDistance(middle.x,middle.z)<101.f;
    const bool promenade=waterfront || (broad && !street.airportAccess && !street.rampDirection &&
        city.urbanDensity(middle)>.61f);
    const float first=city.junctions()[street.junctions[0]].radius+6.2f;
    const float last=street.length-city.junctions()[street.junctions[1]].radius-6.2f;
    const unsigned lanes=street.lanesPerDirection();
    const float laneWidth=street.laneWidth();
    const float paintFirst=approachMarkings(city,id,true).start;
    const float paintLast=street.length-(street.rampDirection?0.f:approachMarkings(city,id,false).start);
    if (street.kind==StreetKind::Avenue && width-float(lanes)*laneWidth>=2.63f && last-first>36.f) {
        const float side=id%2u?-1.f:1.f;
        const float station=rf::mix(first,last,.43f+.13f*random01(id*547u+63u));
        const float inner=width-2.22f;
        const V3 bay=paved(station,side*(width-1.195f),0.f);
        constexpr float spacing=6.15f,halfParkingStrip=spacing*1.5f;
        // Leave the curb clear where an adjacent service road approaches the parking strip.
        const auto clearCurb=[&](float along) {
            return city.nearestRoad(paved(along,side*(width-.13f),0.f)).street==id;
        };
        if (city.roadClearance(bay)>-1.8f && city.waterDistance(bay.x,bay.z)>7.2f && !city.occupiesService(bay,6.f) &&
            clearCurb(station-halfParkingStrip) && clearCurb(station) && clearCurb(station+halfParkingStrip) &&
            markingAreaFits(city,id,station-halfParkingStrip,station+halfParkingStrip+.10f,side*inner,side*(width-.15f))) {
            const auto at=[&](float d,float across) {
                return roadPaintVertex(paved(d,side*across,paintLift),{0,1,0},whitePaint,.27f);
            };
            for (int slot=0;slot<=3;++slot) {
                const float divide=station-halfParkingStrip+float(slot)*spacing;
                art.bucket[RoadPaint].smoothQuad(at(divide,inner),at(divide+.10f,inner),
                    at(divide+.10f,width-.15f),at(divide,width-.15f));
                if (slot==3) continue;
                paintStreetStrip(art,city,street,id,divide+.10f,divide+spacing,side*inner,
                    side*(inner+.09f),whitePaint,.26f);
                const float along=divide+.5f*spacing+.05f;
                const float across=side*(width-1.195f);
                const auto forward=rf::normalized((paved(along+1.f,across,0.f)-paved(along-1.f,across,0.f))*side);
                art.art.parkingBays.push_back({paved(along,across,0.f),forward,2.07f,spacing-.10f,
                    id*0x85ebca6bu+unsigned(slot)*0x9e3779b9u});
            }
            const float entry=station-side*(halfParkingStrip+1.30f);
            const auto foot=paved(entry,side*(width+.74f),CityStreet::curbRise);
            if (city.roadClearance(foot)>.35f && clearAboveRoad(city.highway(),foot,2.75f))
                parkingEntry(art,foot,street.heading(entry,side<0.f));
        }
        art.flush();
    }
    for (float s=first+8.4f;!orchard && s<last-5.f;s+=28.f) {
        const unsigned seed=id*51371u+unsigned(s*179.f);
        const float side=seed%2u?-1.f:1.f;
        const float at=s+1.14f, offset=side*(width-.97f);
        if (seed%3u==1u && markingAreaFits(city,id,at-.35f,at+.35f,offset-.35f,offset+.35f)) {
            static const Mesh cover=gfx::makeCylinder(24);
            const auto lid=paved(at,offset,.034f);
            art.bucket[CastIron].add(cover,rf::compose(lid,{},{.69f,.019f,.69f}),{.91f,.84f,.75f,1});
            art.bucket[CastIron].add(cover,rf::compose(lid+V3{0,.011f,0},{},{.568f,.004f,.568f}),{.68f,.69f,.69f,1});
            const V3 along=street.heading(at,true),across=rf::cross({0,1,0},along);
            const auto top=[&](float x,float z) { return lid+along*z+across*x+V3{0,.015f,0}; };
            for (float z:{-.194f,-.138f,.138f,.194f}) {
                const float reach=.16f-(std::abs(z)-.138f)*.74f;
                for (float x:{-reach*.54f,reach*.54f})
                    art.bucket[CastIron].quad(top(x-.046f,z-.018f),top(x+.046f,z+.015f),
                        top(x+.046f,z+.035f),top(x-.046f,z+.002f),{1.12f,1.07f,1.01f,1},{0,1,0});
            }
            for (float x:{-.21f,.21f})
                art.bucket[CastIron].quad(top(x-.022f,-.040f),top(x+.022f,-.040f),
                    top(x+.022f,.040f),top(x-.022f,.040f),{.24f,.25f,.25f,1},{0,1,0});
            lettering(art,CastIron,seed%2u?"GP":"WATER",top(0,0),across,along,.0086f,{1.18f,1.11f,1.06f,1});
            art.flush(SceneryLayer::CloseDetail);
        }
    }
    if (promenade && last-first>11.f) {
        // Restrict the channel to the parking shoulder and clear each driveway.
        for (float side:{-1.f,1.f}) {
            const auto gutter=[&](float along,float edge) {
                const auto p=paved(along,side*(width-.53f+edge*.458f),.018f);
                return gfx::Vertex{p,{0,1,0},{.80f,.84f,.89f,.93f},along/3.2f,edge};
            };
            for (float d=first;d+2.4f<last;d+=2.4f) {
                if (width-laneWidth*float(lanes)<.81f ||
                    !markingAreaFits(city,id,d,d+2.4f,side*(width-.57f),side*(width-.05f))) continue;
                art.bucket[RunoffChannel].smoothQuad(gutter(d,0),gutter(d+2.4f,0),
                    gutter(d+2.4f,1),gutter(d,1));
            }
        }
        art.flush(SceneryLayer::SurfaceDetail);
    }
    static const std::array districtLampColors{
        gfx::lightColorTemperature(3050.f),gfx::lightColorTemperature(2710.f),
        gfx::lightColorTemperature(4010.f),gfx::lightColorTemperature(4600.f),gfx::lightColorTemperature(2880.f)
    };
    const bool airportRoad=street.airportAccess;
    const auto lampColor=airportRoad?gfx::lightColorTemperature(3920.f):districtLampColors[unsigned(district)];
    const Finish diffuser=airportRoad?NeutralDiffuser:district==District::Eastbank?CoolDiffuser:
        district==District::Civic?NeutralDiffuser:WarmDiffuser;
    const float lightsStart=std::min(city.junctions()[street.junctions[0]].radius+4.5f,street.length*.50f);
    const float lightsEnd=std::max(street.length-city.junctions()[street.junctions[1]].radius-4.2f,street.length*.50f);
    const float lightsSpacing=street.airportExpress?33.f:airportRoad?24.f:orchard?71.f:broad?24.f:29.f;
    for (float s=lightsStart;s<=lightsEnd+.01f;s+=lightsSpacing) {
        float side=(id+unsigned(std::lround((s-lightsStart)/lightsSpacing)))%2u?1.f:-1.f;
        const auto lampOffset=[&](float flank) {
            return flank*(width+rf::mix(1.65f,street.vergeWidth(s,flank)+.53f,street.circuitWeight(s)));
        };
        const auto lampFoot=[&](float flank) {
            const float offset=lampOffset(flank);
            return street.kind==StreetKind::Bridge?bridgeWalkwayPoint(art,city,street,s,offset):paved(s,offset,0.f);
        };
        auto foot=lampFoot(side);
        const auto safePole=[&](V3 base) {
            const bool clearService=airportRoad?
                (airport::toLocal(base).z<airport::airsideFenceZ || !airport::contains(base,1.3f)):
                !city.occupiesService(base,.7f);
            return city.roadClearance(base)>.81f && clearService &&
                (street.kind==StreetKind::Bridge || city.waterDistance(base.x,base.z)>1.4f);
        };
        if (!safePole(foot)) {
            side=-side;
            foot=lampFoot(side);
            if (!safePole(foot)) continue;
        }
        const auto tangent=street.tangent(s);
        const auto across=street.lateral(s)*side;
        const float yaw=std::atan2(tangent.x,tangent.z);
        const auto post=foot+V3{0,broad?7.75f:6.65f,0};
        const float reach=broad?1.87f:1.28f;
        const auto head=post-across*reach+V3{0,.17f,0};
        const float housingLength=broad?.95f:.70f;
        const float fixtureHeight=head.y-foot.y+.10f;
        if (!clearAboveRoad(city.highway(),foot,fixtureHeight,~0u) ||
            !clearAboveRoad(city.highway(),{head.x,foot.y,head.z},fixtureHeight,~0u)) continue;
        const unsigned appearance=art.roadsideProp(foot+V3{0,fixtureHeight*.5f,0},
            {.20f,fixtureHeight,.20f},yaw,RoadsideKind::StreetLight);
        const auto transform=objectBasis(foot,yaw);
        const float sine=std::abs(std::sin(yaw)),cosine=std::abs(std::cos(yaw));
        for (auto part:lamps[unsigned(broad)*2u+unsigned(side>0.f)]) {
            if (part.lampDiffuser) part.material=art.finish[diffuser];
            part.model=transform;
            part.center=rf::transformPoint(transform,part.center);
            const auto e=part.halfExtent;
            part.halfExtent={e.x*cosine+e.z*sine,e.y,e.x*sine+e.z*cosine};
            part.roadsideSign=appearance;
            art.art.batches.push_back(std::move(part));
        }
        const unsigned slot=unsigned(std::lround((s-lightsStart)/lightsSpacing));
        if (promenade && street.sidewalk>2.91f && (waterfront || slot%3u!=1u) &&
            clearAboveRoad(city.highway(),foot-across*1.37f,6.45f))
            regattaStandard(art,foot,across*(-1.f),tangent,yaw,appearance,id+slot);
        // Give the port a cool navigational light broken by warmer landward pools.
        const bool dock=waterfront && (side>0.f || street.kind==StreetKind::Bridge);
        const auto spectrum=dock?Color{.34f,.78f,.98f,1.f}:waterfront?Color{.99f,.63f,.34f,1}:lampColor;
        auto lamp=stripLight(head-V3{0,.132f,0},V3{0,-1,0}-across*.47f,tangent*(housingLength*.37f),.11f,
            street.airportExpress?3410.f:broad?3110.f:orchard?1560.f:2360.f,
            street.airportExpress?58.f:broad?44.f:37.f,.62f,1.10f,spectrum);
        if (dock) {
            lamp.intensity*=1.24f;
            lamp.fogScattering=.92f;
        }
        lamp.castShadow=!orchard && (!airportRoad || (id+unsigned(s/lightsSpacing))%3u==0u);
        lamp.stableDirectLighting=airportRoad;
        lamp.shadowId=5200000u+art.art.lights.size();
        lamp.shadowBlendFrames=10;
        art.roadsideLight(lamp,appearance,true);

        if (broad && id%5u==1u && last-first>34.f) {
            const auto pad=paved(s+2.5f,side*(width+3.10f),0.f);
            if (city.roadClearance(pad)>2.f && city.waterDistance(pad.x,pad.z)>5.f) {
                art.cube(WeatheredMetal,pad+V3{0,.48f,0},{.56f,.95f,.52f},{.30f,.46f,.40f,1},yaw);
                art.rounded(Charcoal,pad+V3{0,.96f,0},{.61f,.12f,.57f},{.54f,.61f,.56f,1},yaw);
            }
        }
        art.flush();
        const float drain=s+1.36f;
        if (!orchard && drain-.50f>std::max(first,paintFirst) && drain+.50f<std::min(last,paintLast) &&
            (!broad || width-float(lanes)*laneWidth>.83f) &&
            markingAreaFits(city,id,drain-.49f,drain+.49f,side*(width-.67f),side*(width-.09f)))
            curbInlet(art,city,street,drain,side);
    }
    if (!orchard && street.kind!=StreetKind::Bridge) {
        for (unsigned slot=0;first+9.f+float(slot)*36.f<last-9.f;++slot) {
            const unsigned key=id*2179u+slot*6581u;
            const float station=first+9.f+float(slot)*36.f+random01(key)*4.f;
            sidewalkFixture(art,city,street,station,key%2u?1.f:-1.f,(key/3u)%3u);
        }
    }
    if (street.kind!=StreetKind::Bridge) return;
    const float yaw=std::atan2(street.direction.x,street.direction.z);
    if (last-first>34.f) {
        for (float fraction:{.19f,.81f}) {
            const float station=rf::mix(first,last,fraction);
            if (markingAreaFits(city,id,station-.18f,station+.18f,-width+.15f,width-.15f))
                bridgeJoint(art,city,street,station);
        }
        art.flush(SceneryLayer::ArchitectureDetail);
    }
    constexpr V3 up{0,1,0};
    const auto measure=[&](float station,float offset,UV profile) {
        return bridgeWalkwayPoint(art,city,street,station,offset+profile.u)+up*profile.v;
    };
    const auto frame=[&](float station) {
        return BridgeFrame{street.lateral(station),street.heading(station,true)};
    };
    constexpr float span=9.5f;
    const float railStart=first-4.f,railEnd=last+4.f;
    const auto railFits=[&](float from,float to,float edge) {
        for (const float station:{from,(from+to)*.5f,to})
            if (city.roadClearance(street.at(station,edge))<.66f) return false;
        return true;
    };
    struct RailMount { float offset; bool first,last; };
    if (railStart>=railEnd) return;
    std::vector<float> stations;
    for (float s=railStart;s<railEnd;s+=span) stations.push_back(s);
    stations.push_back(railEnd);
    const auto overWaterAt=[&](std::size_t part) {
        const auto center=street.at((stations[part]+stations[part+1u])*.5f);
        return city.waterDistance(center.x,center.z)<1.f;
    };
    for (std::size_t part=0;part+1u<stations.size();++part) {
        const float s=stations[part],far=stations[part+1u];
        const auto railStations=bridgeSweepStations(s,far);
        const float halfDeck=width+street.sidewalk-.06f;
        std::array<BridgeParapetSpan,2> parapets{};
        std::array<RailMount,2> mounts{};
        unsigned mountCount=0;
        for (float side:{-1.f,1.f}) {
            const float edge=side*(halfDeck-bridgeParapetWidth*.5f);
            if (!railFits(s,far,edge)) continue;
            const bool closeFrom=part==0u || !railFits(stations[part-1u],s,edge);
            const bool closeTo=part+2u==stations.size() || !railFits(far,stations[part+2u],edge);
            const BridgeEndCaps caps{closeFrom,closeTo};
            parapets[unsigned(side>0.f)]={true,caps};
            mounts[mountCount++]={edge,closeFrom,closeTo};
            const auto at=[&](float t) { return bridgeWalkwayPoint(art,city,street,rf::mix(s,far,t),edge); };
            // Use one bridge grade for low walls, rail bars and mounts at every station.
            const auto rail=[&](float half,float lower,float upper) {
                const std::array profile{UV{-half,lower},UV{-half,upper},UV{half,upper},UV{half,lower}};
                bridgeSectionSweep(art.bucket[WeatheredMetal],railStations,profile,bridgeBoxCaps,caps,{},
                    [&](float station,UV p) { return measure(station,edge,p); },frame);
            };
            rail(.0675f,1.055f,1.205f);
            rail(.0265f,.597f,.643f);
            const auto center=at(.5f);
            const bool gateway=waterfront && street.length>114.f && (part==0u || part+3u==stations.size()) &&
                far-s>6.f && clearAboveRoad(city.highway(),center,12.6f) &&
                clearAboveRoad(city.highway(),center+street.side*(side*2.7f),12.6f);
            if (gateway) harbourBeacon(art,center,street.side*side,street.direction,yaw,side<0.f);
            else if (waterfront && part%2u==0u && far-s>6.f &&
                clearAboveRoad(city.highway(),at(.04f),3.94f) &&
                clearAboveRoad(city.highway(),at(.5f),3.94f) &&
                clearAboveRoad(city.highway(),at(.96f),3.94f))
                quaysideRail(art,at(.04f),at(.96f),street.side*(-side),street.direction,yaw,unsigned(part));
            if (waterfront) {
                const auto inset=street.side*(-side*.073f);
                art.beam(CoolDiffuser,at(.04f)+inset+up*1.095f,at(.96f)+inset+up*1.095f,
                    .043f,.041f,{.22f,.66f,.77f,1});
            }
            for (float t:{0.f,.25f,.5f,.75f}) {
                const auto p=at(t);
                art.beam(Steel,p+V3{0,.35f,0},p+V3{0,1.11f,0},.07f,.08f);
                art.cube(CastIron,p+V3{0,.391f,0},{.21f,.053f,.22f},{.75f,.76f,.72f,1},yaw);
                if (t==.25f || t==.75f) {
                    const V3 inward=street.side*(-side);
                    const auto marker=p+V3{0,.861f,0}+inward*.055f;
                    art.cube(Steel,marker,{.10f,.107f,.175f},{.57f,.64f,.67f,1},yaw);
                    art.cube(Accent,marker+inward*.056f,{.016f,.077f,.140f},{.91f,.79f,.48f,1},yaw);
                }
            }
            if (int((s-first+4.f)/9.5f+.5f)%2==0) {
                const V3 inward=street.side*(-side);
                const V3 mount=center+inward*.235f+V3{0,.454f,0};
                art.rounded(WeatheredMetal,mount,{.25f,.156f,.71f},{.66f,.71f,.71f,1},yaw);
                art.cube(WarmDiffuser,mount+inward*.074f-V3{0,.074f,0},
                    {.094f,.032f,.59f},{.88f,.90f,.80f,1},yaw);
                art.art.lights.push_back(stripLight(mount+inward*.137f-V3{0,.106f,0},
                    V3{0,-.6f,0}+inward*.80f,street.direction*.27f,.045f,105.f,6.2f,.35f,1.02f,
                    districtLampColors[0]));
            }
            const unsigned colliders=std::max(1u,unsigned(std::ceil((far-s)/3.2f)));
            for (unsigned piece=0;piece<colliders;++piece) {
                const auto a=at(float(piece)/float(colliders));
                const auto b=at(float(piece+1u)/float(colliders));
                const auto delta=b-a;
                const float along=rf::flatDistance(a,b);
                const float grade=-std::atan2(delta.y,along);
                art.obstacle((a+b)*.5f+up*.49f,{.42f,1.08f,rf::length(delta)+.012f},
                    std::atan2(delta.x,delta.z),grade);
            }
        }
        const auto support=paved(s,0.f,-.38f);
        bridgeDeckSpan(art.bucket[ViaductConcrete],art.bucket[foundry?FoundryStone:Cement],railStations,halfDeck,parapets,
            {part==0u,part+2u==stations.size()},{.91f,.92f,.89f,1},
            [&](float station,UV p) { return measure(station,0.f,p); },frame);
        const float midpoint=(s+far)*.5f;
        const bool overWater=overWaterAt(part);
        if (overWater) {
            const Color web=foundry?Color{.74f,.91f,.94f,1}:Color{.69f,.70f,.67f,1};
            const bool start=part==0u || !overWaterAt(part-1u);
            const bool end=part+2u==stations.size() || !overWaterAt(part+1u);
            for (float line:{-.84f,-.31f,.31f,.84f})
                bridgeSectionSweep(art.bucket[CoatedGirder],railStations,cityGirderProfile,cityGirderCaps,{start,end},web,
                    [&](float station,UV p) { return measure(station,(halfDeck+.06f)*line,p); },frame);
            for (float side:{-1.f,1.f}) {
                const auto outer=paved(midpoint,side*halfDeck*.84f,-.43f);
                const auto inner=paved(midpoint,side*halfDeck*.31f,-.92f);
                art.beam(WeatheredMetal,outer,inner,.115f,.112f,web);
                art.beam(WeatheredMetal,outer-V3{0,.49f,0},inner+V3{0,.49f,0},.115f,.112f,web);
            }
        }
        if (city.waterDistance(support.x,support.z)<-6.f && int((s-first+5.f)/9.5f)%3==0) {
            const auto plinth=V3{support.x,CityLayout::waterLevel-.40f,support.z};
            art.beam(foundry?FoundryStone:Stone,plinth,support,3.22f,4.84f,{.79f,.77f,.70f,1});
            art.cube(Cement,support-V3{0,.51f,0},{width*1.81f,.59f,1.4f},{.74f,.77f,.76f,1},yaw);
        }
        bridgeServiceSpan(art,city,street,s,far,halfDeck,part);
        art.flush(SceneryLayer::Infrastructure);
        for (const auto& mount:std::span(mounts).first(mountCount))
            bridgeRailHardware(art,city,street,s,far,mount.offset,mount.first,mount.last);
        if (overWater) bridgeGirderHardware(art,city,street,midpoint);
        art.flush(SceneryLayer::CloseDetail);
    }
    if (foundry) foundryBridgeArches(art,city,street,first-4.f,last+4.f);
}

} // namespace relay::scenery
