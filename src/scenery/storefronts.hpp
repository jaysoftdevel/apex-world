#pragma once

#include "art.hpp"

namespace relay::scenery {

void storefront(Art& a,float width,float depth,float height,uint32_t seed,District district);
void streetFront(Art& a,float width,float depth,uint32_t seed,District district);
void neighborhoodStorefronts(Art& art,const CityLayout& city);

} // namespace relay::scenery
