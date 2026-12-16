#pragma once

#include "art.hpp"

namespace relay::scenery {
void metroMaterials(Art&);
void metroStations(Art&,const CityLayout&);
void metroVehicles(Art&);
void buildMetro(Art&,const CityLayout&);
}
