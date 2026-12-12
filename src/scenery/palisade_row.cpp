#include "palisade_row.hpp"

#include "architecture.hpp"

#include <algorithm>
#include <string>

namespace relay::scenery {
namespace {

constexpr Color iron{.32f,.33f,.34f,1}, boltedIron{.48f,.39f,.35f,1};
constexpr Color mortar{.75f,.67f,.55f,1}, soot{.51f,.44f,.38f,1};

float shopEntry(float width,unsigned seed) {
    return width*(seed%2u?-.31f:.31f);
}

void fireEscape(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed) {
    const auto grid=facadeGrid(width,design.kind,seed);
    const int bay=grid.door==0?grid.count-1:0;
    float center=grid.bay(bay).center();
    const float sign=center<0.f?1.f:-1.f;
    const float span=std::min(width*.26f,2.38f);
    center=std::clamp(center,-width*.50f+span*.85f,width*.50f-span*.85f);
    const float front=depth*.5f;
    const auto at=[&](float x,float y,float z) { return V3{center+sign*x,y,front+z}; };
    const auto rail=[&](V3 p,V3 q) { a.beam(CastIron,p,q,.057f,.055f,iron); };
    const float height=design.floorHeight;
    for (int level=1;level<design.floors;++level) {
        const float y=BuildingDesign::base+height*float(level)+.15f;
        const float outer=1.28f,inside=.18f,edge=span*.5f;
        for (const float x:{-edge,edge}) {
            a.beam(CastIron,at(x,y-.51f,.035f),at(x,y-.09f,outer),.071f,.073f,boltedIron);
            rail(at(x,y,.10f),at(x,y,outer));
            rail(at(x,y,outer),at(x,y+.91f,outer));
            rail(at(x,y+.91f,.08f),at(x,y+.91f,outer));
        }
        for (int bar=-4;bar<=4;++bar) {
            const float x=span*float(bar)/9.f;
            rail(at(x,y,inside),at(x,y,outer));
            rail(at(x,y,outer),at(x,y+.91f,outer));
        }
        rail(at(-edge,y,outer),at(edge,y,outer));
        rail(at(-edge,y+.91f,outer),at(edge,y+.91f,outer));

        const float ladder=span*.34f, drop=level==1?std::min(height-1.6f,1.56f):height;
        for (const float x:{ladder-.238f,ladder+.238f})
            rail(at(x,y-drop,outer+.080f),at(x,y+.21f,outer+.080f));
        const int steps=std::max(3,int(std::ceil(drop/.30f)));
        for (int step=0;step<steps;++step) {
            const float rung=y-drop*float(step)/float(steps);
            rail(at(ladder-.238f,rung,outer+.080f),at(ladder+.238f,rung,outer+.080f));
        }
    }
}

void shopfront(Art& a,float width,float front,unsigned seed) {
    constexpr std::array names{"CORNER GROCERY","TRAMWAY LAUNDRY","WESTBANK DELI",
        "CLOCKMAKERS REPAIR","PALISADE BARBERS","ROW HARDWARE","NORTHSIDE BAKERY","ROW PRODUCE"};
    constexpr std::array paints{Color{.55f,.29f,.22f,1},Color{.23f,.40f,.38f,1},
        Color{.37f,.37f,.55f,1},Color{.72f,.62f,.35f,1}};
    const auto paint=paints[seed/17u%paints.size()];
    const float x=shopEntry(width,seed),direction=x>0.f?-1.f:1.f;
    const float glass=x+direction*width*.358f,span=width*.51f;
    const auto plaque=std::string_view(names[seed/127u%names.size()]);
    a.cube(Timber,{x,1.30f,front+.075f},{1.25f,2.62f,.19f},paint);
    a.cube(DisplayGlass,{x,1.53f,front+.205f},{.88f,1.57f,.055f},{.71f,.81f,.82f,1});
    a.cube(Steel,{x+direction*.39f,1.04f,front+.237f},{.06f,.19f,.048f});
    a.cube(FoundryStone,{x,.16f,front+.22f},{1.46f,.34f,.48f},mortar);
    a.cube(Timber,{glass,1.52f,front+.12f},{span,2.13f,.25f},paint);
    const bool shuttered=seed%5u==0u;
    if (shuttered) {
        a.cube(CorrugatedMetal,{glass,1.50f,front+.291f},{span-.22f,1.99f,.105f},soot);
        for (int blade=1;blade<9;++blade)
            a.cube(WeatheredMetal,{glass,.48f+.215f*float(blade),front+.350f},{span-.22f,.036f,.039f},mortar);
    } else {
        a.cube(Charcoal,{glass,1.55f,front+.266f},{span-.15f,1.95f,.046f},{.32f,.36f,.36f,1});
        a.bucket[DisplayGlass].quad({glass-span*.465f,.61f,front+.307f},{glass+span*.465f,.61f,front+.307f},
            {glass+span*.465f,2.50f,front+.307f},{glass-span*.465f,2.50f,front+.307f},
            {.68f,.74f,.79f,1},{0,0,1});
        a.cube(WeatheredMetal,{glass,1.57f,front+.327f},{.055f,1.91f,.063f},paint);
        a.cube(WeatheredMetal,{glass,2.24f,front+.327f},{span-.15f,.055f,.063f},paint);
        a.cube(Steel,{glass,1.00f,front+.337f},{span*.93f,.032f,.037f},mortar);
    }
    const float signCenter=(x+glass)*.50f;
    const float signWidth=std::abs(x-glass)+span*.5f+.63f;
    a.cube(Timber,{signCenter,3.44f,front+.260f},{signWidth,.52f,.235f},paint);
    lettering(a,SignWhite,plaque,{signCenter,3.44f,front+.392f},{1,0,0},{0,1,0},
        std::min(.048f,(signWidth-.44f)/(6.f*float(plaque.size()))),mortar);

    const int stripes=std::clamp(int(std::round(signWidth/.64f)),7,13);
    const float stripe=signWidth/float(stripes);
    for (int i=0;i<stripes;++i) {
        const float left=signCenter-signWidth*.50f+stripe*float(i),right=left+stripe;
        const auto color=i%2==0?paint:colored(mortar,.91f);
        auto& surface=a.bucket[PaintedCladding];
        surface.quad({left,2.66f,front+1.24f},{right,2.66f,front+1.24f},
            {right,3.15f,front+.18f},{left,3.15f,front+.18f},color,{0,1,.46f});
        surface.quad({left,2.49f,front+1.24f},{right,2.49f,front+1.24f},
            {right,2.66f,front+1.24f},{left,2.66f,front+1.24f},color,{0,0,1});
    }
    for (const float side:{-.48f,.48f})
        a.beam(WeatheredMetal,{signCenter+side*signWidth,2.47f,front+.17f},
            {signCenter+side*signWidth,2.65f,front+1.17f},.074f,.067f,iron);
}

void stoop(Art& a,float door,float front) {
    for (int step=0;step<3;++step) {
        const float depth=1.24f-.31f*float(step),height=.113f*float(step+1);
        a.cube(RusticatedStone,{door,height*.5f,front+depth*.5f},{1.68f,height,depth},mortar);
    }
    for (float side:{-.80f,.80f}) {
        const float x=door+side;
        const V3 lower{x,.88f,front+1.14f},upper{x,1.14f,front+.16f};
        a.beam(CastIron,lower,upper,.059f,.064f,iron);
        a.beam(CastIron,{x,.08f,front+1.14f},lower,.053f,.057f,iron);
        a.beam(CastIron,{x,.29f,front+.16f},upper,.053f,.057f,iron);
    }
}

} // namespace

float PalisadeLot::doorOffset(float frontageWidth) const {
    if (design.kind==BuildingKind::Shop) return shopEntry(frontageWidth,seed);
    const auto bays=facadeGrid(frontageWidth,design.kind,seed);
    return bays.bay(bays.door).center();
}

PalisadeLot palisadeLot(unsigned seed,bool shops,unsigned slot) {
    const auto kind=shops && slot%4u==1u?BuildingKind::Shop:
        slot%3u==0u?BuildingKind::Apartments:BuildingKind::Rowhouse;
    // Choose a masonry variant before calculating the position of its front door.
    for (unsigned attempt=0;attempt<24u && modernFacade(kind,seed);++attempt) seed+=6781u;
    constexpr std::array coats{Color{.77f,.64f,.54f,1},Color{.66f,.50f,.43f,1},
        Color{.83f,.72f,.60f,1},Color{.58f,.52f,.46f,1},Color{.73f,.56f,.47f,1}};
    const auto color=coats[seed/29u%coats.size()];
    const bool row=kind==BuildingKind::Rowhouse,shop=kind==BuildingKind::Shop;
    const int floors=(row?3:shop?3:5)+int(seed%2u==0u);
    const float width=(row?8.6f:shop?11.2f:13.6f)+random01(seed+7163u)*2.1f;
    const float depth=(row?10.6f:shop?12.4f:14.f)+random01(seed+5313u)*2.4f;
    const float setback=rf::mix(2.40f,3.25f,random01(seed+4231u));
    const RoofPlan roof{RoofForm::Flat,false,0.f,.2f*(random01(seed+73u)-.5f)};
    return {{kind,color,floors,shop?3.73f:3.26f,1.f,TowerStyle::Standard,roof},width,depth,setback,seed};
}

void palisadeFront(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed,bool districtSign) {
    const float front=depth*.5f,height=design.height();
    const auto kind=design.kind;
    if (kind==BuildingKind::Shop) shopfront(a,width,front,seed);
    else {
        const auto bays=facadeGrid(width,kind,seed);
        const float door=bays.bay(bays.door).center();
        stoop(a,door,front);
        a.cube(WeatheredMetal,{door+.79f,1.27f,front+.135f},{.22f,.33f,.19f},soot);
        const auto number=std::to_string(10u+seed/89u%180u);
        lettering(a,SignWhite,number,{door+.79f,1.35f,front+.234f},{1,0,0},{0,1,0},.011f,mortar);
    }
    a.cube(SootBrick,{0,height-.13f,front+.14f},{width,.48f,.43f},design.color);
    a.cube(RusticatedStone,{0,height+.13f,front+.18f},{width+.08f,.12f,.58f},mortar);
    for (int block=0, count=int(std::ceil(width/.96f));block<count;++block) {
        const float x=width*((float(block)+.50f)/float(count)-.5f);
        a.cube(Brick,{x,height-.45f,front+.095f},{.23f,.22f,.25f},design.color);
    }
    if (districtSign) {
        const float y=BuildingDesign::base+design.floorHeight+.045f;
        a.cube(WeatheredMetal,{0,y,front+.265f},{4.35f,.63f,.19f},{.21f,.31f,.29f,1});
        a.cube(SignHousing,{0,y,front+.188f},{4.48f,.74f,.082f},mortar);
        lettering(a,SignWhite,"PALISADE ROW",{0,y,front+.37f},{1,0,0},{0,1,0},.054f,mortar);
    }
}

void palisadeDetails(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed) {
    const float front=depth*.5f;
    if (design.kind!=BuildingKind::Rowhouse || seed%3u!=0u) fireEscape(a,width,depth,design,seed);
    const float sign=seed%2u?1.f:-1.f;
    const float x=sign*(width*.5f-.25f);
    const float h=design.height();
    a.pipe(CastIron,std::array{V3{x,.28f,front+.25f},V3{x,.55f,front+.15f},
        V3{x,h-.43f,front+.15f},V3{x,h-.23f,front-.18f}},.050f,boltedIron);
    for (int level=1;level<design.floors;++level) {
        const float y=BuildingDesign::base+design.floorHeight*float(level)-.27f;
        a.cube(WeatheredMetal,{x,y,front+.135f},{.17f,.084f,.25f},iron);
    }
    const float planterX=-sign*width*.41f;
    a.cube(RusticatedStone,{planterX,.23f,front+.406f},{.91f,.40f,.72f},mortar);
    a.cube(MeadowSoil,{planterX,.445f,front+.406f},{.76f,.038f,.61f},soot);
    for (int plant=-1;plant<=1;++plant)
        a.bucket[HedgeLeaves].add(a.crown,rf::compose({planterX+.21f*float(plant),.57f,front+.406f},{},
            {.28f,.28f+.036f*float(plant+1),.29f}),{.61f,.72f,.49f,1});
}

} // namespace relay::scenery
