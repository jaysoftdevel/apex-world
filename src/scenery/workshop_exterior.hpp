#pragma once

#include "architecture.hpp"
#include "facilities.hpp"

namespace relay::scenery {

struct WorkshopExterior {
    Finish wall, trim;
    Color coat, frame, accent;
    RoofPlan roof;
    float eaves, canopy, windowHeight;
    unsigned windowBays, offices;
    std::string_view service;
};

const WorkshopExterior& workshopExterior(WorkshopBranch branch);
void workshopFrontage(Art&,const GarageSite&,const WorkshopExterior&,bool detail);
void driveInWorkshop(Art&,const CityLayout&,const GarageSite&,bool detail);

} // namespace relay::scenery
