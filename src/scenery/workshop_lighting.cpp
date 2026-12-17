#include "workshop_lighting.hpp"

#include <cmath>

namespace relay::scenery {

std::vector<StudioPanel> workshopCeiling(Art& a,WorkshopRoom role,unsigned variation,V3 center,float kelvin) {
    std::vector<StudioPanel> panels;
    panels.reserve(6);
    const auto rail=[&](V3 start,V3 end,float halfWidth,float lumens,float temperature,Finish diffuser) {
        const auto axis=end-start;
        const auto midpoint=center+(start+end)*.5f;
        const float span=rf::length(axis)*.5f;
        const float yaw=std::atan2(axis.x,axis.z);
        panels.push_back({midpoint,halfWidth,span,temperature,lumens,3.8f,diffuser,0u,yaw});
        for (const float side:{-.64f,.64f}) {
            const auto mount=midpoint+axis*side*.5f;
            a.beam(WeatheredMetal,mount+V3{0,.118f,0},mount+V3{0,.66f,0},.023f,.023f);
        }
    };
    if (role==WorkshopRoom::Repair) {
        // The general service bays use suspended high-bay luminaires.
        for (const float z:{-1.74f,1.74f}) for (const float x:{-1.74f,1.74f}) {
            const bool warm=(x*z>0.f)==(variation%2u==0u);
            const auto mount=center+V3{x,0,z};
            const float size=variation%3u==0u?.32f:.27f;
            panels.push_back({mount,size,size,kelvin+(warm?-220.f:140.f),440.f,3.85f,
                warm?WarmDiffuser:NeutralDiffuser,0u,0.f,true});
            a.cyl(WeatheredMetal,mount+V3{0,.39f,0},{.033f,.54f,.033f});
        }
    } else if (role==WorkshopRoom::Performance && variation%3u!=1u) {
        // A suspended hex frame makes broad, continuous inspection highlights on the vehicle.
        const float radius=variation%2u?2.36f:2.48f;
        const float angle=variation%2u?rf::pi/6.f:0.f;
        const auto point=[&](unsigned i) {
            const float t=angle+rf::pi*float(i)/3.f;
            return V3{std::cos(t)*radius,0,std::sin(t)*radius};
        };
        for (unsigned i=0;i<6u;++i) {
            const auto start=point(i),end=point(i+1u);
            const auto inset=rf::normalized(end-start)*.105f;
            rail(start+inset,end-inset,.037f,i%2u?0.f:490.f,kelvin+(i%2u?480.f:0.f),
                i%2u?CoolDiffuser:NeutralDiffuser);
            a.cyl(SignHousing,center+start+V3{0,.071f,0},{.135f,.105f,.135f});
        }
    } else {
        // Straight inspection rails make panel defects and paint texture easy to see.
        const bool paint=role==WorkshopRoom::Paint;
        const float length=paint?2.86f:2.66f;
        for (const float x:{-2.40f,-1.43f,1.43f,2.4f}) {
            const bool outer=std::abs(x)>2.f;
            const float z=variation%2u && outer?.32f:0.f;
            rail({x,0,z-length},{x,0,z+length},outer?.049f:.079f,
                outer?285.f:470.f,kelvin+(outer?290.f:0.f),outer?CoolDiffuser:NeutralDiffuser);
        }
    }
    return panels;
}

} // namespace relay::scenery
