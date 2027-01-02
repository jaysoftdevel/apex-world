#pragma once

#include "art.hpp"

namespace relay::scenery::service_detail {

// Centers lie on the finished wall in the site's local frame. Keep fittings
// off the drive-through floor and clear of the active width of each opening.
inline void entryPanel(Art& a,V3 center,Color frame) {
    a.cube(PressedSteel,center+V3{0,0,.035f},{.232f,.395f,.073f},frame);
    a.cube(Charcoal,center+V3{0,0,.075f},{.199f,.354f,.017f});
    a.cube(AnodizedTrim,center+V3{0,.20f,.067f},{.262f,.025f,.137f},frame);
    a.cube(CoolDiffuser,center+V3{0,.125f,.087f},{.123f,.029f,.011f},{.40f,.87f,.73f,1});
    for (int row=0;row<3;++row) for (int key=-1;key<=1;++key)
        a.cube(AnodizedTrim,center+V3{.049f*float(key),.035f-.057f*float(row),.09f},
            {.033f,.035f,.022f},{.76f,.81f,.82f,1});
    a.cube(AnodizedTrim,center+V3{0,-.139f,.087f},{.135f,.015f,.015f},frame);
}

inline void camera(Art& a,V3 anchor,Color frame) {
    a.cube(PressedSteel,anchor+V3{0,0,.023f},{.174f,.22f,.054f},frame);
    a.beam(AnodizedTrim,anchor,anchor+V3{0,.03f,.25f},.057f,.058f,frame);
    const V3 pivot=anchor+V3{0,.115f,.245f}, direction{0,-.31f,.95f};
    a.cube(Charcoal,pivot-V3{0,.047f,0},{.083f,.136f,.09f});
    a.beam(PressedSteel,pivot-direction*.14f,pivot+direction*.147f,.16f,.124f,{.82f,.83f,.77f,1});
    a.beam(Charcoal,pivot+direction*.143f,pivot+direction*.164f,.13f,.106f);
    a.beam(Glass,pivot+direction*.159f,pivot+direction*.18f,.077f,.066f,{.29f,.42f,.53f,1});
    const V3 shade=pivot+V3{0,.066f,.021f};
    a.beam(AnodizedTrim,shade-direction*.145f,shade+direction*.21f,.191f,.019f,frame);
}

// Louvered side-wall air intake with a deep backing, drip cap and end cheeks.
inline void intake(Art& a,float side,V3 wall,float length,Color trim) {
    const auto at=[&](float out,float up,float z){return wall+V3{side*out,up,z};};
    a.cube(Charcoal,at(.027f,0,0),{.063f,.846f,length});
    for (float end:{-1.f,1.f})
        a.cube(PressedSteel,at(.061f,0,end*(length-.052f)*.5f),{.128f,.884f,.058f},trim);
    for (int blade=-3;blade<=3;++blade)
        a.cube(Galvanized,at(.083f,.115f*float(blade),0),{.073f,.062f,length-.087f},trim);
    a.cube(AnodizedTrim,at(.085f,.437f,0),{.183f,.045f,length+.086f},trim);
    a.cube(PressedSteel,at(.065f,-.428f,0),{.139f,.042f,length+.038f},trim);
}

// Surface-mounted disconnect and conduit. Both runs terminate under the eave.
inline void serviceBox(Art& a,float side,V3 wall,float top,Color trim) {
    const auto at=[&](float out,float up,float z){return wall+V3{side*out,up,z};};
    for (float z:{-.17f,.17f}) {
        a.beam(Galvanized,at(.05f,.4f,z),at(.05f,top-wall.y,z),.045f,.045f,trim);
        for (float y:{.61f,top-wall.y-.29f})
            a.cube(AnodizedTrim,at(.042f,y,z),{.099f,.053f,.106f},trim);
    }
    a.cube(PressedSteel,at(.073f,0,0),{.152f,.917f,.69f},trim);
    a.cube(Charcoal,at(.151f,0,0),{.016f,.849f,.637f});
    a.cube(Galvanized,at(.162f,0,0),{.026f,.817f,.6f},{.69f,.72f,.68f,1});
    a.cube(Charcoal,at(.184f,0,.22f),{.037f,.16f,.042f});
    a.cube(SignYellow,at(.179f,.19f,-.05f),{.012f,.114f,.218f});
    a.cube(PressedSteel,at(.189f,.19f,-.05f),{.009f,.034f,.164f},trim);
}

} // namespace relay::scenery::service_detail
