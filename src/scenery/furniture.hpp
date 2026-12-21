#pragma once

#include "parcels.hpp"

namespace relay::scenery {

void orchardRows(Art& a,const CityLayout& city,const Parcels& lots);
void countryTreeBelts(Art& a,const CityLayout& city,const Parcels& lots);
void bicycle(Art& a,V3 base,V3 forward,Color paint);
bool clearFixtureFootprint(const Art& a,const CityLayout& city,V3 center,float radius);
bool streetFixtureFits(const Art& a,const CityLayout& city,V3 center,float radius);
void streetAmenities(Art& a,const CityLayout& city);
void marketFurniture(Art& a,const CityLayout& city);
void sidewalkFurniture(Art& a,const CityLayout& city);
void sidewalkWalks(Art& a,const CityLayout& city);

} // namespace relay::scenery
