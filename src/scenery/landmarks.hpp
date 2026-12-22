#pragma once

#include "art.hpp"

namespace relay::scenery {

void clockHouse(Art& a,float width,float depth,bool details);
void foundryStore(Art& a,float width,float depth,unsigned shop,bool details);
void districtLandmark(Art& a,float width,float depth,District district,bool details);
void glassportStadium(Art& a,const CityLayout& city);
void civicSquare(Art& a,const CityLayout& city);

} // namespace relay::scenery
