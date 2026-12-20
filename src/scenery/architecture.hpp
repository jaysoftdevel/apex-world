#pragma once

#include "building_design.hpp"

namespace relay::scenery {

struct FacadeExposure {
    float stain,left,right;

    FacadeExposure(unsigned seed,bool glazed)
        :stain(rf::mix(.045f,.17f,random01(seed+463u))*(glazed?.42f:1.f)),
         left(random01(seed+2221u)),right(random01(seed+6407u)) {}

    Color operator()(Color coat,float across,float height) const {
        const float washed=rf::mix(left,right,rf::clamp(across));
        const float deposit=(1.f-rf::clamp(height))*stain*(.57f+.43f*washed);
        // The compressed atlas supplies the smaller joints, stains and panes.
        return tint(coat,{1.f-deposit,1.f-1.10f*deposit,1.f-1.30f*deposit,1.f});
    }
};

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
void facadePanels(MeshBuilder& mesh,V3 left,V3 right,V3 up,V3 n0,V3 n1,Finish atlas,
                  unsigned seed,int first,int levels,int bays,Color coat,const FacadeExposure& exposure,
                  float heightFraction0,float heightFraction1);

void buildSlopedRoof(Art& a,float w,float d,float h,Finish wall,Color coat,unsigned seed,const RoofPlan& plan,
                     bool trim=true,MeshBuilder* silhouette=nullptr);
struct RoofPavilion { V3 center,size; };
RoofPavilion roofPavilion(MeshBuilder& walls,MeshBuilder* trim,float w,float d,float height,
                         Color color,Color metal,unsigned seed,const RoofPlan& plan);
void buildFlatRoof(Art& a,float w,float d,float height,Finish finish,Finish trim,Color color,Color metal,
                   unsigned seed,const RoofPlan& plan);
void towerShaft(Art& a,float w,float d,const BuildingDesign& design,int podium,unsigned seed);
void towerTerrace(Art& a,float width,float depth,float floor,TowerStyle style);
void streetElevationFront(Art& a,float w,float d,const BuildingDesign& design,unsigned seed);
void buildingFacadeFixtures(Art& a,float w,float d,const BuildingDesign& design,unsigned seed);
void building(Art& a,float w,float d,const BuildingDesign& design,unsigned seed,bool detailed,bool detail,
              bool includeFixtures=true);
void addBuildingSilhouette(Art& a,const Parcel& plot,const BuildingDesign& design,unsigned seed,unsigned tile,
                           bool wing=false);
void frontageDetail(Art& a,const Parcel& plot,const BuildingDesign& design,unsigned seed);

} // namespace relay::scenery
