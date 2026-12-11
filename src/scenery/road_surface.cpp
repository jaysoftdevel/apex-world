#include "road_surface.hpp"
#include "art.hpp"

namespace relay::scenery {

V3 asphaltUV(V3 p) {
    // Aggregate has an affine world projection. Both sides of a clipped or
    // tessellated edge interpolate the same UV, even with other vertex spacing.
    constexpr float along=.917f/asphaltTileMetres,across=.399f/asphaltTileMetres;
    return {p.x*along+p.z*across,0.f,p.z*along-p.x*across};
}

float asphaltWeather(float x,float z,uint32_t seed) {
    const int column=int(std::floor(x)),row=int(std::floor(z));
    const float u=smooth(x-float(column)),v=smooth(z-float(row));
    const auto sample=[seed](int a,int b) {
        return random01(seed+uint32_t(a)*713381u+uint32_t(b)*1281691u);
    };
    return rf::mix(rf::mix(sample(column,row),sample(column+1,row),u),
                   rf::mix(sample(column,row+1),sample(column+1,row+1),u),v);
}

float asphaltTireWear(float laneOffset,float laneWidth) {
    const float lateral=std::abs(std::remainder(laneOffset,laneWidth));
    // Include the traffic-polished lane between the two more visible tire paths.
    return .35f+.65f*(1.f-smooth(std::abs(lateral-.77f)/.91f));
}

Color asphaltFinish(V3 p,float wear,float shoulder,float rural) {
    // Broad age gradients, small resurfacings and lane wear are fixed in the world,
    // so the scanned aggregate can repeat independently of visible repairs.
    const float age=asphaltWeather((p.x+.28f*p.z)*.009f,(p.z-.13f*p.x)*.012f,33547u);
    const float binder=asphaltWeather((p.x-.51f*p.z)*.053f,(p.z+.27f*p.x)*.044f,61231u);
    const float repairs=asphaltWeather((p.x+.32f*p.z)*.037f,(p.z-.21f*p.x)*.095f,51791u);
    const float patch=smooth((.70f*repairs+.30f*age-.61f)/.19f);
    const float seam=4.f*patch*(1.f-patch);
    const float dust=shoulder*(.31f+.46f*rural)*(.43f+.57f*binder);
    const float polished=wear*(.61f+.39f*binder)*(1.f-.65f*patch);
    const float fade=(age-.5f)*.18f+(binder-.5f)*.058f;
    const float lightness=1.f+fade-.16f*patch-.017f*seam-.113f*polished-.034f*shoulder;
    return {lightness+.082f*dust,
            lightness*(.994f+.010f*patch)+.038f*dust,
            lightness*(.982f+.021f*patch)-.018f*dust,1.f};
}

} // namespace relay::scenery
