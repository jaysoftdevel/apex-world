#include "bridge_structure.hpp"
#include "bridge_geometry.hpp"
#include "highway_concrete.hpp"
#include "roads.hpp"
#include "props.hpp"
#include "signs.hpp"

namespace relay::scenery {
namespace {

constexpr V3 up{0,1,0};
constexpr Color zinc{.88f,.95f,.97f,1}, connectionSteel{.69f,.76f,.79f,1};

void boltHead(MeshBuilder& mesh,V3 seat,V3 axis,V3 normal,float across,float height) {
    constexpr float hex=.8660254f;
    constexpr std::array corners{std::array{1.f,0.f},std::array{.5f,hex},std::array{-.5f,hex},
        std::array{-1.f,0.f},std::array{-.5f,-hex},std::array{.5f,-hex}};
    const V3 u=axis*(across*.5f),v=rf::cross(axis,normal)*(across*.5f);
    const V3 head=normal*height;
    const auto at=[&](unsigned i) { return u*corners[i][0]+v*corners[i][1]; };
    for (unsigned i=0;i<corners.size();++i) {
        const auto a=at(i),b=at((i+1u)%corners.size());
        mesh.quad(seat+a,seat+b,seat+b+head,seat+a+head,connectionSteel,a+b);
    }
    for (unsigned i=1;i+1u<corners.size();++i)
        mesh.triangle(seat+head+at(0),seat+head+at(i),seat+head+at(i+1u),zinc,normal);
}

void flushBolts(Art& art,MeshBuilder& bolts) {
    if (bolts.vertices.empty()) return;
    art.bucket[Galvanized].vertices=std::move(bolts.vertices);
    art.flush(SceneryLayer::CloseDetail);
}

void concreteBlock(Art& art,const Mesh& unit,V3 center,V3 size,Color cement,float yaw) {
    auto& batch=art.bucket[HighwayCast];
    const auto first=batch.vertices.size();
    batch.box(unit,center,size,cement,yaw);
    const V3 right{std::cos(yaw),0.f,-std::sin(yaw)},front{std::sin(yaw),0.f,std::cos(yaw)};
    const float phase=concreteWeatherField(center,.08f,2117u);
    const CastCoordinates cap(std::max(size.x,size.z),phase);
    for (auto& vertex:std::span(batch.vertices).subspan(first)) {
        const auto d=vertex.p-center;
        const float localX=rf::dot(d,right),localZ=rf::dot(d,front);
        const float across=std::abs(rf::dot(vertex.n,right)),along=std::abs(rf::dot(vertex.n,front));
        const bool horizontal=std::abs(vertex.n.y)>std::max(across,along);
        const auto uv=cap(horizontal || across<=along?localX:localZ,horizontal?localZ:d.y);
        vertex.u=uv.u;
        vertex.v=uv.v;
        const float underside=rf::clamp(.5f-d.y/size.y);
        vertex.c=highwayConcreteColor(vertex.p,cement,.13f+.45f*underside);
    }
}

}

void bridgeRailHardware(Art& art,const CityLayout& city,const CityStreet& bridge,
                        float from,float to,float offset,bool first,bool last) {
    const auto sleeve=[&](float at,float length) {
        const auto p=bridgeWalkwayPoint(art,city,bridge,at,offset);
        const auto tangent=bridge.heading(at,true);
        const float yaw=std::atan2(tangent.x,tangent.z);
        art.cube(PressedSteel,p+up*1.130f,{.169f,.179f,length},zinc,yaw);
        art.cube(PressedSteel,p+up*.620f,{.085f,.073f,length},zinc,yaw);
    };
    const float sleeveLength=std::min(.23f,(to-from)*.4f);
    if (first) sleeve(from+sleeveLength*.48f,sleeveLength);
    if (last) sleeve(to-sleeveLength*.48f,sleeveLength);
    if (!first && to-from>.8f) sleeve(from,.116f);
    if (to-from<.95f) return;

    auto& anchors=art.bucket[Galvanized];
    for (float part:{0.f,.25f,.50f,.75f}) {
        const float station=rf::mix(from,to,part);
        const auto footing=bridgeWalkwayPoint(art,city,bridge,station,offset);
        const auto forward=bridge.heading(station,true),right=bridge.lateral(station);
        for (float along:{-.077f,.077f}) for (float across:{-.073f,.073f})
            boltHead(anchors,footing+up*.417f+forward*along+right*across,right,up,.035f,.023f);
        // A weld plate transfers the post's sideways load into the cast base.
        const auto top=footing+up*.587f;
        const auto base=footing+up*.413f;
        art.beam(PressedSteel,base+right*.079f,top+right*.030f,.029f,.031f,connectionSteel);
        art.beam(PressedSteel,base-right*.079f,top-right*.030f,.029f,.031f,connectionSteel);
    }
}

void bridgeGirderHardware(Art& art,const CityLayout& city,const CityStreet& bridge,float station) {
    const auto right=bridge.lateral(station),forward=bridge.heading(station,true);
    const float yaw=std::atan2(forward.x,forward.z);
    const float halfDeck=bridge.halfWidth+bridge.sidewalk;
    for (float side:{-1.f,1.f}) {
        const float lateral=side*halfDeck*.84f;
        auto web=bridge.at(station,lateral);
        web.y=bridgePavementHeight(art,city,bridge,station,lateral)-.69f;
        // A doubler at the steel cross frame bolts into the flange between its lips.
        art.cube(PressedSteel,web,{.284f,.374f,.258f},connectionSteel,yaw);
        const auto face=web+right*(side*.141f);
        for (float height:{-.112f,.112f}) for (float along:{-.078f,.078f})
            boltHead(art.bucket[Galvanized],face+up*height+forward*along,up,right*side,.043f,.018f);
    }
}

void bridgeServiceSpan(Art& art,const CityLayout& city,const CityStreet& bridge,
                       float from,float to,float halfDeck,std::size_t section) {
    if (to-from<3.4f || city.urbanDensity(bridge.at((from+to)*.5f))<.32f) return;
    const auto at=[&](float station,float across,float below) {
        return bridgeWalkwayPoint(art,city,bridge,station,across)-up*below;
    };
    const float centre=(from+to)*.5f;
    const auto direction=bridge.heading(centre,true);
    const float yaw=std::atan2(direction.x,direction.z);
    constexpr Color cable{.49f,.54f,.56f,1}, tray{.57f,.67f,.69f,1};
    for (const float side:{-1.f,1.f}) {
        const float across=side*halfDeck*.55f;
        bool clear=true;
        for (const float station:{from,centre,to}) {
            const auto underside=at(station,across,.84f);
            const float floor=city.landElevation(underside.x,underside.z);
            const bool river=city.waterDistance(underside.x,underside.z)<0.f;
            clear&=river?underside.y-CityLayout::waterLevel>1.3f:underside.y-floor>5.1f;
        }
        if (!clear) continue;
        const auto start=at(from+.065f,across,.754f),end=at(to-.065f,across,.754f);
        const auto mid=at(centre,across,.754f);
        const auto span=std::array{start,mid,end};
        art.pipe(MarineSteel,span,.043f,cable);
        const auto inner=across-side*.162f;
        const auto conduit=std::array{at(from+.065f,inner,.697f),at(centre,inner,.697f),at(to-.065f,inner,.697f)};
        art.pipe(Galvanized,conduit,.027f,tray);
        for (const float fraction:{.16f,.64f}) {
            const float station=rf::mix(from,to,fraction);
            art.cube(PressedSteel,at(station,across-side*.073f,.697f),{.28f,.14f,.092f},tray,yaw);
            art.cube(WeatheredMetal,at(station,across,.772f),{.137f,.061f,.147f},zinc,yaw);
        }
        if ((section+unsigned(side>0.f))%3u!=0u) continue;
        const auto enclosure=at(centre,across+side*.11f,.694f);
        art.rounded(MarineSteel,enclosure,{.253f,.126f,2.52f},tray,yaw);
        for (const float offset:{-.92f,.92f})
            art.cube(PressedSteel,enclosure+direction*offset-up*.06f,{.261f,.044f,.19f},zinc,yaw);
        const Color tint=side>0.f?Color{.34f,.78f,.98f,1}:gfx::lightColorTemperature(3930.f);
        const auto panel=enclosure-up*.073f;
        art.cube(Glow,panel,{.156f,.026f,2.14f},colored(tint,.81f),yaw);
        auto lamp=stripLight(panel-up*.046f,{0,-1,0},direction*.99f,.087f,1635.f,15.1f,.45f,1.08f,tint);
        lamp.contactShadowReach=0.f;
        lamp.fogScattering=.62f;
        lamp.stableDirectLighting=true;
        art.art.entryLights.push_back(unsigned(art.art.lights.size()));
        art.art.lights.push_back(lamp);
    }
}

void highwaySupports(Art& art,const CityLayout& city,const Highway& highway,const HighwayBridgePlan& plan,Color concrete) {
    // A tangent-continuous rounded square preserves the column footprint.
    // Share its perimeter between plinth, splash band and shaft UVs.
    constexpr float flat=.74f;
    static const auto corners=[] {
        std::array<std::array<float,2>,16> points{};
        for (unsigned face=0;face<4;++face) {
            for (unsigned step=0;step<4;++step) {
                const float angle=float(step)*rf::pi/6.f;
                float x=-flat-(1.f-flat)*std::cos(angle),z=-flat-(1.f-flat)*std::sin(angle);
                for (unsigned turn=0;turn<face;++turn) {
                    const float prior=x;
                    x=-z;
                    z=prior;
                }
                points[face*4+step]={x,z};
            }
        }
        return points;
    }();
    std::array<float,corners.size()+1u> circumference{};
    for (unsigned i=0;i<corners.size();++i) {
        const auto& a=corners[i];
        const auto& b=corners[(i+1u)%corners.size()];
        circumference[i+1u]=circumference[i]+std::hypot(b[0]-a[0],b[1]-a[1]);
    }
    unsigned litSection=~0u;
    float lastFixture=0.f;
    for (const auto& support:plan.supports) {
        const auto& road=highway.sections()[support.section];
        const auto station=road.at(support.distance);
        const auto forward=rf::cross(station.right,{0,1,0});
        const float yaw=std::atan2(-station.right.z,station.right.x);
        const float capTop=station.center.y-Highway::deckThickness-HighwaySupport::bearingHeight;
        const float capBottom=capTop-support.capHeight;
        const auto position=[&](V3 p,float height) { return V3{p.x,height,p.z}; };
        MeshBuilder bolts;
        const auto bearing=[&](V3 p,float width) {
            const auto pad=position(p,capTop);
            art.cube(PressedSteel,pad+V3{0,.023f,0},{width,.046f,width},concrete,yaw);
            art.cube(Rubber,pad+V3{0,.083f,0},{width*.80f,.074f,width*.80f},{.79f,.79f,.75f,1},yaw);
            art.cube(PressedSteel,pad+V3{0,.125f,0},{width*.87f,.010f,width*.87f},connectionSteel,yaw);
            for (float across:{-.44f,.44f}) for (float along:{-.44f,.44f})
                boltHead(bolts,pad+up*.045f+(station.right*across+forward*along)*width,
                    station.right,up,width*.088f,.034f);
        };
        if (support.capHeight>0.f) {
            const V3 capCenter=position(station.center,(capTop+capBottom)*.5f);
            const V3 capSize{support.capHalfWidth*2.f,support.capHeight,support.capDepth};
            if (road.mainline()) {
                const auto access=station.at(support.capHalfWidth+.18f);
                const V3 box{access.x,capCenter.y,access.z};
                art.repeatedBevel(WeatheredMetal,box,{.43f,.57f,.36f},colored(concrete,.62f),yaw,SceneryLayer::CloseDetail);
                art.repeatedBevel(Galvanized,box+V3{0,.285f,0},{.51f,.065f,.40f},
                    {.65f,.73f,.70f,1},yaw,SceneryLayer::CloseDetail);
            }
            concreteBlock(art,art.bevel,capCenter,capSize,colored(concrete,.91f),yaw);
            art.obstacle(capCenter,capSize,yaw);
            for (const float side:{-1.f,1.f}) {
                bearing(station.at(side*(road.mainline()?.76f:.57f)*support.capHalfWidth),road.mainline()?.86f:.61f);
                if (road.mainline()) bearing(station.at(side*.30f*support.capHalfWidth),.86f);
            }
            const float floor=city.elevation(station.center.x,station.center.z);
            const bool clear=capBottom-floor>4.8f && capBottom-floor<18.f && support.capDepth>.58f;
            if (road.mainline() && clear && city.urbanDensity(station.center)>.41f &&
                (litSection!=support.section || support.distance-lastFixture>48.f)) {
                litSection=support.section;
                lastFixture=support.distance;
                const bool river=city.waterDistance(station.center.x,station.center.z)<100.f;
                const Color color=river?Color{.34f,.78f,.99f,1}:gfx::lightColorTemperature(3610.f);
                const auto point=position(station.center,capBottom-.078f);
                const float length=std::min(5.9f,support.capHalfWidth*1.04f);
                art.rounded(Charcoal,point+up*.032f,{length+.16f,.115f,.245f},{.70f,.76f,.76f,1},yaw);
                art.cube(Glow,point-up*.026f,{length,.036f,.137f},colored(color,.83f),yaw);
                for (const float bracket:{-.39f,.0f,.39f})
                    art.cube(MarineSteel,point+station.right*(length*bracket),{.097f,.089f,.258f},connectionSteel,yaw);
                const auto cableEnd=point+station.right*(length*.53f);
                art.pipe(Galvanized,std::array{cableEnd,cableEnd+station.right*.26f,
                    cableEnd+station.right*.34f+up*.073f},.036f,zinc);
                auto light=stripLight(point-up*.068f,{0,-1,0},station.right*(length*.47f),.14f,
                    length*231.f,21.f,.43f,1.08f,color);
                light.contactShadowReach=0.f;
                light.fogScattering=.59f;
                light.stableDirectLighting=true;
                art.art.entryLights.push_back(unsigned(art.art.lights.size()));
                art.art.lights.push_back(light);
            }
        }
        for (unsigned index=0;index<support.footCount;++index) {
            const auto& foot=support.feet[index];
            if (support.capHeight==0.f) bearing(foot.ground,support.columnWidth*.70f);
            const float plinthTop=foot.ground.y+.36f;
            const float footing=support.columnWidth+2.f*HighwaySupport::footingOverhang;
            const float plinthDepth=foot.foundationDepth+.36f;
            const auto plinthCenter=position(foot.ground,plinthTop-plinthDepth*.5f);
            const V3 plinthSize{footing,plinthDepth,footing};
            concreteBlock(art,art.bevel,plinthCenter,plinthSize,colored(concrete,.78f),yaw);
            art.obstacle(plinthCenter,plinthSize,yaw);
            const auto point=[&](unsigned corner,float y,float halfWidth) {
                const auto& [x,z]=corners[corner];
                return position(foot.ground,y)+(station.right*x+forward*z)*halfWidth;
            };
            const auto cornerNormal=[&](unsigned i) {
                const auto [x,z]=corners[i];
                const auto tangent=[&](float v) { return v-std::clamp(v,-flat,flat); };
                return rf::normalized(station.right*tangent(x)+forward*tangent(z));
            };
            const float phase=concreteWeatherField(foot.ground,.114f,7457u);
            const float height=capBottom-plinthTop;
            const float radius=support.columnWidth*.465f;
            const CastCoordinates shaft(circumference.back()*radius,phase,true);
            // The dark splash zone ends close to the plinth. The rest of the
            // pier picks up a softer shadow where it meets the crosshead.
            const float band=std::min(.34f*height,foot.inWater?1.18f:.79f);
            for (unsigned corner=0;corner<corners.size();++corner) {
                const unsigned next=(corner+1u)%corners.size();
                const auto a=point(corner,plinthTop,support.columnWidth*.50f);
                const auto b=point(next,plinthTop,support.columnWidth*.50f);
                // The pier tapers through the splash zone, then flares to a
                // chamfered capital under the bearing seat. Stay inside the
                // surveyed collision width at every height.
                const bool flared=height>2.65f && support.capHeight>0.f;
                const float crown=support.columnWidth*(flared?.50f:.43f);
                const auto c=point(next,capBottom,crown);
                const auto d=point(corner,capBottom,crown);
                const auto outward=(a+b)*.5f-position(foot.ground,plinthTop);
                const float left=circumference[corner]*radius,right=circumference[corner+1u]*radius;
                const auto n0=cornerNormal(corner),n1=cornerNormal(next);
                const float baseDamp=foot.inWater?.96f:.76f;
                auto& mesh=art.bucket[HighwayCast];
                V3 lowerLeft=a,lowerRight=b;
                float lower=0.f;
                const auto rise=[&](float upper,float width,float startDamp,float endDamp,float exposure) {
                    const auto topLeft=point(corner,plinthTop+upper,width);
                    const auto topRight=point(next,plinthTop+upper,width);
                    const auto tilt=[&](V3 normal,V3 delta) {
                        return rf::normalized(normal-up*(rf::dot(normal,delta)/(upper-lower)));
                    };
                    const auto l=tilt(n0,topLeft-lowerLeft),r=tilt(n1,topRight-lowerRight);
                    highwayConcreteQuad(mesh,{lowerLeft,lowerRight,topRight,topLeft},outward,
                        colored(concrete,exposure),{shaft(left,lower),shaft(right,lower),shaft(right,upper),shaft(left,upper)},
                        {startDamp,startDamp,endDamp,endDamp},{l,r,r,l});
                    lowerLeft=topLeft;
                    lowerRight=topRight;
                    lower=upper;
                };
                if (height>1.3f) {
                    rise(band,.486f*support.columnWidth,baseDamp,.25f,.76f);
                    rise(band+.10f,.458f*support.columnWidth,.15f,.03f,1.08f);
                }
                if (flared) {
                    const float stem=height-std::min(1.45f,height*.34f);
                    rise(stem,.421f*support.columnWidth,.06f,.23f,1.f);
                    rise(height-.25f,crown,.24f,.46f,.90f);
                    rise(height,crown,.53f,.78f,.79f);
                } else rise(height,crown,height>1.3f?.06f:baseDamp,.28f,.98f);
                if (support.capHeight==0.f) {
                    const auto top=position(foot.ground,capBottom);
                    const auto uv=[&](V3 p){ return shaft(rf::dot(p-top,station.right),rf::dot(p-top,forward)); };
                    mesh.triangle(top,c,d,concrete,{0,1,0},uv(top),uv(c),uv(d));
                }
            }
            art.obstacle(position(foot.ground,(capBottom+plinthTop)*.5f),
                {support.columnWidth,capBottom-plinthTop,support.columnWidth},yaw);
            // A vertical drain runs down the lee face from the headstock
            // to a cast socket at the base. Split clamps follow the pitch of
            // the shaft. Clearance is bounded by the existing plinth.
            if (height>3.1f && support.capHeight>0.f && !foot.inWater) {
                const auto base=position(foot.ground,plinthTop)+forward*(support.columnWidth*.50f+.089f);
                const auto riser=base+up*height;
                const float inset=std::max(0.f,rf::dot(riser-station.center,forward)-support.capDepth*.42f);
                const auto elbow=riser-forward*inset;
                const auto bend=riser-up*(inset+.19f);
                art.beam(PressedSteel,base,bend,.153f,.153f,connectionSteel);
                art.beam(PressedSteel,bend,elbow,.153f,.153f,connectionSteel);
                art.cube(PressedSteel,base+up*.22f,{.227f,.44f,.241f},colored(connectionSteel,.63f),yaw);
                for (float h=.91f;h<height-inset-.28f;h+=2.78f) {
                    const auto collar=base+up*h;
                    art.cube(PressedSteel,collar,{.199f,.087f,.199f},zinc,yaw);
                    art.cube(PressedSteel,collar-forward*.16f,{.101f,.116f,.31f},connectionSteel,yaw);
                }
            }
            if (foot.inWater && CityLayout::waterLevel+.20f<capBottom)
                art.cube(MarineSteel,position(foot.ground,CityLayout::waterLevel+.045f),
                    {support.columnWidth*1.03f,.32f,support.columnWidth*1.03f},colored(concrete,.74f),yaw);
        }
        art.flush(SceneryLayer::Infrastructure);
        flushBolts(art,bolts);
    }
}

void highwayBridgeGirders(Art& art,const Highway& highway,const HighwayBridgePlan& plan,Color concrete) {
    constexpr Color steel{.63f,.68f,.70f,1}, gusset{.78f,.81f,.82f,1};
    const auto underDeck=[](const HighwayBridgeSpan& span) { return span.trussHeight<=0.f && span.underDeckDepth>.15f; };
    for (std::size_t index=0;index<plan.spans.size();++index) {
        const auto& span=plan.spans[index];
        const auto& road=highway.sections()[span.section];
        const float length=span.end-span.start;
        MeshBuilder bolts;
        if (span.trussHeight>0.f) {
            const auto panels=std::max(3u,unsigned(std::ceil((span.trussEnd-span.trussStart)/7.f)));
            const float radius=road.mainline()?.38f:.29f;
            const bool crossBraced=span.trussHeight>=6.35f;
            std::vector<float> stations(panels+1u);
            std::vector<HighwayStation> frames(panels+1u);
            for (unsigned panel=0;panel<=panels;++panel) {
                stations[panel]=panel==panels?span.trussEnd:
                    rf::mix(span.trussStart,span.trussEnd,float(panel)/float(panels));
                frames[panel]=road.atRouteDistance(stations[panel]);
            }
            const auto frame=[&](float distance) {
                const auto at=road.atRouteDistance(distance);
                return BridgeFrame{at.right,rf::cross(at.right,up)};
            };
            const auto at=[&](unsigned panel,float side,float height) {
                const auto& station=frames[panel];
                return station.at(road.edge(station,side)-side*.34f)+up*height;
            };
            const auto chord=[&](float side,float height,float width) {
                const float half=width*.5f;
                const std::array profile{UV{-half,-half},UV{-half,half},UV{half,half},UV{half,-half}};
                bridgeSectionSweep(art.bucket[BridgeSteel],stations,profile,bridgeBoxCaps,{true,true},steel,
                    [&](float distance,UV p) {
                        const auto panel=std::size_t(std::ranges::lower_bound(stations,distance)-stations.begin());
                        return at(unsigned(panel),side,height)+frames[panel].right*p.u+up*p.v;
                    },frame);
            };
            for (float side:{-1.f,1.f}) {
                chord(side,.37f,radius*1.46f);
                chord(side,span.trussHeight,radius*1.32f);
            }
            for (unsigned panel=0;panel<=panels;++panel) {
                for (const float side:{-1.f,1.f}) {
                    const auto low=at(panel,side,.37f),high=at(panel,side,span.trussHeight);
                    art.beam(BridgeSteel,low,high,radius*.98f,radius*.98f,steel);
                    const auto& station=frames[panel];
                    const float yaw=std::atan2(-station.right.z,station.right.x);
                    art.cube(PressedSteel,low-up*.15f,{radius*1.6f,.22f,radius*1.72f},gusset,yaw);
                    art.cube(PressedSteel,high,{radius*1.38f,radius*1.18f,radius*1.38f},gusset,yaw);
                    const V3 outward=station.right*side;
                    const V3 tangent=rf::cross(station.right,up);
                    const auto lowPlate=low-up*.15f+outward*(radius*.80f-.001f);
                    const auto highPlate=high+outward*(radius*.69f-.001f);
                    for (float along:{-.44f,.44f}) for (float vertical:{-1.f,1.f}) {
                        boltHead(bolts,lowPlate+tangent*(radius*along)+up*(vertical*.057f),
                            up,outward,.048f,.025f);
                        boltHead(bolts,highPlate+tangent*(radius*along)+up*(vertical*radius*.32f),
                            up,outward,.048f,.025f);
                    }
                    if (panel==0) continue;
                    const auto before=at(panel-1u,side,.37f),topBefore=at(panel-1u,side,span.trussHeight);
                    const bool ascending=panel<=(panels+1u)/2u;
                    art.beam(BridgeSteel,ascending?before:topBefore,ascending?high:low,radius*.72f,radius*.72f,steel);
                    // Car contact follows the continuous lower chord, rather than a solid wall of invisible triangles.
                    const auto forward=rf::normalized(low-before);
                    art.obstacle((before+low)*.5f,{radius*1.46f,radius*1.46f,rf::flatDistance(low,before)},
                        std::atan2(forward.x,forward.z));
                }
                if (crossBraced) {
                    // Portal knees stiffen the lateral frame. The lower tip
                    // never enters the 4.9 m clearance envelope.
                    const float knee=std::min(1.91f,(span.trussHeight-Highway::streetClearance)*.68f);
                    for (float side:{-1.f,1.f}) {
                        const auto top=at(panel,side,span.trussHeight);
                        const auto beam=top-frames[panel].right*(side*knee*1.28f);
                        const auto post=top-up*knee;
                        art.beam(BridgeSteel,post,beam,.214f,.226f,colored(steel,1.23f));
                        art.beam(PressedSteel,post+up*.27f,post-up*.067f,radius*1.07f,radius*1.085f,gusset);
                        const auto inset=frames[panel].right*(-side*.34f);
                        art.beam(BridgeSteel,top+inset,top-up*.39f,.185f,.228f,steel);
                    }
                    art.beam(BridgeSteel,at(panel,-1.f,span.trussHeight),at(panel,1.f,span.trussHeight),radius,.38f,steel);
                    if (panel>0u) art.beam(BridgeSteel,at(panel-1u,panel%2u?-1.f:1.f,span.trussHeight),
                        at(panel,panel%2u?1.f:-1.f,span.trussHeight),radius*.66f,radius*.66f,steel);
                }
            }
        } else if (underDeck(span)) {
            const auto panels=std::max(2u,unsigned(std::ceil(length/5.5f)));
            const auto joinDepth=[&](std::size_t adjacent,bool start) {
                if (adjacent>=plan.spans.size()) return 0.f;
                const auto& neighbor=plan.spans[adjacent];
                const bool touches=start?neighbor.end==span.start:neighbor.start==span.end;
                if (!touches || neighbor.section!=span.section || !underDeck(neighbor)) return 0.f;
                return std::min(span.underDeckDepth,neighbor.underDeckDepth);
            };
            const float entry=joinDepth(index==0u?plan.spans.size():index-1u,true);
            const float exit=joinDepth(index+1u,false);
            const auto depthAt=[&](float station) {
                return bridgeUnderDeckDepth(span.start,span.end,station,entry,span.underDeckDepth,exit);
            };
            const float beamWidth=road.mainline()?1.07f:.68f;
            const auto drawBox=[&](const HighwayStation& a,const HighwayStation& b,float offset,float alongA,float alongB) {
                // Hand off a common profile at abutting spans. Open ends
                // taper into the slab underside without an overlapping cap.
                const auto points=[&](const HighwayStation& station,float depth) {
                    const V3 center=station.at(offset)-up*Highway::deckThickness;
                    const auto top=station.right*beamWidth*.64f;
                    const auto bottom=station.right*beamWidth*rf::mix(.64f,.25f,smooth(depth/.15f));
                    return std::array{center-top,center+top,center-bottom-up*depth,center+bottom-up*depth};
                };
                const float depthA=depthAt(alongA),depthB=depthAt(alongB);
                const auto [aTopL,aTopR,aBotL,aBotR]=points(a,depthA);
                const auto [bTopL,bTopR,bBotL,bBotR]=points(b,depthB);
                auto& mesh=art.bucket[HighwayCast];
                const float phase=random01(104729u*span.section+317u+uint32_t(1000.f+offset*20.f));
                const CastCoordinates girder(road.length(),phase,road.ring());
                const float width=beamWidth*.5f;
                // Unfold both return faces round the bottom flange.
                const auto lt=girder(alongA,depthA),rt=girder(alongB,depthB);
                const auto lb=girder(alongA,0),rb=girder(alongB,0);
                const auto le=girder(alongA,-width),re=girder(alongB,-width);
                // A darkened toe and a projecting heel break up the long
                // soffit. Fade the flange back into the tapered span ends.
                const auto edge=[&](V3 web,V3 top,V3 axis,float depth,float side) {
                    return rf::mix(web,top,std::min(.28f,.12f/std::max(.01f,depth)))+
                        axis*(side*std::min(.096f,depth*.23f));
                };
                const auto al=edge(aBotL,aTopL,a.right,depthA,-1.f);
                const auto ar=edge(aBotR,aTopR,a.right,depthA,1.f);
                const auto bl=edge(bBotL,bTopL,b.right,depthB,-1.f);
                const auto br=edge(bBotR,bTopR,b.right,depthB,1.f);
                const float ha=std::min(.12f,.28f*depthA),hb=std::min(.12f,.28f*depthB);
                const auto toeA=girder(alongA,ha),toeB=girder(alongB,hb);
                const auto heelA=girder(alongA,-width-ha),heelB=girder(alongB,-width-hb);
                highwayConcreteQuad(mesh,{aTopL,bTopL,bl,al},rf::normalized((a.right+b.right)*-.80f-up*.30f),
                    concrete,{lt,rt,toeB,toeA},{.11f,.11f,.54f,.54f});
                highwayConcreteQuad(mesh,{ar,br,bTopR,aTopR},rf::normalized((a.right+b.right)*.80f-up*.30f),
                    concrete,{heelA,heelB,girder(alongB,-width-depthB),girder(alongA,-width-depthA)},
                    {.54f,.54f,.11f,.11f});
                const auto rib=colored(concrete,.67f);
                highwayConcreteQuad(mesh,{aBotL,bBotL,bl,al},a.right*-1.f,rib,
                    {lb,rb,toeB,toeA},{.30f,.30f,.13f,.13f});
                highwayConcreteQuad(mesh,{aBotR,bBotR,br,ar},a.right,rib,
                    {le,re,heelB,heelA},{.30f,.30f,.13f,.13f});
                highwayConcreteQuad(mesh,{aBotL,bBotL,bBotR,aBotR},up*-1.f,colored(concrete,.85f),
                    {lb,rb,re,le},{.42f,.42f,.42f,.42f});
            };
            for (unsigned panel=1;panel<=panels;++panel) {
                const float alongA=panel==1u?span.start:rf::mix(span.start,span.end,float(panel-1u)/float(panels));
                const float alongB=panel==panels?span.end:rf::mix(span.start,span.end,float(panel)/float(panels));
                const auto a=road.atRouteDistance(alongA);
                const auto b=road.atRouteDistance(alongB);
                // Fit diaphragms between the longitudinal webs. Stay inside
                // the surveyed depth envelope, including tapered span ends.
                if (panel<panels && (panel%3u==0u || panel==(panels+1u)/2u)) {
                    const float depth=std::min({depthAt(alongB-.23f),depthAt(alongB),depthAt(alongB+.23f)});
                    if (depth>.56f) {
                        const float outer=road.halfWidth*(road.mainline()?.62f:.44f);
                        const float inner=road.halfWidth*.245f;
                        const auto diaphragm=[&](float start,float end) {
                            if (end-start<beamWidth*1.14f) return;
                            const float left=start+beamWidth*.37f,right=end-beamWidth*.37f;
                            const auto joint=[&](float offset,float fraction) {
                                return b.at(offset)-up*(Highway::deckThickness+depth*fraction);
                            };
                            art.beam(CoatedGirder,joint(left,.44f),joint(right,.44f),.21f,.31f,connectionSteel);
                            art.beam(PressedSteel,joint(left,.74f),joint(right,.74f),.31f,.085f,zinc);
                            for (float endPoint:{left,right})
                                art.beam(PressedSteel,joint(endPoint,.20f),joint(endPoint,.79f),.16f,.32f,zinc);
                        };
                        if (road.mainline()) {
                            diaphragm(-outer,-inner);
                            diaphragm(-inner,inner);
                            diaphragm(inner,outer);
                        } else diaphragm(-outer,outer);
                    }
                }
                for (float side:{-1.f,1.f}) {
                    drawBox(a,b,side*road.halfWidth*(road.mainline()?.62f:.44f),alongA,alongB);
                    if (road.mainline()) drawBox(a,b,side*road.halfWidth*.245f,alongA,alongB);
                }
            }
        }
        art.flush(SceneryLayer::Infrastructure);
        flushBolts(art,bolts);
    }
}

} // namespace relay::scenery
