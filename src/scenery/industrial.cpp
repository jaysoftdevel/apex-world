#include "industrial.hpp"
#include "architecture.hpp"
#include "skyline_windows.hpp"

#include <cmath>

namespace relay::scenery {
namespace {

struct Stack {
    V3 foot;
    float height, radius;
    bool masonry;
};

struct StackPlan {
    std::array<Stack,2> stacks;
    unsigned count;
};

StackPlan stackPlan(const Parcel& plot,const BuildingDesign& design,IndustrialUse use) {
    const float h=design.height(),w=plot.width,d=plot.depth;
    switch (use) {
    case IndustrialUse::Foundry:
        return {{Stack{{-.30f*w,h-.32f,-.27f*d},14.8f,1.08f,true},
                 Stack{{.20f*w,h-.32f,-.26f*d},11.2f,.74f,true}},2};
    case IndustrialUse::Processing:
        return {{Stack{{.29f*w,h-.26f,-.22f*d},10.8f,.64f,false},
                 Stack{{.12f*w,h-.26f,-.22f*d},8.9f,.44f,false}},2};
    case IndustrialUse::Fabrication:
        return {{Stack{{-.26f*w,h-.24f,-.21f*d},5.7f,.36f,false},{}},1};
    case IndustrialUse::Distribution:
        return {};
    }
    return {};
}

void taperedStack(MeshBuilder& mesh,V3 foot,float height,float baseRadius,float topRadius,Color color) {
    constexpr unsigned sides=12;
    for (unsigned side=0;side<sides;++side) {
        const auto direction=[](unsigned i) {
            const auto theta=2.f*rf::pi*float(i)/float(sides);
            return V3{std::cos(theta),0,std::sin(theta)};
        };
        const auto u=direction(side),v=direction(side+1u);
        const auto top=foot+V3{0,height,0};
        const auto normal=rf::normalized(u+v);
        mesh.quad(foot+v*baseRadius,foot+u*baseRadius,top+u*topRadius,top+v*topRadius,
            colored(color,side%3u==0u?.89f:1.f),normal,
            baseRadius*(2.f*rf::pi/float(sides)),height);
    }
}

void stackTop(Art& a,const Stack& stack) {
    const float diameter=stack.radius*(stack.masonry?1.67f:1.88f);
    const V3 outlet=stack.foot+V3{0,stack.height,0};
    a.cyl(stack.masonry?SootBrick:Galvanized,outlet-V3{0,.10f,0},
        {diameter*1.14f,.22f,diameter*1.14f},{.70f,.68f,.63f,1});
    a.cyl(Charcoal,outlet+V3{0,.013f,0},{diameter*.84f,.012f,diameter*.84f},{.33f,.34f,.33f,1});
}

void plantStack(Art& a,const Stack& stack) {
    const auto finish=stack.masonry?SootBrick:OxidizedZinc;
    const auto color=stack.masonry?Color{.86f,.77f,.68f,1}:Color{.73f,.78f,.76f,1};
    taperedStack(a.bucket[finish],stack.foot,stack.height,stack.radius,
        stack.radius*(stack.masonry?.78f:.94f),color);
    stackTop(a,stack);
    a.obstacle(stack.foot+V3{0,stack.height*.5f,0},{stack.radius*1.65f,stack.height,stack.radius*1.65f});
}

void stackHardware(Art& a,const Stack& stack) {
    const Color steel{.64f,.65f,.59f,1};
    for (float along:{.14f,.39f,.66f,.87f}) {
        const float radius=stack.radius*rf::mix(1.f,stack.masonry?.78f:.94f,along);
        const auto y=stack.foot.y+stack.height*along;
        const V3 foot{stack.foot.x,y,stack.foot.z};
        taperedStack(a.bucket[WeatheredMetal],foot,.11f,radius+.025f,radius+.023f,steel);
    }
    if (!stack.masonry) return;
    const float low=stack.foot.y+4.0f,high=stack.foot.y+stack.height-.48f;
    const float x=stack.foot.x-.25f,z=stack.foot.z+stack.radius*1.05f;
    for (const float side:{0.f,.50f})
        a.beam(WeatheredMetal,{x+side,low,z},{x+side,high,z},.047f,.051f,steel);
    const unsigned rungs=unsigned((high-low)/.39f);
    for (unsigned i=0;i<rungs;++i) {
        const float y=low+.39f*float(i);
        a.beam(WeatheredMetal,{x,y,z},{x+.50f,y,z},.036f,.039f,steel);
    }
}

void loadingFront(Art& a,const Parcel& plot,const BuildingDesign& design,const IndustrialPlant& plant) {
    const float front=plot.depth*.50f,wall=design.height();
    const Color frame{.57f,.59f,.56f,1}, shutter{.67f,.71f,.67f,1};
    const bool freight=plant.use==IndustrialUse::Distribution;
    for (const float side:{-.29f,.30f}) {
        const float x=side*plot.width;
        const float width=std::min(plot.width*.17f,freight?4.7f:4.15f),height=freight?4.0f:3.71f;
        const float base=freight?.81f:.33f;
        a.cube(Charcoal,{x,base+height*.5f,front+.18f},{width+.27f,height+.20f,.30f},frame);
        a.cube(freight?PressedSteel:CorrugatedMetal,{x,base+height*.5f,front+.356f},{width,height,.058f},shutter);
        for (const float edge:{-1.f,1.f}) {
            a.cube(WeatheredMetal,{x+edge*width*.50f,base+height*.5f,front+.405f},{.116f,height,.16f},frame);
            a.cyl(CastIron,{x+edge*(width*.50f+.43f),.68f,front+.64f},{.22f,1.36f,.22f},{.79f,.72f,.55f,1});
        }
        a.cube(BoardConcrete,{x,base*.5f,front+.28f},{width+.55f,base,1.16f},{.76f,.72f,.68f,1});
        a.cube(WeatheredMetal,{x,base+height+.30f,front+.72f},{width+.52f,.14f,1.47f},frame);
        a.cube(WarmDiffuser,{x,base+height+.19f,front+.86f},{.42f,.086f,.15f},{.72f,.74f,.64f,1});
    }
    if (plant.use==IndustrialUse::Processing || plant.use==IndustrialUse::Foundry) {
        const float row=wall-.88f;
        for (const float side:{-1.f,1.f}) {
            const float x=side*plot.width*.36f;
            a.cube(WeatheredMetal,{x,row,front+.31f},{1.25f,1.07f,.27f},frame);
            for (float y:{-.30f,-.15f,0.f,.15f,.30f})
                a.cube(PressedSteel,{x,row+y,front+.475f},{1.06f,.058f,.12f},shutter);
        }
    }
}

void roofEquipment(Art& a,const Parcel& plot,const BuildingDesign& design,IndustrialUse use) {
    const float roof=design.height(),w=plot.width,d=plot.depth;
    const Color steel{.70f,.73f,.72f,1};
    if (use==IndustrialUse::Processing) {
        // The tall vessels pierce the lightweight roof above the process hall.
        for (const float side:{-.30f,-.11f}) {
            const V3 center{side*w,roof+2.25f,-d*.20f};
            a.cyl(PressedSteel,center,{3.38f,4.52f,3.38f},steel);
            a.cyl(Galvanized,center+V3{0,2.25f,0},{3.59f,.18f,3.59f},steel);
            for (const float y:{.25f,1.21f})
                a.cyl(WeatheredMetal,center+V3{0,y,0},{3.49f,.096f,3.49f},steel);
            a.pipe(WeatheredMetal,std::array{center+V3{0,2.24f,0},center+V3{0,3.39f,0},
                center+V3{1.8f,3.39f,0},center+V3{1.8f,1.60f,0}},.18f,steel);
        }
    } else {
        const V3 plant{.20f*w,roof+design.roof.rise*.62f,-.18f*d};
        a.cube(WeatheredMetal,{plant.x,(plant.y+roof)*.5f-.36f,plant.z},
            {1.94f,plant.y-roof+.72f,1.37f},steel);
        a.cube(PressedSteel,plant,{2.97f,1.42f,2.18f},steel);
        a.cube(WeatheredMetal,plant+V3{0,.79f,0},{3.19f,.17f,2.39f},steel);
        const float pipeY=plant.y+.27f;
        a.pipe(WeatheredMetal,std::array{V3{plant.x,pipeY,plant.z+1.00f},
            V3{plant.x,pipeY,plant.z+2.17f},V3{plant.x-2.44f,pipeY,plant.z+2.17f},
            V3{plant.x-2.44f,roof-.09f,plant.z+2.17f}},.21f,steel);
    }
}

} // namespace

void buildIndustrialPlant(Art& a,const Parcel& plot,const BuildingDesign& design,const IndustrialPlant& plant,
                          unsigned seed,bool detail) {
    building(a,plot.width,plot.depth,design,seed,true,detail);
    const auto stacks=stackPlan(plot,design,plant.use);
    if (detail) {
        loadingFront(a,plot,design,plant);
        roofEquipment(a,plot,design,plant.use);
        for (const auto& stack:std::span(stacks.stacks).first(stacks.count)) stackHardware(a,stack);
        return;
    }
    for (const auto& stack:std::span(stacks.stacks).first(stacks.count)) {
        plantStack(a,stack);
        const auto outlet=plot.at(stack.foot.x,stack.foot.z)+V3{0,stack.foot.y+stack.height+.052f,0};
        const auto phase=random01(seed+unsigned(stack.height*1309.f));
        a.art.industrialChimneys.push_back({outlet,stack.radius,phase,stack.masonry});
    }
    if (plant.sign.empty()) return; // The port fits its own full-width fascia.
    const auto board=V3{0,design.height()-.88f,plot.depth*.50f+.17f};
    const float letters=.133f;
    a.cube(WeatheredMetal,board,{float(plant.sign.size())*6.f*letters+.68f,1.34f,.21f},
        {.66f,.61f,.48f,1});
    lettering(a,SignWhite,plant.sign,board+V3{0,0,.117f},{1,0,0},{0,1,0},letters,
        {.90f,.83f,.68f,1});
}

void addIndustrialSilhouette(Art& a,const Parcel& plot,const BuildingDesign& design,const IndustrialPlant& plant,
                             unsigned tile) {
    MeshBuilder local;
    const auto stacks=stackPlan(plot,design,plant.use);
    for (const auto& stack:std::span(stacks.stacks).first(stacks.count))
        taperedStack(local,stack.foot,stack.height,stack.radius,stack.radius*.81f,
            stack.masonry?Color{.23f,.16f,.12f,1}:Color{.24f,.27f,.26f,1});
    clearSkylineWindowUvs(local.vertices);
    a.buildingSilhouette(tile,false).add(local.vertices,objectBasis(plot.center,std::atan2(plot.front.x,plot.front.z)));
}

} // namespace relay::scenery
