#pragma once

#include "parcels.hpp"

namespace relay::scenery {

struct ResidentialYards {
    Parcel property;
    float frontDepth,backDepth;
};

inline ResidentialYards reserveYards(const Parcel& house,float front,float back) {
    return {{house.at(0.f,(front-back)*.5f),house.front,house.right,
        house.width+.68f,house.depth+front+back},front,back};
}

void buildResidentialYards(Art&,const CityLayout&,const Parcel& house,const ResidentialYards&,
    const Frontage&,const BuildingDesign&,unsigned seed);

} // namespace relay::scenery
