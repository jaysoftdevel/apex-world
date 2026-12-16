#include "metro.hpp"

#include <cmath>

namespace relay::scenery {
namespace {
unsigned char channel(float value) { return static_cast<unsigned char>(std::lround(255.f*rf::clamp(value))); }

template<class Sample>
gfx::TextureId texture(Art& art,Sample sample,bool srgb=true) {
    constexpr int edge=256;
    std::vector<unsigned char> data(std::size_t(edge)*edge*4u);
    for (int y=0;y<edge;++y) for (int x=0;x<edge;++x) {
        const auto color=sample((float(x)+.5f)/edge,(float(y)+.5f)/edge,unsigned(y*edge+x));
        const auto offset=std::size_t(y*edge+x)*4u;
        data[offset]=channel(color.r);
        data[offset+1u]=channel(color.g);
        data[offset+2u]=channel(color.b);
        data[offset+3u]=255u;
    }
    const auto id=art.uploadToRenderer([&](auto& renderer) { return renderer.createTexture(edge,edge,data,srgb); });
    art.art.preparedTextures.push_back(id);
    return id;
}
}

void metroMaterials(Art& art) {
    art.material(MetroBallast,{1,1,1,1},.94f);
    art.finish[MetroBallast].albedoTexture=texture(art,[](float u,float v,unsigned pixel) {
        const float angular=pattern(u,v,73,481u)*.37f+random01(pixel+58u)*.23f;
        const float field=pattern(u,v,12,919u)*.15f;
        const float sleeper=1.f-smooth((std::abs(std::remainder(v*4.f,1.f))-.133f)*45.f);
        const float tone=rf::mix(.25f+angular+field,.31f+.13f*pattern(u,v,40,331u),sleeper);
        return Color{tone,tone*.94f,tone*.84f,1};
    });
    art.material(MetroRail,{.55f,.52f,.49f,1},.34f);
    art.finish[MetroRail].metallic=.81f;

    art.material(MetroConcrete,{.93f,.94f,.94f,1},.84f);
    art.finish[MetroConcrete].albedoTexture=texture(art,[](float u,float v,unsigned pixel) {
        const float form=1.f-smooth(std::abs(std::remainder(v*4.f,1.f))*47.f);
        const float pore=pattern(u,v,56,5369u)*.10f+random01(pixel+996u)*.045f;
        const float damp=.11f*pattern(u*2.f,v,8,1211u);
        const float value=.60f+pore-damp-.14f*form;
        return Color{value*.99f,value*.98f,value*.94f,1};
    });

    art.material(MetroTile,{1,1,1,1},.46f);
    art.finish[MetroTile].albedoTexture=texture(art,[](float u,float v,unsigned pixel) {
        const float seam=std::min(std::abs(std::remainder(u*8.f,1.f)),
            std::abs(std::remainder(v*8.f,1.f)));
        const float tile=smooth(seam*22.f);
        const float glazed=.86f+random01(unsigned(u*8.f)*557u+unsigned(v*8.f)*43u)*.095f;
        const float value=rf::mix(.34f,glazed,tile)+.035f*random01(pixel+331u);
        return Color{value*.95f,value,value*.98f,1};
    });

    art.material(MetroSteel,{.87f,.90f,.93f,1},.27f);
    art.finish[MetroSteel].metallic=.93f;
    art.finish[MetroSteel].albedoTexture=texture(art,[](float u,float v,unsigned pixel) {
        const float grain=.095f*pattern(u,v*16.f,15,373u)+.038f*random01(pixel+53u);
        const float roll=std::cos(v*12.f*rf::pi);
        const float value=.62f+grain+.052f*roll;
        return Color{value*.97f,value,value*1.022f,1};
    });
    art.finish[MetroSteel].normalTexture=texture(art,[](float,float v,unsigned pixel) {
        const float streak=.070f*std::sin(v*12.f*rf::pi)+.011f*(random01(pixel+741u)*2.f-1.f);
        return Color{.5f,.5f+streak,1.f-streak*streak,1};
    },false);

    art.material(MetroGlass,{.20f,.30f,.37f,1},.21f,false);
    art.finish[MetroGlass].metallic=.26f;
    art.finish[MetroGlass].emissive={.11f,.095f,.075f,1};
    art.material(MetroLamp,{.91f,.92f,.86f,1},.25f,false);
    art.finish[MetroLamp].emissive={2.2f,2.1f,1.76f,1};
}
}
