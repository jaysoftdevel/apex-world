#pragma once

#include "building_design.hpp"

namespace relay::scenery {

// Setbacks, parapets and penthouses must line up with the permanent skyline
// when the streamed tile swaps in. Evaluate the same normalized dimensions
// used by the instanced neighbourhood models, including their scaled base.
inline constexpr float infillWidth=11.5f,infillDepth=12.f,infillFloor=3.25f;

struct InfillEnvelope {
    enum Style : unsigned { Loggia, BriseSoleil, Ribbon, Pier };
    Style style;
    int lower;
    float shoulder,width,depth;
    V3 offset;
    float scaleY;
    V3 head,size;

    float apron(bool recessed) const {
        return recessed?.19f:style==Loggia?.54f:style==Ribbon?.41f:style==BriseSoleil?.105f:.28f;
    }

    InfillEnvelope(const BuildingDesign& design,unsigned variant,float w,float d) :
        style(Style(variant%4u)),lower(design.floors),width(w),depth(d),offset{},
        scaleY(design.height()/(BuildingDesign::base+infillFloor*float(design.floors))) {
        if (design.floors>=5 && style!=BriseSoleil) {
            lower-=style==Pier && lower>=7?2:1;
            width*=style==Loggia?.68f:style==Ribbon?.88f:.76f;
            depth*=style==Ribbon?.67f:.78f;
            offset={(w-width)*(style==Pier?.36f:-.27f),0,(d-depth)*(style==Loggia?-.22f:.15f)};
        }
        shoulder=(BuildingDesign::base+infillFloor*float(lower))*scaleY;
        size={width*std::array{.38f,.19f,.60f,.33f}[style],
            scaleY*std::array{1.42f,2.88f,1.08f,2.25f}[style],depth*(style==BriseSoleil?.64f:.33f)};
        head=offset+V3{(width-size.x)*(style==BriseSoleil?.46f:style==Pier?-.36f:.16f),
            design.height()+size.y*.5f,(depth-size.z)*(style==Ribbon?.21f:-.29f)};
    }
};

// Match the prototype, reflection box and permanent skyline. Allow a
// minority of individual buildings to break the prevailing street rhythm.
inline unsigned infillStyle(const BuildingDesign& design,unsigned seed) {
    if (design.quarter==Quarter::Unspecified || (seed>>6u)%4u==0) return seed%4u;
    using E=InfillEnvelope;
    return std::array{E::Ribbon,E::Pier,E::Loggia,E::BriseSoleil}[unsigned(design.quarter)];
}

inline bool infillMidrise(const BuildingDesign& design) {
    return design.infill && design.floors>=3 && !slopedRoof(design.roof) &&
        design.kind!=BuildingKind::Tower && design.kind!=BuildingKind::Workshop;
}

void infillElevation(MeshBuilder& windows,MeshBuilder& stone,MeshBuilder& metal,
                     const Mesh& unit,const BuildingDesign& design,const InfillEnvelope& form);

} // namespace relay::scenery
