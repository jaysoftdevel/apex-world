#pragma once

#include "art.hpp"

namespace relay::scenery {

void dealerShowroom(Art& a,const GarageSite& site,bool detail,bool preview=false);
void driveInGarage(Art& a,const CityLayout& city,const GarageSite& site,bool detail);
void safehouseExterior(Art&,const CityLayout&,const GarageSite&,bool detail);
WorldArt buildSafehouseShowroom(gfx::Renderer&);
void orchardCircuit(Art& a,const CityLayout& city,const Track& track);
void fuelStation(Art& a,const CityLayout& city,const FuelSite& site);

void serviceModule(Art& a,V3 origin,Color paint);
void ventSteam(Art& a,V3 outlet,float size);
void workshopStation(Art&,WorkshopRoom,V3 origin,bool collision);
void workshopRoomFixtures(Art&,WorkshopRoom);
struct WorkshopLayout {
    Finish wall, cladding, roof;
    Color masonry, trim, accent;
    unsigned floors, facade;
    float hallHeight, officeWidth, officeDepth, officeSetback, officeOffset, floorHeight;
};
WorkshopLayout workshopLayout(const GarageSite&);
void workshopOfficeFloors(Art&,const WorkshopLayout&,WorkshopRoom,V3 origin,float width,float depth,
                          bool interior,bool details);
void workshopOfficeStairs(Art&,const WorkshopLayout&,V3 base,bool collision);
void orchardPitBuilding(Art& a,float width,float depth,bool detail);
void orchardGrandstand(Art& a,float width,float depth,bool detail);
inline constexpr float orchardGrandstandAccess=128.f;

} // namespace relay::scenery
