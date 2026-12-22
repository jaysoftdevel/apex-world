#pragma once

#include "city_layout.hpp"

#include <span>

namespace relay::scenery {

enum class BayUse {
    Dyno, Lift, Tires, Diagnostics, Bench, Compressor, Alignment, Spray,
    Mixing, Panel, Fabrication, Control, Parts, Loft, ToolCart
};
enum class BayAisle { Left, Right };
enum class BayRow { Rear, Entry };

struct BaySlot {
    BayUse use;
    BayAisle aisle;
    BayRow row;
    bool operator==(const BaySlot&) const=default;
};

using WorkshopFloorPlan=std::array<BaySlot,4>;
namespace workshop_plan_detail {
using enum BayUse;
using enum BayAisle;
using enum BayRow;

// Each pair of bays has its own side aisle off the central drive lane.
inline constexpr std::array<WorkshopFloorPlan,unsigned(WorkshopBranch::Count)> workshopFloorPlans{{
    {{{Dyno,Right,Rear},{Lift,Left,Rear},{Control,Right,Entry},{Compressor,Left,Entry}}},
    {{{Tires,Left,Rear},{Lift,Right,Entry},{Parts,Right,Rear},{Bench,Left,Entry}}},
    {{{Loft,Right,Rear},{Alignment,Left,Rear},{Tires,Left,Entry},{Diagnostics,Right,Entry}}},
    {{{Control,Left,Rear},{Dyno,Right,Rear},{Diagnostics,Left,Entry},{Parts,Right,Entry}}},
    {{{Bench,Right,Rear},{Compressor,Left,Rear},{Parts,Right,Entry},{Lift,Left,Entry}}},
    {{{Spray,Right,Rear},{Alignment,Left,Rear},{Mixing,Right,Entry},{Panel,Left,Entry}}},
    {{{Panel,Left,Rear},{Spray,Right,Rear},{Bench,Right,Entry},{Mixing,Left,Entry}}},
    {{{Panel,Right,Rear},{Lift,Left,Rear},{Spray,Left,Entry},{Bench,Right,Entry}}},
    {{{Fabrication,Right,Rear},{Alignment,Left,Rear},{Panel,Right,Entry},{Spray,Left,Entry}}},
    {{{Mixing,Left,Rear},{Panel,Right,Entry},{Spray,Right,Rear},{Compressor,Left,Entry}}},
    {{{Lift,Right,Rear},{Alignment,Left,Rear},{Diagnostics,Right,Entry},{Tires,Left,Entry}}},
    {{{Bench,Left,Rear},{Tires,Right,Rear},{Lift,Left,Entry},{Compressor,Right,Entry}}},
    {{{Diagnostics,Right,Rear},{Lift,Left,Rear},{Parts,Right,Entry},{Compressor,Left,Entry}}},
    {{{Loft,Left,Rear},{Parts,Right,Rear},{Lift,Right,Entry},{Bench,Left,Entry}}},
    {{{Diagnostics,Left,Rear},{Compressor,Right,Rear},{Lift,Right,Entry},{Parts,Left,Entry}}},
    {{{Lift,Left,Rear},{Tires,Right,Rear},{Diagnostics,Right,Entry},{Bench,Left,Entry}}},
    {{{Bench,Right,Rear},{Alignment,Left,Rear},{Compressor,Right,Entry},{Parts,Left,Entry}}},
    {{{Dyno,Left,Rear},{Lift,Right,Rear},{Diagnostics,Right,Entry},{Control,Left,Entry}}},
    {{{Alignment,Right,Rear},{Parts,Left,Rear},{Lift,Left,Entry},{Tires,Right,Entry}}},
}};
} // namespace workshop_plan_detail

inline constexpr float workshopDriveHalfWidth=2.24f;

struct WorkshopFloor {
    float halfWidth, rear, front;
};

inline WorkshopFloor workshopFloor(const GarageSite& site) {
    const float door=rf::dot(site.door-site.stall(),site.outward);
    return {site.buildingHalfWidth()-.11f,door-site.buildingDepth()+.11f,door-.11f};
}

struct BaySize {
    float width,depth,height;
    bool facesAisle{}; // Wall equipment faces across the driving lane.
};

constexpr BaySize baySize(BayUse use) {
    using enum BayUse;
    switch (use) {
    case Dyno: return {4.25f,5.28f,2.1f};
    case Lift: return {4.02f,2.30f,3.38f};
    case Tires: return {3.15f,1.45f,2.17f,true};
    case Diagnostics: return {2.74f,1.03f,2.14f,true};
    case Bench: return {2.74f,.95f,2.14f,true};
    case Compressor: return {2.20f,1.12f,2.57f,true};
    case Alignment: return {4.16f,5.23f,2.10f};
    case Spray: return {4.33f,5.45f,4.01f};
    case Mixing: return {2.74f,1.04f,2.52f,true};
    case Panel: return {2.42f,1.10f,1.88f,true};
    case Fabrication: return {3.64f,2.48f,2.91f,true};
    case Control: return {4.13f,1.91f,3.06f};
    case Parts: return {3.02f,.91f,2.31f,true};
    case Loft: return {3.90f,5.74f,4.48f};
    case ToolCart: return {1.48f,1.08f,1.40f,true};
    }
    return {};
}

struct WorkshopBay {
    BayUse use;
    V3 center;
    BaySize size;
    float yaw;

    V3 halfExtent() const {
        return size.facesAisle?V3{size.depth*.5f,size.height*.5f,size.width*.5f}:
            V3{size.width*.5f,size.height*.5f,size.depth*.5f};
    }
};

inline WorkshopBay placeWorkshopBay(WorkshopFloor floor, BaySlot slot) {
    const auto size=baySize(slot.use);
    const float sign=slot.aisle==BayAisle::Right?1.f:-1.f;
    const float halfX=.5f*(size.facesAisle?size.depth:size.width);
    const float halfZ=.5f*(size.facesAisle?size.width:size.depth);
    const float wallEdge=floor.halfWidth-.19f;
    const float besideLane=workshopDriveHalfWidth+halfX;
    const float x=std::clamp(besideLane+(size.facesAisle?.92f:.53f),besideLane,
        std::max(besideLane,wallEdge-halfX));
    const float z=slot.row==BayRow::Rear?floor.rear+.40f+halfZ:floor.front-.47f-halfZ;
    return {slot.use,{x*sign,0,z},size,size.facesAisle?-sign*rf::pi*.5f:0.f};
}

constexpr const WorkshopFloorPlan& workshopFloorPlan(WorkshopBranch branch) {
    return workshop_plan_detail::workshopFloorPlans[unsigned(branch)];
}

struct WorkshopBays {
    std::array<WorkshopBay,7> bays{};
    unsigned count{};
    std::span<const WorkshopBay> active() const { return std::span(bays).first(count); }
};

inline WorkshopBays placeWorkshopBays(WorkshopFloor floor,const WorkshopFloorPlan& plan) {
    WorkshopBays layout;
    std::array<float,2> rearEdge{},frontEdge{};
    for (const auto& slot:plan) {
        const auto bay=placeWorkshopBay(floor,slot);
        layout.bays[layout.count++]=bay;
        const auto side=unsigned(slot.aisle);
        if (slot.row==BayRow::Rear) rearEdge[side]=bay.center.z+bay.halfExtent().z;
        else frontEdge[side]=bay.center.z-bay.halfExtent().z;
    }

    for (const auto aisle:{BayAisle::Left,BayAisle::Right}) {
        const auto side=unsigned(aisle);
        const auto use=aisle==plan.front().aisle?BayUse::ToolCart:BayUse::Bench;
        auto support=placeWorkshopBay(floor,{use,aisle,BayRow::Rear});
        if (frontEdge[side]-rearEdge[side]<support.halfExtent().z*2.f+.67f) continue;
        support.center.z=(rearEdge[side]+frontEdge[side])*.5f;
        layout.bays[layout.count++]=support;
    }

    // At the closed end of the drive lane, leave the inspection position and
    // the space behind the longest playable car clear of the service counter.
    const auto primary=plan.front().use;
    const auto rearUse=primary==BayUse::Spray || primary==BayUse::Panel || primary==BayUse::Mixing ||
        primary==BayUse::Fabrication?BayUse::Mixing:primary==BayUse::Loft?BayUse::Parts:BayUse::Diagnostics;
    auto rearSize=baySize(rearUse);
    rearSize.facesAisle=false;
    layout.bays[layout.count++]={rearUse,{0,0,floor.rear+.32f+rearSize.depth*.5f},rearSize,0.f};
    return layout;
}

} // namespace relay::scenery
