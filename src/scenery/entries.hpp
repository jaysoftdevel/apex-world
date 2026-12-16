#pragma once

#include "art.hpp"

namespace relay::scenery {
void parkingEntry(Art&,V3 foot,V3 normal,std::string_view label="PARKING");
void buildingEntries(Art&,const CityLayout&);
}
