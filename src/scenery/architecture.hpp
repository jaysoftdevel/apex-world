#pragma once

#include "building_design.hpp"

namespace relay::scenery {

struct Parcel;

struct FacadeGrid {
    struct Bay {
        float left,right;
        float center() const { return (left+right)*.5f; }
        float width() const { return right-left; }
    };
    float width,step,rhythm;
    int count,door;

    float boundary(int column) const {
        const float base=-width*.5f+float(column)*step;
        if (column==0 || column==count) return base;
        const float shift=column%2?rhythm:-rhythm;
        const float entrance=column==door?-.08f:column==door+1?.08f:0.f;
        return base+step*(shift+entrance);
    }

    Bay bay(int column) const { return {boundary(column),boundary(column+1)}; }
};

FacadeGrid facadeGrid(float width,BuildingKind kind,unsigned seed,unsigned side=0);

void buildSlopedRoof(Art& a,float w,float d,float h,Finish wall,Color coat,unsigned seed,const RoofPlan& plan,
                     bool trim=true);
void buildFlatRoof(Art& a,float w,float d,float height,Finish finish,Finish trim,Color color,Color metal,
                   unsigned seed,const RoofPlan& plan);
void towerShaft(Art& a,float w,float d,const BuildingDesign& design,int podium,unsigned seed);
void towerTerrace(Art& a,float width,float depth,float floor,TowerStyle style);
void streetElevationFront(Art& a,float w,float d,const BuildingDesign& design,unsigned seed);
void buildingFacadeFixtures(Art& a,float w,float d,const BuildingDesign& design,unsigned seed);
void building(Art& a,float w,float d,const BuildingDesign& design,unsigned seed,bool detailed,bool detail,
              bool includeFixtures=true);
void frontageDetail(Art& a,const Parcel& plot,const BuildingDesign& design,unsigned seed);

} // namespace relay::scenery
