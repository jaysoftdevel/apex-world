#include "roads.hpp"
#include "road_surface.hpp"
#include "signs.hpp"
#include "furniture.hpp"
#include "bridge_structure.hpp"
#include "entries.hpp"

#include <cstdio>

namespace relay::scenery {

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
        auto lamp=stripLight(head-V3{0,.132f,0},V3{0,-1,0}-across*.47f,tangent*(housingLength*.37f),.11f,
            street.airportExpress?3410.f:broad?3110.f:orchard?1560.f:2360.f,
            street.airportExpress?58.f:broad?44.f:37.f,.62f,1.10f,lampColor);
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
    const auto sweep=[&](Finish finish,float from,float to,float offset,float width,float bottom,float top,
                         bool closeFrom,bool closeTo,Color tint=Color{}) {
        auto& mesh=art.bucket[finish];
        const auto section=[&](float station) {
            const auto inner=bridgeWalkwayPoint(art,city,street,station,offset-width*.5f);
            const auto outer=bridgeWalkwayPoint(art,city,street,station,offset+width*.5f);
            return std::array{inner+up*bottom,inner+up*top,outer+up*top,outer+up*bottom};
        };
        const unsigned steps=std::max(1u,unsigned(std::ceil((to-from)/1.4f)));
        auto a=section(from);
        if (closeFrom) mesh.quad(a[0],a[1],a[2],a[3],tint,street.heading(from,true)*-1.f);
        for (unsigned step=1;step<=steps;++step) {
            const float station=step==steps?to:rf::mix(from,to,float(step)/float(steps));
            const auto b=section(station);
            const auto side=street.lateral(station);
            const std::array normals{side*-1.f,up,side,up*-1.f};
            for (unsigned face=0;face<4;++face) {
                const unsigned next=(face+1u)%4u;
                mesh.quad(a[face],b[face],b[next],a[next],tint,normals[face]);
            }
            a=b;
        }
        if (closeTo) mesh.quad(a[0],a[1],a[2],a[3],tint,street.heading(to,true));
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
        std::array<RailMount,2> mounts{};
        unsigned mountCount=0;
        for (float side:{-1.f,1.f}) {
            const float edge=side*(width+street.sidewalk-.10f);
            if (!railFits(s,far,edge)) continue;
            const bool closeFrom=part==0u || !railFits(stations[part-1u],s,edge);
            const bool closeTo=part+2u==stations.size() || !railFits(far,stations[part+2u],edge);
            mounts[mountCount++]={edge,closeFrom,closeTo};
            const auto at=[&](float t) { return bridgeWalkwayPoint(art,city,street,rf::mix(s,far,t),edge); };
            // Use one bridge grade for low walls, rail bars and mounts at every station.
            sweep(foundry?FoundryStone:Cement,s,far,edge,.44f,-.27f,.38f,closeFrom,closeTo);
            sweep(WeatheredMetal,s,far,edge,.135f,1.055f,1.205f,closeFrom,closeTo);
            sweep(WeatheredMetal,s,far,edge,.053f,.597f,.643f,closeFrom,closeTo);
            const auto center=at(.5f);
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
        // Every span ends on the same station frame the next span starts on.
        // The deck top and underside remain joined through a curve or grade change.
        const float halfDeck=width+street.sidewalk;
        sweep(Cement,s,far,0.f,2.f*(halfDeck-.06f),-.622f,-.162f,
            part==0u,part+2u==stations.size(),{.64f,.65f,.61f,1});
        const float midpoint=(s+far)*.5f;
        const bool overWater=overWaterAt(part);
        if (overWater) {
            const Color web=foundry?Color{.74f,.91f,.94f,1}:Color{.69f,.70f,.67f,1};
            const bool start=part==0u || !overWaterAt(part-1u);
            const bool end=part+2u==stations.size() || !overWaterAt(part+1u);
            for (float line:{-.84f,-.31f,.31f,.84f})
                bridgeGirderSpan(art,city,street,s,far,halfDeck*line,start,end,web);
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
        art.flush(SceneryLayer::Infrastructure);
        for (const auto& mount:std::span(mounts).first(mountCount))
            bridgeRailHardware(art,city,street,s,far,mount.offset,mount.first,mount.last);
        if (overWater) bridgeGirderHardware(art,city,street,midpoint);
        art.flush(SceneryLayer::CloseDetail);
    }
    if (foundry) foundryBridgeArches(art,city,street,first-4.f,last+4.f);
}

} // namespace relay::scenery
