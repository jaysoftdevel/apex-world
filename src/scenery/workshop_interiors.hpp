#pragma once

#include "finishes.hpp"
#include "world_art.hpp"

namespace relay::scenery {

struct Art;

enum class WorkshopStructure { Gantry, LeanTo, Mezzanine, Gallery, TimberTruss, Clerestory, Sawtooth, Ribbed, Vault };
enum class WorkshopEquipment { Performance, FastFit, TuningLab, EngineCell, FarmBench, PanelShop, PanelPrep,
    TimberCoachwork, Fabrication, FinishStation, FleetService, QuickService, MotorShed, PartsLoft, Electrical };

struct WorkshopInterior {
    std::string_view station;
    WorkshopStructure structure;
    WorkshopEquipment equipment;
    Finish wall;
    const char* wallTexture;
    Color masonry, floor, accent;
    float ceiling, daylight, temperature;
    unsigned rows;
    bool smoothFloor;
    float width{},rear{},front{};
};

WorldArt buildWorkshopInterior(gfx::Renderer&,const GarageSite&,WorkshopRoom);
void furnishWorkshop(Art&,const WorkshopInterior&,WorkshopRoom);

}
