#pragma once

#include "building_design.hpp"

namespace relay::scenery {

struct PalisadeStreet {
    unsigned from,to;
    bool shops;
};

inline constexpr std::array palisadeStreets{
    PalisadeStreet{42,43,true}, PalisadeStreet{42,76,false}, PalisadeStreet{43,77,false},
    PalisadeStreet{51,76,false}, PalisadeStreet{52,77,false}, PalisadeStreet{53,78,false},
    PalisadeStreet{76,77,true}, PalisadeStreet{77,78,true},
    PalisadeStreet{51,52,true}, PalisadeStreet{52,53,true}
};

struct PalisadeLot {
    BuildingDesign design;
    float width,depth,setback;
    unsigned seed;
    float doorOffset(float frontageWidth) const;
};

PalisadeLot palisadeLot(unsigned seed,bool shops,unsigned slot);
void palisadeFront(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed,bool districtSign);
void palisadeDetails(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed);

} // namespace relay::scenery
