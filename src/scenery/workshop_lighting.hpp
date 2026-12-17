#pragma once

#include "studio_lighting.hpp"
#include "facilities.hpp"

namespace relay::scenery {

std::vector<StudioPanel> workshopCeiling(Art&,WorkshopRoom,unsigned variation,V3 center,float kelvin);

} // namespace relay::scenery
