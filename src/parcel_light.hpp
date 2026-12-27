#pragma once

#include "occlusion_grid.hpp"

namespace relay {

// Bake a small diffuse sky/ground transfer into matte vertices at parcel
// construction. Approximate each nearby solid wall by a finite area patch.
// Use the strongest blocker so overlapping proxy faces cannot double shade.
// Coefficients remain independent of time, local lamps and the sun direction.
class ParcelLight {
    struct Patch { rf::V3 center,normal; float areaOverPi; };
    std::array<Patch,8> walls_{};
    unsigned count_{};
public:
    explicit ParcelLight(std::span<const OpaqueFacade> surfaces) {
        for (const auto& face:surfaces) {
            const float size=rf::length(rf::cross(face.horizontal,face.vertical))/rf::pi;
            if (size<.1f || face.skyline) continue;
            const Patch wall{face.corner+(face.horizontal+face.vertical)*.5f,rf::normalized(face.normal),size};
            if (count_<walls_.size()) walls_[count_++]=wall;
            else {
                auto small=std::min_element(walls_.begin(),walls_.end(),[](const auto& a,const auto& b) {
                    return a.areaOverPi<b.areaOverPi;
                });
                if (size>small->areaOverPi) *small=wall;
            }
        }
    }

    rf::Color shade(rf::Color albedo,rf::V3 point,rf::V3 normal) const {
        float blocker=0.f;
        for (unsigned i=0;i<count_;++i) {
            const auto& wall=walls_[i];
            const auto delta=wall.center-point;
            const float front=-rf::dot(delta,wall.normal);
            const float cosine=rf::dot(delta,normal);
            if (front<.05f || cosine<=0.f) continue;
            const float d2=rf::dot(delta,delta);
            const float viewFactor=wall.areaOverPi/(wall.areaOverPi+d2);
            blocker=std::max(blocker,viewFactor*(front*cosine/d2));
        }
        // The lower hemisphere receives warm ground bounce. Keep enough
        // diffuse energy under eaves even with additional runtime SSAO.
        const float ground=std::clamp(.5f-.5f*normal.y,0.f,1.f);
        const float sky=1.f-.16f*std::clamp(blocker,0.f,1.f);
        return {albedo.r*sky*(1.f-.058f*ground),albedo.g*sky*(1.f-.083f*ground),
                albedo.b*sky*(1.f-.11f*ground),albedo.a};
    }
};
}
