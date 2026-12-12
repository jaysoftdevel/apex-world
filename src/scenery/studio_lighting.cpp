#include "studio_lighting.hpp"

#include <cmath>

namespace relay::scenery {

void installStudioLights(Art& art,std::span<const StudioPanel> panels,V3 reflectionOrigin,Color roomBounce) {
    std::vector<Color> colors;
    colors.reserve(panels.size());
    for (const auto& panel:panels) {
        const auto color=gfx::lightColorTemperature(panel.kelvin);
        colors.push_back(color);
        const V3 aperture{panel.halfWidth*2.f,.041f,panel.halfLength*2.f};
        art.cube(PressedSteel,panel.position+V3{0,.073f,0},aperture+V3{.11f,.115f,.11f});
        art.cube(panel.diffuser,panel.position,aperture);
        auto light=gfx::spotLightLumens(panel.position-V3{0,.032f,0},{0,-1,0},panel.lumens,21.f,.42f,1.08f,color);
        light.sourceRadiusMetres=.12f;
        light.sourceSpan={panel.halfWidth,0,0};
        light.sourceCrossSpan={0,0,panel.halfLength};
        light.shadowId=panel.shadowId;
        light.castShadow=panel.shadowId!=0;
        light.shadowStrength=.89f;
        light.contactShadowReach=0.f;
        light.fogScattering=.18f;
        art.art.lights.push_back(light);
    }

    // Bake the same diffusers into the indirect lighting image so clearcoat
    // sees their shape beyond the frame, including on the native D3D12 backend.
    constexpr int width=256,height=128;
    std::vector<float> radiance(std::size_t(width)*height*3);
    for (int y=0;y<height;++y) {
        const float elevation=rf::pi*(.5f-(float(y)+.5f)/float(height));
        const float up=std::sin(elevation),horizontal=std::cos(elevation);
        for (int x=0;x<width;++x) {
            const float azimuth=2.f*rf::pi*((float(x)+.5f)/float(width)-.5f);
            const V3 direction{horizontal*std::cos(azimuth),up,horizontal*std::sin(azimuth)};
            const float bounce=rf::mix(.34f,1.f,smooth((up+.20f)*1.5f));
            V3 value{roomBounce.r*bounce,roomBounce.g*bounce,roomBounce.b*bounce};
            if (up>.04f) for (std::size_t i=0;i<panels.size();++i) {
                const auto& panel=panels[i];
                const auto hit=reflectionOrigin+direction*((panel.position.y-reflectionOrigin.y)/up);
                const float edge=std::max(std::abs(hit.x-panel.position.x)/panel.halfWidth,
                                          std::abs(hit.z-panel.position.z)/panel.halfLength);
                // The acrylic diffuser rolls off toward the frame. Model the
                // soft shoulder inside the light's silhouette on glossy panels.
                const float coverage=1.f-smooth((edge-.78f)/.32f);
                const float diffuser=rf::mix(1.f,.46f,smooth((edge-.58f)/.50f));
                const auto color=colors[i];
                const float reflectedRadiance=panel.radiance/(1.f+.11f*panel.radiance);
                value+=V3{color.r,color.g,color.b}*(coverage*diffuser*reflectedRadiance);
            }
            const auto offset=(std::size_t(y)*width+x)*3;
            radiance[offset]=value.x;
            radiance[offset+1]=value.y;
            radiance[offset+2]=value.z;
        }
    }
    art.art.environment.image=art.uploadToRenderer([&](gfx::Renderer& renderer) {
        return renderer.createEnvironment(width,height,radiance,1.38f);
    });
}

}
