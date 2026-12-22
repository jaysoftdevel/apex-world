#pragma once

#include "building_design.hpp"

namespace relay::scenery {

struct DistrictDesign {
    BuildingCharacter character;
    Color palette;
    float width,depth,setback;
};

inline DistrictDesign localDesign(const CityLayout& city,V3 position,bool avenue) {
    using Character=BuildingCharacter;
    switch (city.landUse(position)) {
    case LandUse::Orchard:
        return {Character::Rural,{.85f,.74f,.60f,1},1.f,1.f,5.6f};
    case LandUse::Meadow: {
        const auto local=airport::toLocal(position);
        if (local.z<airport::controlRoadZ && airport::contains(position,230.f))
            return {Character::Foundry,{.76f,.72f,.64f,1},1.06f,1.08f,4.6f};
        return {Character::Garden,{.80f,.85f,.75f,1},1.f,1.f,4.7f};
    }
    default:
        break;
    }

    const auto district=districtAt(city,position);
    const float core=city.urbanDensity(position);
    const float river=city.waterDistance(position.x,position.z);
    if (district==District::Foundry && core<.72f) {
        const auto delta=position-city.junctions()[foundryWestJunction].position;
        const float x=delta.x*.91f,z=delta.z*.73f;
        if (x*x+z*z<640.f*640.f)
            return {Character::Foundry,{.76f,.63f,.51f,1},1.06f,1.08f,3.8f};
    }
    if (river<66.f)
        return {Character::Waterfront,{.70f,.80f,.82f,1},1.f,1.04f,3.6f};
    if (core>.58f && (district==District::Civic || district==District::Eastbank || avenue))
        return {Character::Civic,{.81f,.83f,.80f,1},1.04f,1.06f,2.4f};
    if (avenue)
        return {Character::HighStreet,{.87f,.74f,.62f,1},.96f,1.05f,1.55f};
    return {Character::Terrace,{.81f,.70f,.61f,1},.92f,1.f,2.25f};
}

// Retain the street use and land constraints. Change the rhythm of
// frontages, courtyard depth, setback and finish across the four sectors.
struct QuarterPlan {
    Color palette;
    float width,depth,setback,spacing;
    TowerStyle crown;
};
inline constexpr QuarterPlan quarterPlan(Quarter q) {
    constexpr QuarterPlan plans[]{
        {{.68f,.89f,1.f,1},1.13f,.94f,.66f,1.10f,TowerStyle::OpenCrown},
        {{.59f,.69f,.80f,1},.90f,1.08f,-.36f,.91f,TowerStyle::Finned},
        {{1.f,.68f,.47f,1},1.04f,.93f,1.10f,1.08f,TowerStyle::Standard},
        {{.54f,.82f,.77f,1},1.08f,1.02f,.06f,1.02f,TowerStyle::Braced},
        {{1,1,1,1},1,1,0,1,TowerStyle::Standard}
    };
    return plans[unsigned(q)];
}
inline DistrictDesign districtDesign(const CityLayout& city,V3 position,bool avenue) {
    auto block=localDesign(city,position,avenue);
    const auto plan=quarterPlan(quarterAt(position));
    block.width*=plan.width;
    block.depth*=plan.depth;
    block.setback=std::max(1.48f,block.setback+plan.setback);
    block.palette={rf::mix(block.palette.r,plan.palette.r,.60f),rf::mix(block.palette.g,plan.palette.g,.60f),
                   rf::mix(block.palette.b,plan.palette.b,.60f),1};
    return block;
}

inline BuildingKind districtBuilding(BuildingCharacter character,float pick,float density,bool avenue,bool primary) {
    using Kind=BuildingKind;
    switch (character) {
    case BuildingCharacter::Civic:
        if (avenue && primary && pick<.215f*density) return Kind::Tower;
        if (pick<.41f) return Kind::Office;
        if (pick<(avenue?.60f:.49f)) return Kind::Shop;
        return Kind::Apartments;
    case BuildingCharacter::HighStreet:
        if (density>.46f && pick<.21f) return Kind::Office;
        return pick<.44f?Kind::Shop:pick<.84f?Kind::Apartments:Kind::Rowhouse;
    case BuildingCharacter::Foundry:
        return pick<.35f?Kind::Workshop:pick<.54f?Kind::Shop:pick<.80f?Kind::Rowhouse:Kind::Apartments;
    case BuildingCharacter::Waterfront:
        return pick<.20f?Kind::Shop:pick<.34f?Kind::Office:pick<.83f?Kind::Apartments:Kind::Rowhouse;
    case BuildingCharacter::Terrace:
        if (density>.60f && pick<.19f) return Kind::Office;
        return pick<.39f?Kind::Rowhouse:pick<.88f?Kind::Apartments:Kind::Shop;
    default:
        return Kind::House;
    }
}

inline Color districtPaint(Color individual,Color palette) {
    constexpr float influence=.46f;
    return {rf::mix(individual.r,palette.r,influence),rf::mix(individual.g,palette.g,influence),
        rf::mix(individual.b,palette.b,influence),individual.a};
}

inline int districtFloors(BuildingCharacter character,BuildingKind kind,int floors) {
    using Character=BuildingCharacter;
    using Kind=BuildingKind;
    if (kind==Kind::Rowhouse && character==Character::Terrace)
        return std::clamp(floors,2,4);
    if (kind==Kind::Shop && character==Character::HighStreet)
        return std::clamp(floors,2,6);
    if (kind==Kind::Shop && character==Character::Foundry)
        return std::min(floors,4);
    if (kind==Kind::Apartments && character==Character::Waterfront)
        return std::clamp(floors,4,11);
    return floors;
}

} // namespace relay::scenery
