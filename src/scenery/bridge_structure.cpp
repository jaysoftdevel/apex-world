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
    auto& batch=art.bucket[BoardConcrete];
    const auto first=batch.vertices.size();
    batch.box(unit,center,size,cement,yaw);
    const V3 right{std::cos(yaw),0.f,-std::sin(yaw)},front{std::sin(yaw),0.f,std::cos(yaw)};
    const float textureUnit=1.f/art.finish[BoardConcrete].textureScale;
    const float phase=concreteWeatherField(center,.08f,2117u);
    for (auto& vertex:std::span(batch.vertices).subspan(first)) {
        const auto d=vertex.p-center;
        const float localX=rf::dot(d,right),localZ=rf::dot(d,front);
        const float across=std::abs(rf::dot(vertex.n,right)),along=std::abs(rf::dot(vertex.n,front));
        const bool horizontal=std::abs(vertex.n.y)>std::max(across,along);
        vertex.u=textureUnit*(phase+(across>along?localZ:localX)/4.3f);
        vertex.v=textureUnit*(phase*.57f+(horizontal?localZ/3.2f:d.y/1.7f));
        vertex.c=highwayConcreteColor(vertex.p,cement,horizontal?.11f:.32f);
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

void highwaySupports(Art& art,const Highway& highway,const HighwayBridgePlan& plan,Color concrete) {
    constexpr std::array corners{
        std::array{-1.f,-.78f},std::array{-.78f,-1.f},std::array{.78f,-1.f},std::array{1.f,-.78f},
        std::array{1.f,.78f},std::array{.78f,1.f},std::array{-.78f,1.f},std::array{-1.f,.78f}
    };
    const float textureUnit=1.f/art.finish[BoardConcrete].textureScale;
    std::array<float,corners.size()+1u> circumference{};
    for (unsigned i=0;i<corners.size();++i) {
        const auto& a=corners[i];
        const auto& b=corners[(i+1u)%corners.size()];
        circumference[i+1u]=circumference[i]+std::hypot(b[0]-a[0],b[1]-a[1]);
    }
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
        }
        for (unsigned index=0;index<support.footCount;++index) {
            const auto& foot=support.feet[index];
            if (support.capHeight==0.f) bearing(foot.ground,support.columnWidth*.70f);
            const float plinthTop=foot.ground.y+.36f;
            const float footing=support.columnWidth+2.f*HighwaySupport::footingOverhang;
            const float plinthDepth=foot.foundationDepth+.36f;
            const auto plinthCenter=position(foot.ground,plinthTop-plinthDepth*.5f);
            const V3 plinthSize{footing,plinthDepth,footing};
            concreteBlock(art,art.box,plinthCenter,plinthSize,colored(concrete,.78f),yaw);
            art.obstacle(plinthCenter,plinthSize,yaw);
            const auto point=[&](unsigned corner,float y,float halfWidth) {
                const auto& [x,z]=corners[corner];
                return position(foot.ground,y)+(station.right*x+forward*z)*halfWidth;
            };
            const float cycles=std::max(1.f,std::round(circumference.back()*support.columnWidth*.5f/3.4f));
            const float phase=concreteWeatherField(foot.ground,.114f,7457u);
            const float bottom=textureUnit*phase*.46f;
            const float top=bottom+textureUnit*(capBottom-plinthTop)/1.9f;
            const auto uAt=[&](unsigned corner) {
                return textureUnit*(phase+cycles*circumference[corner]/circumference.back());
            };
            for (unsigned corner=0;corner<corners.size();++corner) {
                const unsigned next=(corner+1u)%corners.size();
                const auto a=point(corner,plinthTop,support.columnWidth*.50f);
                const auto b=point(next,plinthTop,support.columnWidth*.50f);
                const auto c=point(next,capBottom,support.columnWidth*.43f);
                const auto d=point(corner,capBottom,support.columnWidth*.43f);
                const auto outward=(a+b)*.5f-position(foot.ground,plinthTop);
                const float u=uAt(corner),v=uAt(corner+1u);
                const float baseDamp=foot.inWater?.86f:.54f;
                highwayConcreteQuad(art.bucket[BoardConcrete],{a,b,c,d},outward,concrete,
                    {{{u,bottom},{v,bottom},{v,top},{u,top}}},{baseDamp,baseDamp,.06f,.06f});
                if (support.capHeight==0.f)
                    art.bucket[BoardConcrete].triangle(position(foot.ground,capBottom),c,d,concrete,{0,1,0});
            }
            art.obstacle(position(foot.ground,(capBottom+plinthTop)*.5f),
                {support.columnWidth,capBottom-plinthTop,support.columnWidth},yaw);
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
    const float textureUnit=1.f/art.finish[BoardConcrete].textureScale;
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
                auto& mesh=art.bucket[BoardConcrete];
                const float phase=offset*.081f+random01(104729u*span.section+317u);
                const float u=textureUnit*highwayConcreteU(alongA,road.length(),phase,road.ring());
                const float v=textureUnit*highwayConcreteU(alongB,road.length(),phase,road.ring());
                const float fromDepth=depthA*textureUnit/1.7f,toDepth=depthB*textureUnit/1.7f;
                const float width=beamWidth*.5f*textureUnit/1.7f;
                highwayConcreteQuad(mesh,{aTopL,bTopL,bBotL,aBotL},rf::normalized((a.right+b.right)*-.80f-up*.30f),
                    concrete,{{{u,0},{v,0},{v,-toDepth},{u,-fromDepth}}},{.11f,.11f,.54f,.54f});
                highwayConcreteQuad(mesh,{aBotR,bBotR,bTopR,aTopR},rf::normalized((a.right+b.right)*.80f-up*.30f),
                    concrete,{{{u,-fromDepth-width},{v,-toDepth-width},{v,-width},{u,-width}}},{.54f,.54f,.11f,.11f});
                highwayConcreteQuad(mesh,{aBotL,bBotL,bBotR,aBotR},up*-1.f,colored(concrete,.85f),
                    {{{u,-fromDepth},{v,-toDepth},{v,-toDepth-width},{u,-fromDepth-width}}},{.42f,.42f,.42f,.42f});
            };
            for (unsigned panel=1;panel<=panels;++panel) {
                const float alongA=panel==1u?span.start:rf::mix(span.start,span.end,float(panel-1u)/float(panels));
                const float alongB=panel==panels?span.end:rf::mix(span.start,span.end,float(panel)/float(panels));
                const auto a=road.atRouteDistance(alongA);
                const auto b=road.atRouteDistance(alongB);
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
