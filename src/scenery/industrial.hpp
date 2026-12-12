#pragma once

#include "parcels.hpp"

namespace relay::scenery {

enum class IndustrialUse { Foundry, Fabrication, Processing, Distribution };

struct IndustrialPlant {
    IndustrialUse use;
    float width,depth,height;
    RoofPlan roof;
    Color color;
    std::string_view sign;
};

inline constexpr std::array industrialPlants{
    IndustrialPlant{IndustrialUse::Foundry,37.f,24.f,10.8f,{RoofForm::Sawtooth,false,3.8f,0},
        {.66f,.50f,.36f,1},"FOUNDRY WORKS"},
    IndustrialPlant{IndustrialUse::Fabrication,30.f,20.f,7.8f,{RoofForm::Gable,false,2.1f,0},
        {.58f,.67f,.66f,1},"CANAL FABRICATION"},
    IndustrialPlant{IndustrialUse::Processing,29.f,23.f,10.0f,{RoofForm::Shed,false,2.8f,0},
        {.69f,.70f,.59f,1},"MILLBANK PROCESSING"},
    IndustrialPlant{IndustrialUse::Distribution,36.f,20.f,7.5f,{RoofForm::Flat,false,0,0},
        {.57f,.65f,.73f,1},"CANAL FREIGHT"},
};

void buildIndustrialPlant(Art&,const Parcel&,const BuildingDesign&,const IndustrialPlant&,unsigned seed,bool detail);
void addIndustrialSilhouette(Art&,const Parcel&,const BuildingDesign&,const IndustrialPlant&,unsigned tile);

} // namespace relay::scenery
