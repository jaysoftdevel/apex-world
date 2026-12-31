#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace relay::grove {

// Distances are to the nearest point of the whole clump. Keep the two
// structural meshes when zoomed in or when inspecting untextured geometry.
inline float switchDistance(unsigned quality,float projectionScale) {
    constexpr std::array distances{375.f,455.f,565.f,685.f};
    return distances[std::min(3u,quality)]*std::clamp(projectionScale,.85f,1.8f);
}

struct Lod {
    float impostorDistance;
    float canopyScale;
};

// Keep the cards in the distance even at the widest FOV. The distance is
// measured to the tile's nearest edge, so trees beside the car always retain
// their branches. Leave the geometry slider alone for custom presets.
inline Lod lod(unsigned quality,float projectionScale,bool minimal,bool performance,float pressure) {
    const float full=switchDistance(quality,projectionScale);
    if (!minimal && !performance) return {full,1.f};
    const float load=std::clamp(pressure,0.f,1.f);
    const float reach=minimal?std::lerp(.72f,.60f,load):std::lerp(.85f,.73f,load);
    const float canopy=minimal?std::lerp(.73f,.56f,load):std::lerp(.88f,.75f,load);
    return {std::max(205.f,full*reach),canopy};
}

inline bool useImpostor(bool previous,float distance,float threshold,bool masked) {
    return masked && distance>threshold*(previous?.91f:1.04f);
}

// Integrate skylight through a unit crown over a cosine-weighted hemisphere.
// Rotational symmetry reduces the bake to height x radial distance. Only
// diffuse sky attenuation is stored, leaving sun, lamps and shadows dynamic.
class SkyBake {
    static constexpr int edge=32;
    std::array<float,edge*edge> sky_{};
public:
    SkyBake() {
        for (int j=0;j<edge;++j) for (int i=0;i<edge;++i) {
            const float x=float(i)/(edge-1)*1.6f;
            const float y=(float(j)/(edge-1)-.68f)/.37f;
            const float c=x*x+y*y-1.f;
            float light=0.f;
            for (int ray=0;ray<48;++ray) {
                const float r2=(float(ray)+.5f)/48.f;
                const float b=x*std::sqrt(r2)*std::cos(float(ray)*2.39996323f)+y*std::sqrt(1.f-r2);
                const float d=std::sqrt(std::max(0.f,b*b-c));
                const float path=std::max(0.f,d-b)-std::max(0.f,-d-b);
                light+=std::exp(-.87f*path);
            }
            sky_[j*edge+i]=.68f+.32f*(light/48.f);
        }
    }

    float sample(float radius,float height) const {
        const float u=std::clamp(radius/1.6f,0.f,1.f)*(edge-1);
        const float v=std::clamp(height,0.f,1.f)*(edge-1);
        const int x=std::min(int(u),edge-2),y=std::min(int(v),edge-2);
        const auto row=[&](int j) {
            return std::lerp(sky_[j*edge+x],sky_[j*edge+x+1],u-float(x));
        };
        return std::lerp(row(y),row(y+1),v-float(y));
    }
};

inline const SkyBake& sky() {
    static const SkyBake table;
    return table;
}

// Four vertical trim strips, horizontal padding and a repeating length.
inline float trimU(unsigned species,float across) {
    return (float(species)+.0625f+.875f*across)*.25f;
}
}
