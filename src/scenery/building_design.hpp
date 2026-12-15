#pragma once

#include "art.hpp"

namespace relay::scenery {

enum class BuildingKind { House, Rowhouse, Apartments, Shop, Workshop, Office, Tower };
enum class BuildingCharacter { Existing, Civic, HighStreet, Foundry, Waterfront, Terrace, Garden, Rural };
enum class TowerStyle { Standard, Braced, Finned, OpenCrown };
enum class RoofForm { Flat, Terrace, Gable, Hip, Shed, Sawtooth, Saltbox, Gambrel, Butterfly, Mansard, Count };
static_assert(std::tuple_size_v<decltype(WorldArt::buildingRoofForms)> == static_cast<unsigned>(RoofForm::Count));

struct RoofPlan {
    RoofForm form=RoofForm::Flat;
    bool across{};
    float rise{},offset{};
};
struct BuildingDesign {
    static constexpr float base=.34f;
    BuildingKind kind;
    Color color;
    int floors;
    float floorHeight;
    float foundation=1.f;
    TowerStyle towerStyle=TowerStyle::Standard;
    RoofPlan roof;
    unsigned facadeOrdinal{};
    BuildingCharacter character=BuildingCharacter::Existing;

    float height() const { return base+floorHeight*float(floors); }
};
struct BuildingFacadeAppearance {
    Finish atlas,cladding;
    Color color;
    unsigned seed;
};
struct TowerSection {
    float width,depth;
    int start,floors;
    V3 offset;
};
bool modernFacade(BuildingKind kind,unsigned seed);
bool modernFacade(const BuildingDesign& design,unsigned seed);
bool brickRetrofit(BuildingKind kind,bool modern);
BuildingFacadeAppearance buildingFacadeAppearance(const BuildingDesign& design,unsigned layoutSeed);
RoofPlan planRoof(BuildingKind kind,float w,float d,unsigned seed,bool rural);
bool slopedRoof(const RoofPlan& plan);
int towerPodium(const BuildingDesign& design,unsigned seed);
std::array<TowerSection,3> towerSections(float w,float d,const BuildingDesign& design,int podium,unsigned seed);

} // namespace relay::scenery
