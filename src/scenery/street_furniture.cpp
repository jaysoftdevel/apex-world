#include "furniture.hpp"
#include "roads.hpp"
#include "props.hpp"
#include "vegetation.hpp"
#include "city_queue.hpp"
#include "sign_atlas.hpp"
#include "signs.hpp"
#include "obstacle_grid.hpp"

#include <cstdio>
#include <memory>

namespace relay::scenery {

void bicycle(Art& a,V3 base,V3 forward,Color paint) {
    const V3 right=rf::cross({0,1,0},forward);
    const auto at=[&](float x,float y,float z) { return base+right*x+V3{0,y,0}+forward*z; };
    for (float axle:{-.53f,.53f}) {
        std::array<V3,17> points;
        for (std::size_t i=0;i<points.size();++i) {
            const float turn=float(i)*rf::pi/8.f;
            points[i]=at(0,.343f+std::sin(turn)*.326f,axle+std::cos(turn)*.326f);
        }
        a.pipe(Rubber,points,.017f);
        for (unsigned i=0;i<8;++i)
            a.beam(Steel,at(0,.343f,axle),points[i*2u],.009f,.009f,{.75f,.75f,.73f,1});
    }
    const V3 rear=at(0,.343f,-.53f),front=at(0,.343f,.53f);
    const V3 seat=at(0,.79f,-.22f),crank=at(0,.33f,-.04f),head=at(0,.75f,.35f);
    for (const auto& [p,q]:std::array{std::pair{rear,seat},std::pair{rear,crank},std::pair{seat,crank},
                                     std::pair{seat,head},std::pair{head,crank},std::pair{head,front}})
        a.beam(WeatheredMetal,p,q,.035f,.035f,paint);
    a.beam(Steel,seat,at(0,.94f,-.29f),.025f,.025f);
    a.rounded(Charcoal,at(0,.948f,-.28f),{.141f,.046f,.251f},{.72f,.62f,.53f,1},std::atan2(forward.x,forward.z));
    a.pipe(Steel,std::array{at(-.252f,.96f,.41f),at(0,.996f,.36f),at(.252f,.96f,.41f)},.014f);
    a.beam(Steel,head,at(0,.996f,.36f),.029f,.030f);
    a.rounded(Vermilion,at(0,.48f,-.78f),{.038f,.062f,.035f});
}

bool streetFixtureFits(const Art& a,const CityLayout& city,V3 center,float radius) {
    return !city.occupiesService(center,radius+.85f) && clearFixtureFootprint(a,city,center,radius);
}

bool clearFixtureFootprint(const Art& a,const CityLayout& city,V3 center,float radius) {
    center.y=a.pavingGrid.elevation(city,center);
    return city.roadClearance(center)>1.25f && city.waterDistance(center.x,center.z)>3.4f &&
        !city.highway().reserves(center,radius) && a.clearOfStreetWalks(center,radius) &&
        a.fixtureFits(center,radius,1.50f);
}

void transitStopPost(Art& a,V3 base,V3 front,unsigned route) {
    if (!a.fixtureFits(base,.27f,2.61f)) return;
    a.reserveFixture(base,.27f,2.61f);
    const auto right=rf::cross({0,1,0},front);
    const float yaw=std::atan2(front.x,front.z);
    const auto height=[&](float y,float z=0.f) { return base+V3{0,y,0}+front*z; };
    const Color ink{.32f,.77f,.81f,1},cream{.94f,.95f,.87f,1};
    const unsigned appearance=a.roadsideProp(height(1.30f,-.090f),{.16f,2.60f,.16f},yaw,RoadsideKind::Sign);
    a.cyl(Galvanized,height(1.27f,-.090f),{.090f,2.54f,.090f});
    signTray(a,height(2.38f,.033f),front,.40f,.35f);
    a.cube(CoolWindow,height(2.38f,.085f),{.408f,.352f,.016f},ink,yaw);
    signTray(a,height(1.60f,.035f),front,.211f,.30f);
    a.cube(White,height(1.60f,.087f),{.211f,.286f,.012f},cream,yaw);
    a.flushRoadside(appearance);
    lettering(a,White,"BUS",height(2.47f,.095f),right,{0,1,0},.013f,cream);
    const auto number=std::to_string(route);
    lettering(a,White,number,height(2.31f,.095f),right,{0,1,0},.014f,cream);
    for (int row=0;row<6;++row)
        a.cube(SignHousing,height(1.693f-float(row)*.039f,.096f),{row%2?.108f:.153f,.006f,.004f},ink,yaw);
    a.flushRoadside(appearance,SceneryLayer::CloseDetail);
    ++a.art.transitStops;
}

void wasteBin(Art& a,V3 base,float yaw,unsigned design) {
    const Color powder=design==0?Color{.44f,.65f,.54f,1}:Color{.79f,.82f,.73f,1};
    const auto size=design==0?V3{.45f,.73f,.45f}:V3{.53f,.82f,.45f};
    const unsigned appearance=a.roadsideProp(base+V3{0,size.y*.5f,0},size,yaw,RoadsideKind::TrashBin);
    if (design==0) {
        a.cyl(CastIron,base+V3{0,.31f,0},{.37f,.62f,.37f},powder);
        a.cyl(WeatheredMetal,base+V3{0,.66f,0},{.45f,.09f,.45f},powder);
        a.cyl(Charcoal,base+V3{0,.715f,0},{.272f,.019f,.272f},{.34f,.37f,.35f,1});
    } else {
        a.rounded(PressedSteel,base+V3{0,.378f,0},{.515f,.73f,.435f},powder,yaw);
        a.rounded(SignHousing,base+V3{0,.769f,0},{.535f,.110f,.455f},powder,yaw);
        const auto face=rf::rotate({0,.67f,.222f},yaw);
        a.cube(Charcoal,base+face,{.313f,.090f,.024f},{.27f,.34f,.36f,1},yaw);
        a.cube(Accent,base+face-V3{0,.16f,0},{.113f,.111f,.017f},powder,yaw);
    }
    a.flushRoadside(appearance);
    if (design==0)
        for (int i=0;i<10;++i)
            a.cube(WeatheredMetal,base+rf::rotate({0,.334f,.191f},float(i)*rf::pi*.2f),
                {.018f,.52f,.024f},powder,float(i)*rf::pi*.2f);
    a.flushRoadside(appearance,SceneryLayer::CloseDetail);
    ++a.art.wasteBins;
}

namespace {

void pedestrianWayfinding(Art& a,const CityLayout& city) {
    constexpr std::array<std::string_view,5> labels{"WESTBANK", "FOUNDRY", "CIVIC CENTRE", "EASTBANK", "ORCHARD"};
    constexpr std::array<Color,5> finishes{{{.43f,.74f,.64f,1}, {.90f,.65f,.43f,1},
        {.66f,.84f,.83f,1}, {.51f,.72f,.92f,1}, {.73f,.83f,.49f,1}}};
    constexpr V3 up{0,1,0};
    std::array<unsigned,labels.size()> perDistrict{};
    std::vector<V3> boards;
    const auto& roads=city.streets();
    for (unsigned id=0;id<roads.size();++id) {
        const auto& road=roads[id];
        if (road.kind!=StreetKind::Avenue || road.rampDirection || road.sidewalk<3.12f || road.name.empty()) continue;
        const auto begin=city.junctions()[road.junctions[0]].radius+14.f;
        const auto end=road.length-city.junctions()[road.junctions[1]].radius-14.f;
        if (end-begin<22.f) continue;
        const float station=rf::mix(begin,end,.31f+.38f*random01(id*3593u+4523u));
        const auto middle=road.at(station);
        if (city.urbanDensity(middle)<.38f) continue;
        const auto district=unsigned(districtAt(city,middle));
        if (perDistrict[district]>=7u) continue;
        const float side=id%2u?1.f:-1.f;
        auto base=road.at(station,side*(road.halfWidth+road.sidewalk-.48f));
        if (city.nearestRoad(base).street!=id || city.sidewalkClearance(base)>-.32f ||
            !streetFixtureFits(a,city,base,.63f) || !clearAboveRoad(city.highway(),base,2.1f,~0u) ||
            std::ranges::any_of(boards,[&](V3 p){return rf::flatDistance(p,base)<112.f;})) continue;
        base.y=a.pavingGrid.elevation(city,base);
        if (!a.fixtureFits(base,.63f,1.81f)) continue;
        a.reserveFixture(base,.63f,1.81f);
        const auto front=road.lateral(station)*(-side);
        const auto right=rf::cross(up,front);
        const float yaw=std::atan2(front.x,front.z);
        const auto trim=finishes[district];
        a.rounded(BrushedAluminum,base+up*.876f,{.88f,1.752f,.207f},{.71f,.78f,.81f,1},yaw);
        // Flush service door on the pedestrian side of the illuminated directory.
        const auto rear=base+up*.936f-front*.104f;
        a.cube(SignHousing,rear,{.747f,1.475f,.011f},trim,yaw);
        a.cube(BrushedAluminum,rear-front*.009f,{.715f,1.44f,.013f},{},yaw);
        for (float dy:{-.602f,.602f}) {
            a.cube(SignHousing,rear+right*.313f+up*dy-front*.020f,{.022f,.037f,.014f},{},yaw);
        }
        a.rounded(Galvanized,base+up*.066f,{.976f,.132f,.298f},{.57f,.60f,.59f,1},yaw);
        a.rounded(SignHousing,base+up*1.174f+front*.106f,{.826f,1.008f,.025f},{.40f,.51f,.54f,1},yaw);
        a.rounded(White,base+up*1.546f+front*.121f,{.785f,.180f,.008f},trim,yaw);
        a.cube(AnodizedTrim,base+up*.722f+front*.120f,{.724f,.021f,.005f},trim,yaw);
        a.flush(SceneryLayer::ArchitectureDetail);
        a.obstacle(base+up*.876f,{.976f,1.752f,.298f},yaw);
        const auto text=[&a,base,front,right,up,street=road.name,ward=labels[district]] {
            const auto ink=base+front*.131f;
            lettering(a,SignBlack,ward,ink+up*1.546f,right,up,.0095f,{.94f,.99f,.98f,1});
            const auto write=[&](std::string_view word,float height) {
                const float size=std::min(.018f,.725f/(6.f*float(word.size())));
                lettering(a,SignWhite,word,ink+up*height,right,up,size,{.97f,.99f,.98f,1});
            };
            const auto split=street.size()>15?street.find(' ',street.size()/2):std::string_view::npos;
            if (split==std::string_view::npos) write(street,1.217f);
            else {
                write(street.substr(0,split),1.275f);
                write(street.substr(split+1u),1.101f);
            }
            a.flush(SceneryLayer::CloseDetail);
        };
        if (a.deferred) a.deferred->add(base,text);
        else text();
        boards.push_back(base);
        ++perDistrict[district];
        ++a.art.streetFixtures;
    }
}

void lightSidewalks(Art& a,const CityLayout& city) {
    constexpr float height=3.12f;
    constexpr V3 lens{0,height,.31f};
    const auto first=a.art.batches.size();
    a.cyl(CastIron,{0,.12f,0},{.21f,.24f,.21f});
    a.cyl(CastIron,{0,1.56f,0},{.098f,3.12f,.098f});
    constexpr Color powder{.43f,.52f,.55f,1};
    a.cyl(CastIron,{0,.278f,0},{.154f,.079f,.154f},powder);
    a.cyl(CastIron,{0,3.024f,0},{.136f,.147f,.136f},powder);
    a.beam(CastIron,{0,2.857f,0},{0,3.17f,.128f},.046f,.041f,powder);
    a.rounded(CastIron,lens+V3{0,.064f,-.13f},{.25f,.095f,.63f});
    a.cube(CastIron,lens+V3{0,.114f,-.136f},{.21f,.031f,.527f},powder);
    a.cube(WarmDiffuser,lens+V3{0,.013f,0},{.19f,.021f,.34f});
    a.flushRoadside(~0u);
    std::vector<StaticBatch> model(a.art.batches.begin()+first,a.art.batches.end());
    a.art.batches.resize(first);

    const auto neutral=gfx::lightColorTemperature(4320.f);
    const auto warm=gfx::lightColorTemperature(3130.f);
    const auto& roads=city.streets();
    for (unsigned index=0;index<roads.size();++index) {
        const auto& road=roads[index];
        const bool avenue=road.kind==StreetKind::Avenue;
        const auto middle=road.at(road.length*.5f);
        const float density=city.urbanDensity(middle);
        if ((road.kind!=StreetKind::Local && !avenue) || road.rampDirection ||
            density<.29f || road.sidewalk<2.04f) continue;
        const float start=city.junctions()[road.junctions[0]].radius+8.f;
        const float end=road.length-city.junctions()[road.junctions[1]].radius-8.f;
        const float spacing=avenue?21.f:27.f;
        const bool bothSides=density>.65f || avenue;
        const auto district=districtAt(city,middle);
        const bool white=district==District::Civic || district==District::Eastbank;
        for (const float side:{-1.f,1.f}) {
            if (!bothSides && side!=(index%2u?1.f:-1.f)) continue;
            // Stagger the two pedestrian circuits. The pole stays at the back of the walk.
            const float lead=(side>0.f?spacing*.34f:0.f)+random01(index*257u+797u)*4.f;
            for (float station=start+lead;station<end;station+=spacing) {
                auto foot=road.at(station,side*(road.halfWidth+road.sidewalk-.32f));
                foot.y=a.pavingGrid.elevation(city,foot)+.011f;
                if (city.nearestRoad(foot).street!=index || city.sidewalkClearance(foot)>-.19f ||
                    !streetFixtureFits(a,city,foot,.23f) ||
                    !clearAboveRoad(city.highway(),foot,height+.18f,~0u)) continue;
                const auto inward=road.lateral(station)*(-side);
                const auto yaw=std::atan2(inward.x,inward.z);
                const auto pose=objectBasis(foot,yaw);
                const auto source=rf::transformPoint(pose,lens+V3{0,.013f,0});
                const auto back=foot+V3{0,height,0};
                if (city.roadClearance(source)<=1.f || city.sidewalkClearance(source)>=0.f ||
                    !a.fixtureFits(foot,.17f,height+.15f) || !a.spanFits(back,source,.235f)) continue;
                a.reserveFixture(foot,.17f,height+.15f);
                a.reserveSpan(back,source,.235f);
                const auto appearance=a.roadsideProp(foot+V3{0,height*.5f,0},
                    {.19f,height,.19f},yaw,RoadsideKind::StreetLight);
                const float sine=std::abs(std::sin(yaw)),cosine=std::abs(std::cos(yaw));
                for (auto part:model) {
                    if (part.lampDiffuser && white) part.material=a.finish[NeutralDiffuser];
                    part.model=pose;
                    part.center=rf::transformPoint(pose,part.center);
                    const auto e=part.halfExtent;
                    part.halfExtent={e.x*cosine+e.z*sine,e.y,e.x*sine+e.z*cosine};
                    part.roadsideSign=appearance;
                    part.detailRange=137.f;
                    a.art.batches.push_back(std::move(part));
                }
                auto light=stripLight(source,inward*.43f+V3{0,-1,0},inward*.14f,.085f,
                    avenue?570.f:450.f,12.f,.49f,1.02f,white?neutral:warm);
                light.fogScattering=.06f;
                light.contactShadowReach=0.f;
                a.art.walkwayLights.push_back(unsigned(a.art.lights.size()));
                a.roadsideLight(light,appearance);
            }
        }
    }
}

} // namespace

void streetAmenities(Art& a,const CityLayout& city) {
    const auto available=[&](V3 center,float radius) { return streetFixtureFits(a,city,center,radius); };
    for (unsigned i=0;i<city.streets().size();++i) {
        const auto& street=city.streets()[i];
        if (street.plannedNeighborhood || street.kind==StreetKind::Bridge || street.length<63.f ||
            street.rampDirection || street.dividedParkway() || street.access!=CityStreet::AirportAccess::Public) continue;
        const unsigned seed=i*12143u+1189u;
        const float side=i%2u?1.f:-1.f;
        const bool orchard=street.kind==StreetKind::Orchard;
        const bool shelter=street.kind==StreetKind::Avenue && street.sidewalk>=2.97f && i%3u!=0u;
        if (orchard && i%3u!=0u) continue;
        if (!orchard && !shelter && i%4u!=0u) continue;
        if (!orchard && street.sidewalk<2.52f) continue;
        const float station=street.length*(.32f+.36f*random01(seed));
        const float radius=shelter?1.81f:orchard?1.22f:1.02f;
        const float height=shelter?2.54f:orchard?1.44f:.97f;
        const auto candidate=[&](float flank) {
            const float edge=street.vergeWidth(station,flank);
            auto pos=street.at(station,flank*(street.halfWidth+(orchard?3.46f:edge-(shelter?.78f:.54f))));
            pos.y=a.pavingGrid.elevation(city,pos);
            return pos;
        };
        const auto fits=[&](V3 p) {
            return available(p,radius) && a.fixtureFits(p,radius,height) &&
                city.roadClearance(p)>radius+.18f &&
                (orchard || city.sidewalkClearance(p)<-(shelter?.65f:.41f));
        };
        auto base=candidate(side);
        if (!fits(base)) {
            base=candidate(-side);
            if (!fits(base)) continue;
        }
        const auto district=districtAt(city,base);
        if (orchard?city.landUse(base)!=LandUse::Orchard:district==District::Orchard) continue;
        a.reserveFixture(base,radius,height);
        const V3 across=street.lateral(station);
        const V3 front=across*(rf::dot(base-street.at(station),across)>0.f?-1.f:1.f);
        const V3 right=rf::cross({0,1,0},front);
        const float yaw=std::atan2(front.x,front.z);
        const auto at=[&](float x,float y,float z) { return base+right*x+V3{0,y,0}+front*z; };
        const Color stain=orchard?Color{.93f,.73f,.48f,1}:Color{.69f,.62f,.52f,1};
        const Color paint=district==District::Eastbank?Color{.45f,.74f,.83f,1}:Color{.72f,.55f,.36f,1};
        if (orchard) {
            a.rounded(Timber,at(0,.47f,0),{1.98f,.94f,.74f},stain,yaw);
            a.rounded(Timber,at(0,.957f,0),{2.04f,.075f,.82f},stain,yaw);
            a.obstacle(at(0,.48f,0),{1.98f,.96f,.74f},yaw);
            a.flush();
            for (float x:{-.53f,.03f,.59f}) {
                stockCrate(a,at(x,.99f,0),yaw,.47f);
                for (int fruit=0;fruit<4;++fruit)
                    a.bucket[Vermilion].add(a.crown,rf::compose(at(x-.135f+float(fruit%2)*.207f,1.24f,-.096f+float(fruit/2)*.151f),
                        {},{.125f,.099f,.119f}),{1.f,.91f,.61f,1});
            }
            a.rounded(Charcoal,at(0,.66f,.394f),{1.59f,.31f,.036f},{.82f,.93f,.77f,1},yaw);
            lettering(a,White,"ORCHARD PRODUCE",at(0,.65f,.417f),right,{0,1,0},.022f);
        } else if (shelter) {
            constexpr float span=3.25f;
            const auto appearance=a.roadsideProp(at(0,1.235f,-.21f),{span,2.47f,.54f},yaw,
                RoadsideKind::BusShelter);
            const auto canopy=[&](float x,float station) {
                return at(x,2.29f+.137f*std::sin(station*rf::pi),rf::mix(-.596f,.615f,station));
            };
            for (float x:{-1.51f,1.51f}) {
                a.rounded(CastIron,at(x,1.08f,-.42f),{.085f,2.17f,.085f},paint,yaw);
                a.beam(Steel,at(x,2.13f,-.44f),canopy(x,.35f),.072f,.087f,paint);
            }
            constexpr unsigned roofSections=8,roofBays=5;
            const Color frame{.63f,.72f,.75f,1};
            const Color glazing=district==District::Eastbank?Color{.67f,.89f,1.f,1}:Color{.73f,.88f,.87f,1};
            const auto panel=[&](float x,float station) {
                const auto normal=rf::normalized(V3{0,1.211f,0}-front*(.137f*rf::pi*std::cos(station*rf::pi)));
                return gfx::Vertex{canopy(x,station),normal,glazing,x/span+.5f,station};
            };
            for (unsigned section=0;section<roofSections;++section) {
                const float start=float(section)/roofSections,end=float(section+1u)/roofSections;
                a.bucket[DisplayGlass].smoothQuad(panel(-span*.5f,start),panel(span*.5f,start),
                    panel(span*.5f,end),panel(-span*.5f,end));
                for (unsigned bay=0;bay<=roofBays;++bay) {
                    const float x=span*(float(bay)/roofBays-.5f);
                    a.beam(Steel,canopy(x,start),canopy(x,end),.041f,.039f,frame);
                }
            }
            for (float edge:{-.574f,.590f})
                a.cube(WeatheredMetal,at(0,2.276f,edge),{span,.083f,.072f},paint,yaw);
            a.rounded(Charcoal,at(0,2.266f,.626f),{1.78f,.171f,.071f},{.55f,.83f,.77f,1},yaw);
            a.rounded(Timber,at(-.36f,.47f,-.24f),{1.92f,.095f,.33f},stain,yaw);
            for (float x:{-1.08f,.37f}) a.rounded(CastIron,at(x,.226f,-.24f),{.076f,.43f,.26f},paint,yaw);
            a.flushRoadside(appearance);
            lettering(a,White,"GLASSPORT TRANSIT",at(0,2.269f,.674f),right,{0,1,0},.0143f,{.92f,1.f,.97f,1});
            a.cube(DisplayGlass,at(-.36f,1.21f,-.44f),{2.07f,1.76f,.024f},paint,yaw);
            for (float x:{-1.39f,-.69f,.0f,.68f}) {
                a.cube(Steel,at(x,1.218f,-.414f),{.037f,1.79f,.035f},frame,yaw);
                for (float y:{.41f,2.049f})
                    a.cube(WeatheredMetal,at(x,y,-.383f),{.072f,.065f,.031f},frame,yaw);
            }
            a.rounded(Charcoal,at(1.02f,1.30f,-.43f),{.77f,1.69f,.056f},paint,yaw);
            a.cube(CoolWindow,at(1.02f,1.85f,-.398f),{.64f,.33f,.013f},paint,yaw);
            lettering(a,White,"CITY TRANSIT",at(1.02f,1.85f,-.382f),right,{0,1,0},.011f);
            a.beam(Steel,at(.711f,.98f,-.385f),at(.711f,1.62f,-.385f),.011f,.013f,frame);
            for (int stop=0;stop<5;++stop) {
                const float y=1.62f-float(stop)*.16f;
                a.cube(White,at(.99f,y,-.393f),{.39f,.013f,.009f},{.70f,.8f,.70f,1},yaw);
                a.cube(BlueLamp,at(.711f,y,-.389f),{.038f,.035f,.012f},paint,yaw);
            }
            a.cube(WarmDiffuser,at(0,2.165f,.23f),{2.75f,.017f,.041f},{.88f,.91f,.93f,1},yaw);
            a.roadsideLight(stripLight(at(0,2.136f,.23f),front*.11f-V3{0,1,0},right*1.30f,.067f,
                229.f,7.4f,.39f,.85f,gfx::lightColorTemperature(3900.f)),appearance);
            if (i%3u!=1u) {
                const unsigned campaign=(i*7u+unsigned(district))%adAtlas.size();
                for (float x:{-1.26f,-.13f})
                    a.cube(AnodizedTrim,at(x,1.425f,-.405f),{.070f,.93f,.073f},frame,yaw);
                ledCabinet(a,adAtlas,campaign,CitySignType::Shelter,at(-.694f,1.443f,-.318f),front,
                    1.277f,.6385f,.079f);
            }
            a.flushRoadside(appearance,SceneryLayer::ArchitectureDetail);
            V3 post=at(2.24f,0.f,.57f);
            post.y=a.pavingGrid.elevation(city,post);
            if (city.sidewalkClearance(post)<-.24f && available(post,.27f))
                transitStopPost(a,post,front,1u+i%11u);
        } else {
            roadsideBench(a,base,yaw+rf::pi,stain);
            auto bin=at(1.48f,0,0);
            bin.y=a.pavingGrid.elevation(city,bin);
            if (city.sidewalkClearance(bin)<-.35f && available(bin,.37f))
                wasteBin(a,bin,yaw,(i/4u)%2u);
            auto bikeAt=at(-2.71f,0,.13f);
            bikeAt.y=a.pavingGrid.elevation(city,bikeAt);
            if (i%8u==0u && city.sidewalkClearance(bikeAt)<-.32f && available(bikeAt,.94f) &&
                std::abs(bikeAt.y-base.y)<.045f) {
                a.reserveFixture(bikeAt,.94f,1.08f);
                a.obstacle(bikeAt+V3{0,.43f,0},{1.75f,.86f,.49f},yaw);
                a.pipe(Steel,std::array{at(-2.38f,.025f,.08f),at(-2.38f,.66f,.08f),at(-2.49f,.78f,.08f),
                    at(-3.09f,.78f,.08f),at(-3.21f,.66f,.08f),at(-3.21f,.025f,.08f)},.031f);
                bicycle(a,bikeAt,right,paint);
            }
        }
        a.flush(SceneryLayer::ArchitectureDetail);
    }
}

void sidewalkFurniture(Art& a,const CityLayout& city) {
    // Entrances, overpasses, waiting shelters and tree wells are all indexed now.
    // Previously cycle racks and rain gardens were emitted during street meshing.
    for (unsigned i=0;i<city.streets().size();++i) {
        const auto& road=city.streets()[i];
        if (road.plannedNeighborhood || road.kind==StreetKind::Bridge || road.kind==StreetKind::Orchard ||
            road.rampDirection || road.dividedParkway() || road.access!=CityStreet::AirportAccess::Public ||
            road.sidewalk<2.85f) continue;
        const float start=city.junctions()[road.junctions[0]].radius+15.2f;
        const float end=road.length-city.junctions()[road.junctions[1]].radius-15.2f;
        for (unsigned slot=0;start+float(slot)*36.f<end;++slot) {
            const unsigned key=i*2179u+slot*6581u;
            const float station=start+float(slot)*36.f+random01(key)*4.f;
            sidewalkFixture(a,city,road,station,key%2u?1.f:-1.f,(key/3u)%3u);
        }
        const float first=city.junctions()[road.junctions[0]].radius+12.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-12.f;
        if (last-first<14.f) continue;
        const unsigned seed=i*11311u+717u;
        const float s=rf::mix(first,last,.25f+.48f*random01(seed));
        const float side=i%2u?1.f:-1.f;
        const auto front=road.lateral(s)*(-side);
        const float yaw=std::atan2(front.x,front.z);
        const auto position=[&](float at,float inset) {
            auto p=road.at(at,side*(road.halfWidth+road.vergeWidth(at,side)-inset));
            p.y=a.pavingGrid.elevation(city,p);
            return p;
        };
        const auto available=[&](V3 p,float radius) {
            return city.sidewalkClearance(p)<-radius-.06f && streetFixtureFits(a,city,p,radius);
        };
        if (city.landUse(road.at(s))==LandUse::Meadow && i%4u!=0u) continue;
        const bool avenue=road.kind==StreetKind::Avenue;
        if (avenue && i%3u==0u) {
            const auto at=position(s,.49f);
            if (available(at,.27f)) transitStopPost(a,at,front,1u+i%11u);
        }
        if (avenue || i%3u==0u) {
            const auto at=position(std::min(s+4.2f,last),.48f);
            if (available(at,.36f)) wasteBin(a,at,yaw,i%2u);
        }
        const auto at=position(std::max(s-6.2f,first),.48f);
        if (i%2u!=0u || i%6u==0u || !available(at,.407f)) continue;
        if (i%6u==2u) {
            a.rounded(PressedSteel,at+V3{0,.50f,0},{.595f,.954f,.411f},{.66f,.80f,.67f,1},yaw);
            a.cube(Charcoal,at+front*.218f+V3{0,.63f,0},{.257f,.019f,.032f},{.56f,.65f,.56f,1},yaw);
            a.cube(Galvanized,at+V3{0,.055f,0},{.653f,.092f,.459f},{.70f,.71f,.66f,1},yaw);
            const auto face=at+front*.212f;
            const auto across=rf::cross({0,1,0},front);
            a.cube(Galvanized,at+V3{0,.972f,0},{.636f,.049f,.456f},{.63f,.68f,.65f,1},yaw);
            a.cube(PressedSteel,face+V3{0,.364f,0},{.459f,.459f,.026f},{.59f,.69f,.57f,1},yaw);
            a.cube(Charcoal,face+across*.147f+V3{0,.413f,0},{.026f,.111f,.052f},{.67f,.72f,.70f,1},yaw);
            for (unsigned vent=0;vent<5u;++vent)
                a.cube(PressedSteel,face+V3{0,.71f+float(vent)*.041f,0},
                    {.381f,.024f,.038f},{.38f,.46f,.38f,1},yaw);
            a.obstacle(at+V3{0,.48f,0},{.60f,.96f,.42f},yaw);
        } else {
            const auto right=rf::cross({0,1,0},front);
            for (const float shift:{-.20f,.20f}) {
                const auto p=at+right*shift;
                a.pipe(Galvanized,std::array{p-front*.26f,p-front*.26f+V3{0,.62f,0},
                    p-front*.19f+V3{0,.72f,0},p+front*.19f+V3{0,.72f,0},p+front*.26f+V3{0,.62f,0},p+front*.26f},.024f);
            }
            a.obstacle(at+V3{0,.36f,0},{.47f,.72f,.57f},yaw);
        }
        a.flush();
        ++a.art.streetFixtures;
    }
    lightSidewalks(a,city);
    pedestrianWayfinding(a,city);
    marketFurniture(a,city);
}

void sidewalkWalks(Art& a,const CityLayout& city) {
    ObstacleGrid obstacles(a.art.obstacles);
    std::vector<bool> shoppingStreet(city.streets().size());
    for (const auto& building:a.art.mapBuildings)
        if (building.commercial && building.sourceStreet) shoppingStreet[*building.sourceStreet]=true;
    std::array<unsigned,8> neighborhoodWalks{};
    for (unsigned i=0;i<city.streets().size();++i) {
        const auto& street=city.streets()[i];
        const bool neighborhood=street.plannedNeighborhood;
        const auto middle=street.at(street.length*.5f);
        const unsigned district=unsigned(middle.x>=0.f)+2u*unsigned(middle.z>=0.f)+4u*unsigned(street.outskirts);
        if (street.rampDirection || street.kind==StreetKind::Orchard || street.kind==StreetKind::Bridge ||
            street.sidewalk<(neighborhood?1.4f:2.01f)) continue;
        if (neighborhood) {
            if (neighborhoodWalks[district]>=18 || (!shoppingStreet[i] && i%7u!=0u)) continue;
        } else if (street.kind==StreetKind::Local && i%3u==1u) continue;
        const float first=city.junctions()[street.junctions[0]].radius+9.f;
        const float last=street.length-city.junctions()[street.junctions[1]].radius-9.f;
        if (last-first<10.f) continue;
        for (float side:{-1.f,1.f}) {
            const unsigned seed=i*11881u+unsigned(side>0.f)*6817u+3217u;
            if (neighborhood) {
                if (neighborhoodWalks[district]>=18 || side!=(i%2u==0u?-1.f:1.f)) continue;
            } else if (street.kind==StreetKind::Local && side>0.f && i%4u!=0u) continue;
            const float length=std::min(last-first,12.f+random01(seed+677u)*13.f);
            for (unsigned attempt=0;attempt<7;++attempt) {
                const float along=rf::mix(first,last-length,random01(seed+attempt*101u));
                const float offset=side*(street.halfWidth+street.sidewalk*(.48f+.28f*random01(seed+attempt*361u)));
                const V3 start=street.at(along,offset),end=street.at(along+length,offset);
                const auto safe=[&](V3 p) {
                    return city.roadClearance(p)>=.79f && city.sidewalkClearance(p)<-.31f &&
                        city.waterDistance(p.x,p.z)>3.3f && !city.occupiesService(p,1.25f);
                };
                bool clear=true;
                for (unsigned step=0;step<=6 && clear;++step) clear=safe(rf::mix(start,end,float(step)/6.f));
                if (!clear) continue;
                const V3 center=(start+end)*.5f;
                const float reach=length*.5f+.45f;
                const bool blocked=obstacles.any(center,reach,reach,[&](const WorldObstacle& obstacle) {
                    const V3 delta=center-obstacle.position;
                    const float extent=length*.5f+std::hypot(obstacle.halfExtent.x,obstacle.halfExtent.z)+.45f;
                    if (std::abs(delta.x)>extent || std::abs(delta.z)>extent) return false;
                    const V3 p=rf::rotate(delta,-obstacle.yaw);
                    const V3 d=rf::rotate((end-start)*.5f,-obstacle.yaw);
                    return std::abs(p.x)<std::abs(d.x)+obstacle.halfExtent.x+.43f &&
                        std::abs(p.z)<std::abs(d.z)+obstacle.halfExtent.z+.43f;
                });
                if (blocked) continue;
                a.art.sidewalkWalks.push_back({start,end,seed});
                if (neighborhood) ++neighborhoodWalks[district];
                break;
            }
        }
    }
}

} // namespace relay::scenery
