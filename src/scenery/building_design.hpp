#pragma once

#include "art.hpp"

namespace relay::scenery {

enum class BuildingKind { House, Rowhouse, Apartments, Shop, Workshop, Office, Tower };
enum class BuildingCharacter { Existing, Civic, HighStreet, Foundry, Waterfront, Terrace, Garden, Rural };
enum class TowerStyle { Standard, Braced, Finned, OpenCrown };
enum class Quarter { North, East, South, West, Unspecified };
// The map projects -X to the right. Historic street names are not axes.
constexpr Quarter quarterAt(V3 p) {
    const float x=p.x<0?-p.x:p.x,z=p.z<0?-p.z:p.z;
    return z>=x?(p.z>=0?Quarter::North:Quarter::South):(p.x<0?Quarter::East:Quarter::West);
}
constexpr Finish quarterFinish(Quarter q) {
    return std::array{NorthEnamel,EastBasalt,SouthClay,WestAlloy,PaintedCladding}[unsigned(q)];
}
enum class RoofForm { Flat, Terrace, Gable, Hip, Shed, Sawtooth, Saltbox, Gambrel, RaisedRidge, Mansard, Count };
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

    FacadeFamily family=FacadeFamily::Unassigned;
    bool innerCityMajor{};
    bool infill{};
    Quarter quarter=Quarter::Unspecified;
    bool largeWindows() const { return family==FacadeFamily::Glass || family==FacadeFamily::Concrete; }
    bool residential() const {
        return kind==BuildingKind::House || kind==BuildingKind::Rowhouse || kind==BuildingKind::Apartments;
    }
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
// Group major buildings by use before balancing glazing and exposed concrete.
struct ElevationPlan {
    std::array<int,3> balance{};
    void assign(BuildingDesign& design,unsigned seed,bool urban,bool protectedRow=false);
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
