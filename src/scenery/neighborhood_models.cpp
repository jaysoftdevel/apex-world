#include "neighborhood_models.hpp"

namespace relay::scenery {

void buildRearWing(Art& a,float w,float d,const BuildingDesign& design,unsigned seed,bool detailed) {
    const float h=BuildingDesign::base+design.floorHeight*rf::mix(.71f,.91f,random01(seed+4723u));
    const bool workshop=design.kind==BuildingKind::Workshop;
    const auto siding=workshop?CorrugatedMetal:detailed?
        std::array{Siding,BattenCladding,PaintedCladding}[seed/197u%3u]:PaintedCladding;
    a.cube(siding,{0,(h-design.foundation)*.5f,0},{w,h+design.foundation,d},colored(design.color,.88f));
    a.obstacle({0,(h-design.foundation)*.5f,0},{w,h+design.foundation,d});
    const RoofPlan roof{workshop?RoofForm::Gable:RoofForm::Shed,false,w*.23f,
        (random01(seed+4311u)-.5f)*.51f};
    buildSlopedRoof(a,w,d,h,siding,design.color,seed,roof,detailed);
    for (float side:{-1.f,1.f}) {
        const float y=h*.53f,z=(random01(seed+unsigned(side>0.f)*12401u)-.5f)*d*.25f;
        const V3 opening{side*(w*.5f+.022f),y,z};
        if (detailed) {
            const auto frame=workshop?Galvanized:AnodizedTrim;
            a.cube(frame,opening,{.052f,h*.43f,d*.62f},{.70f,.76f,.72f,1});
            a.cube(Glass,opening+V3{side*.032f,0,0},{.013f,h*.34f,d*.54f},{.59f,.79f,.84f,1});
        } else {
            const V3 up{0,h*.17f,0},across{0,0,d*.27f};
            a.bucket[Glass].quad(opening-across-up,opening+across-up,opening+across+up,opening-across+up,
                {.62f,.80f,.86f,1},{side,0,0});
        }
    }
}

Finish neighborhoodFacade(BuildingKind kind,unsigned seed) {
    const auto family=kind==BuildingKind::House?FacadeGroup::Residential:
        kind==BuildingKind::Workshop?FacadeGroup::Industrial:
        kind==BuildingKind::Office || kind==BuildingKind::Tower?FacadeGroup::Office:FacadeGroup::Masonry;
    return facadeVariant(family,seed+2317u);
}

void neighborhoodBuilding(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed,bool compact,Finish atlas) {
    const auto kind=design.kind;
    const bool home=kind==BuildingKind::House;
    const bool industrial=kind==BuildingKind::Workshop;
    const bool glazed=kind==BuildingKind::Office || kind==BuildingKind::Tower;
    const auto wall=home?PaintedCladding:industrial?CorrugatedMetal:glazed?BoardConcrete:RedBrick;
    const auto trim=home?PaintedCladding:AnodizedTrim;
    const auto entryFinish=glazed || kind==BuildingKind::Shop?Glass:industrial?CorrugatedMetal:Timber;
    constexpr float base=BuildingDesign::base;
    const float height=design.height();
    const auto coat=design.color;
    a.cube(compact?Roof:FoundryStone,{0,(base-design.foundation)*.5f,0},
        {width+.08f,base+design.foundation,depth+.08f},colored(coat,.75f));
    a.obstacle({0,(height-design.foundation)*.5f,0},{width,height+design.foundation,depth});
    for (unsigned side=0;side<4u;++side) {
        const float sign=side%2u==0u?1.f:-1.f;
        const V3 normal=side<2u?V3{0,0,sign}:V3{sign,0,0};
        const auto across=rf::cross(V3{0,1,0},normal);
        const float span=side<2u?width:depth;
        const float bays=neighborhoodWindowBays(span,kind);
        const auto face=normal*((side<2u?depth:width)*.5f);
        const auto tint=colored(coat,.91f+.14f*random01(seed+side*7919u));
        const float opening=side==0u && !compact?
            (industrial?std::min(width*.48f,4.2f):kind==BuildingKind::Shop?2.45f:1.55f):0.f;
        const float entryHeight=base+std::min(design.floorHeight*.86f,industrial?3.5f:2.55f);
        const float entryX=(seed%2u==0u?.18f:-.18f)*span;
        const auto at=[&](float x,float y,float inset=0.f) { return face+across*x+V3{0,y,0}+normal*inset; };
        const FacadeUV uv(atlas,seed+side*7u,seed/19u+side*3u);
        const auto cladding=[&](float left,float right,float bottom,float top) {
            const auto corner=[&](float x,float y) -> gfx::Vertex {
                const float acrossWall=x/span+.5f;
                const Color finish=compact?tint:facadeExposure(tint,seed+side*7933u,acrossWall,
                    (y-base)/(height-base),glazed);
                return {at(x,y),normal,finish,uv.u(acrossWall*bays),uv.v((y-base)/design.floorHeight)};
            };
            const auto p=corner(left,bottom),q=corner(right,bottom),r=corner(right,top),s=corner(left,top);
            a.bucket[atlas].smoothQuad(p,q,r,s);
            if (top-bottom>=5.2f && right-left>=5.7f)
                a.art.opaqueFacades.push_back({p.p,q.p-p.p,s.p-p.p,normal});
        };
        if (opening==0.f) {
            cladding(-span*.5f,span*.5f,base,height);
            continue;
        }
        const float left=entryX-opening*.5f,right=entryX+opening*.5f;
        cladding(-span*.5f,left,base,height);
        cladding(right,span*.5f,base,height);
        cladding(left,right,entryHeight,height);
        a.bucket[entryFinish].quad(at(left,base,-.12f),at(right,base,-.12f),at(right,entryHeight,-.12f),
            at(left,entryHeight,-.12f),colored(coat,.71f),normal);
        for (const float x:{left,right}) {
            a.beam(trim,at(x,base,-.08f),at(x,entryHeight+.06f,-.08f),.13f,.24f,colored(coat,.89f));
            a.bucket[wall].quad(at(x,base),at(x,base,-.12f),at(x,entryHeight,-.12f),at(x,entryHeight),
                colored(coat,.86f),across*(x==left?1.f:-1.f));
        }
        a.cube(FoundryStone,at(entryX,base*.42f,.27f),{opening+.33f,base*.86f,.69f},colored(coat,.74f));
        a.cube(trim,at(entryX,entryHeight+.15f,.23f),{opening+.31f,.16f,.60f},colored(coat,.97f));
        if (kind==BuildingKind::Shop || glazed)
            a.cube(InteriorWarm,at(entryX,entryHeight-.13f,-.105f),{opening*.62f,.054f,.022f});
    }
    if (slopedRoof(design.roof)) {
        buildSlopedRoof(a,width,depth,height,wall,coat,seed,design.roof,false);
    } else {
        a.cube(Roof,{0,height+.05f,0},{width+.24f,.18f,depth+.24f},colored(coat,.86f));
        if (design.roof.form==RoofForm::Terrace || glazed) {
            const float capWidth=width*rf::mix(.48f,.70f,random01(seed+6683u)),capDepth=depth*.51f;
            const float raised=design.floorHeight*.69f;
            const V3 cap{(width-capWidth)*design.roof.offset,height+raised*.5f,-(depth-capDepth)*.29f};
            a.cube(compact?Roof:wall,cap,{capWidth,raised,capDepth},colored(coat,.87f));
            a.cube(Roof,cap+V3{0,raised*.5f,0},{capWidth+.18f,.18f,capDepth+.18f});
            a.obstacle(cap,{capWidth,raised,capDepth});
        }
    }
}

} // namespace relay::scenery
