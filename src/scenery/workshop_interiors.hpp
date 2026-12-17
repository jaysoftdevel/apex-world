#pragma once

#include "finishes.hpp"
#include "workshop_plan.hpp"
#include "world_art.hpp"

namespace relay::scenery {

struct Art;

enum class WorkshopStructure { Gantry, LeanTo, Mezzanine, Gallery, TimberTruss, Clerestory, Sawtooth, Ribbed, Vault };

struct WorkshopInterior {
    std::string_view station;
    WorkshopStructure structure;
    Finish wall;
    const char* wallTexture;
    Color masonry, floor, accent;
    float ceiling, daylight, temperature;
    unsigned rows;
    bool smoothFloor;
};

WorldArt buildWorkshopInterior(gfx::Renderer&,const GarageSite&,WorkshopRoom);
WorldArt buildWorkshopInterior(gfx::Renderer&,WorkshopRoom);
void installWorkshopBay(Art&,const WorkshopBay&,Color accent,bool driveIn=false);
WorkshopBays workshopViewBays(WorkshopRoom,const GarageSite*);

}
