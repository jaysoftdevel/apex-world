#include "roads.hpp"
#include "road_surface.hpp"
#include "signs.hpp"

namespace relay::scenery {

void junctionMesh(Art& art,const CityLayout& city,unsigned index) {
    const bool foundry=index==foundryWestJunction;
    const auto& node=city.junctions()[index];
    const auto& streets=city.streets();
    const float r=node.radius;
    if (node.motorwayFork) {
        airportForkMarkings(art,city,index);
        art.flush();
        return;
    }
    if (node.streets.size()<3) {
        if (node.streets.size()==2u) throughJunctionMarkings(art,city,index);
        art.flush();
        return;
    }
    for (unsigned arm=0;arm<node.streets.size();++arm) {
        const unsigned id=node.streets[arm];
        const auto& road=streets[id];
        const bool fromStart=road.junctions[0]==index;
        if (road.length<r+city.junctions()[road.junctions[fromStart?1u:0u]].radius+4.f) continue;
        const auto& marks=approachMarkings(city,id,fromStart);
        const bool zebra=marks.crossing>0.f;
        const auto station=[&](float distance) { return fromStart?distance:road.length-distance; };
        const float facing=fromStart?-1.f:1.f;
        const float junctionMouth=zebra?marks.crossing:r+1.04f;
        const V3 forward=road.heading(station(junctionMouth),fromStart);
        const V3 side=rf::normalized(rf::cross({0,1,0},forward));
        const float width=road.halfWidth;
        const float yaw=std::atan2(forward.x,forward.z);
        const auto relative=[&](float along,float across,float lift) {
            V3 q=road.at(station(along),facing*across);
            q.y=art.pavingGrid.elevation(city,q)+lift;
            return q;
        };
        // Keep service hardware beyond the crossing and in the furnishing strip.
        const float cabinetStation=junctionMouth+8.8f;
        const float cabinetOffset=-width-1.42f;
        if (arm==0 && index%3u!=1u && cabinetStation+4.f<road.length*.5f && !road.rampDirection &&
            road.vergeWidth(station(cabinetStation),facing*cabinetOffset)>2.35f) {
            const auto foot=relative(cabinetStation,cabinetOffset,0.f);
            const auto cabinetColor=colored(Color{.56f,.64f,.60f,1},.85f+.25f*random01(92111u+index*647u));
            art.repeatedBevel(Cement,foot+V3{0,.102f,0},{.81f,.19f,.44f},{.70f,.69f,.64f,1},yaw,SceneryLayer::CloseDetail);
            art.repeatedBevel(PaintedCladding,foot+V3{0,.61f,0},{.71f,1.05f,.35f},cabinetColor,yaw,SceneryLayer::CloseDetail);
            art.repeatedBevel(AnodizedTrim,foot+forward*.186f+V3{0,.75f,0},{.21f,.071f,.021f},
                {.62f,.60f,.52f,1},yaw,SceneryLayer::CloseDetail);
        }
        const unsigned lanes=road.lanesPerDirection();
        const float laneWidth=road.laneWidth();
        const auto vertex=[&](float along,float across,Color color) {
            const float offset=std::abs(across);
            const float nominalLane=road.rampDirection?across:offset-laneWidth*.5f;
            const float crossingLane=1.f-smooth((offset-(road.rampDirection?.5f:float(lanes))*laneWidth)/.95f);
            return roadPaintVertex(relative(along,across,paintLift),{0,1,0},color,
                .24f+.60f*asphaltTireWear(nominalLane,laneWidth)*crossingLane);
        };
        const auto paint=[&](float d,float depth,float s,float w) {
            const float wear=foundry?.66f+.24f*random01(44021u+arm*719u+unsigned((s+20.f)*37.f)):1.f;
            const Color paintShade=colored({.82f,.845f,.80f,1},wear);
            const int sections=std::max(1,int(std::ceil(w/1.12f)));
            for (int i=0;i<sections;++i) {
                const float left=s+w*float(i)/sections,right=s+w*float(i+1)/sections;
                art.bucket[RoadPaint].smoothQuad(vertex(d,left,paintShade),vertex(d+depth,left,paintShade),
                    vertex(d+depth,right,paintShade),vertex(d,right,paintShade));
            }
        };
        if (zebra) {
            const int stripes=std::max(1,int(std::floor((2.f*width-1.08f)/1.14f)));
            for (int i=0;i<stripes;++i) {
                const float center=(float(i)-float(stripes-1)*.5f)*1.14f;
                paint(marks.crossing,marks.depth,center-.29f,.58f);
            }
            for (float sign:{-1.f,1.f}) {
                const float inset=sign*(width+.39f),border=sign*(width+.99f);
                const float close=marks.crossing+.20f,far=marks.crossing+marks.depth-.16f;
                art.bucket[id%3u==1u?RibbedTactile:TactilePaving].smoothQuad(
                    surfaceVertex(relative(close,inset,paintLift),{}),surfaceVertex(relative(far,inset,paintLift),{}),
                    surfaceVertex(relative(far,border,paintLift),{}),surfaceVertex(relative(close,border,paintLift),{}));
            }
        }
        if (marks.stop>0.f) {
            const float span=float(lanes)*road.laneWidth();
            paint(marks.stop,.29f,road.rampDirection?-.5f*span+.10f:.31f,
                span-(road.rampDirection?.20f:.40f));
        }
        const float tip=marks.stop+4.2f;
        if (lanes>1 && marks.stop>0.f && tip+2.75f<road.length*.5f) {
            for (unsigned lane=0;lane<lanes;++lane) {
                const float lateral=road.laneCenter(true,lane);
                if (!markingAreaFits(city,id,station(tip),station(tip+2.64f),facing*(lateral-.36f),facing*(lateral+.36f)))
                    continue;
                paint(tip+.88f,1.76f,lateral-.086f,.172f);
                const auto middle=vertex(tip,lateral,whitePaint);
                art.bucket[RoadPaint].smoothQuad(middle,vertex(tip+.88f,lateral-.36f,whitePaint),
                    vertex(tip+.88f,lateral+.36f,whitePaint),middle);
            }
        }
        if (!marks.signalled) continue;
        const V3 base=relative(marks.signalStation,marks.signalOffset,0.f);
        const auto mast=base+V3{0,marks.signalHeight,0};
        const auto head=mast-side*marks.signalArm-V3{0,.33f,0};
        art.flush();
        const float height=mast.y-base.y+.15f;
        const unsigned appearance=art.roadsideProp(base+V3{0,height*.5f,0},{.22f,height,.22f},yaw,
            RoadsideKind::TrafficLight);
        const auto first=art.art.batches.size();
        art.repeatedBevel(Cement,base+V3{0,.14f,0},{.46f,.29f,.45f},{.72f,.74f,.67f,1},yaw);
        art.beam(WeatheredMetal,base,mast,.13f,.13f,{.61f,.66f,.64f,1});
        if (marks.signalArm>0.f) art.beam(WeatheredMetal,mast,head+V3{0,.33f,0},.101f,.118f);
        art.repeatedBevel(Charcoal,head,{.402f,.91f,.236f},{.70f,.73f,.65f,1},yaw);
        for (float y:{-.29f,0.f,.29f})
            art.repeatedBevel(Charcoal,head+forward*.158f+V3{0,y+.12f,0},{.31f,.068f,.242f},{.60f,.62f,.55f,1},yaw);
        art.art.signalHeads.push_back({head+forward*.147f,yaw,index,marks.alternate,appearance,marks.overnightFlash});
        if (arm==0 || (node.streets.size()>=5 && arm==2)) {
            auto name=std::string(road.name);
            for (auto& ch:name) ch=char(std::toupper(static_cast<unsigned char>(ch)));
            const auto board=base+V3{0,std::min(3.76f,marks.signalHeight-1.10f),0};
            art.rounded(Charcoal,board,{float(name.size())*.12f+.33f,.349f,.081f},{.38f,.61f,.43f,1},yaw);
            lettering(art,White,name,board+forward*.051f,side,{0,1,0},.0161f,{.87f,.91f,.85f,1});
        }
        for (auto i=first;i<art.art.batches.size();++i) art.art.batches[i].roadsideSign=appearance;
        art.flushRoadside(appearance);
    }
    art.flush();
}

} // namespace relay::scenery
