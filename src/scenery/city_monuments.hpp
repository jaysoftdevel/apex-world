#pragma once

#include "art.hpp"

namespace relay::scenery {
void buildOuterLandmark(Art&,const CityDestination&,bool detail);
void buildCityMonument(Art&,DestinationKind,bool detail);
}
