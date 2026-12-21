#pragma once

#include "building_design.hpp"
#include "window_layouts.hpp"

namespace relay::scenery {

struct WindowBay {
    V3 wall, right, outward;
    float x, sill, width, height;
    bool modern{};
    unsigned layout=unsigned(streetWindowLayouts.size());

    V3 at(float across,float y,float depth) const {
        return wall+right*(x+across)+V3{0,sill+y,0}-outward*depth;
    }
};
unsigned windowLayoutIndex(BuildingKind kind,unsigned seed);
Finish windowStyle(BuildingKind kind,unsigned seed);
bool windowOccupied(BuildingKind kind,unsigned seed);
void upperWindow(Art& a,const WindowBay& bay,BuildingKind kind,Color stone,unsigned seed,bool balcony,bool furnished);
void windowRoom(Art& a,const WindowBay& bay,BuildingKind use,unsigned seed,bool detail,bool furnished);

} // namespace relay::scenery
