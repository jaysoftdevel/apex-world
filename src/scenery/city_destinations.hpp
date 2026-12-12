#pragma once

#include "art.hpp"

namespace relay::scenery {
void buildCityDestinations(Art&,const CityLayout&);
void buildDestinationParking(Art&,const CityDestination&);
}
