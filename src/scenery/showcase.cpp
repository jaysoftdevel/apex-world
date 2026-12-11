#include "studio_lighting.hpp"
#include "materials.hpp"

#include <frontier/platform.hpp>

namespace relay {

WorldArt buildShowcase(gfx::Renderer& renderer) {
    using namespace scenery;
    constexpr Color paint{.72f,.81f,.23f,1}, steel{.24f,.28f,.31f,1};
    Art bay(renderer,paint);
    auto& environment=bay.art.environment;
    environment.sunIntensity=.0f;
    environment.shadowDistance=22.f;
    environment.ambientIntensity=.70f;
    environment.skyColor={.195f,.235f,.285f,1};
    environment.groundColor={.085f,.078f,.070f,1};
    environment.fogDensity=0.f;
    environment.bloomScale=.58f;
    environment.imageLightingWeight=.94f;
    environment.imageBackgroundWeight=0.f;

    const auto floor=bakeSurfaceMaps(renderer,384,.34f,[](float u,float v,uint32_t seed) {
        const float wear=tileNoise(u,v,17,11,5149u);
        const float grains=tileNoise(u,v,82,73,9631u);
        const float marks=tileNoise(u,v,95,13,2579u);
        const float value=.61f+.17f*wear+.08f*grains;
        const float height=.43f+.089f*wear+.060f*grains+.019f*random01(seed*859u);
        return SurfacePixel{{value*.96f,value,value*1.04f},height,.54f+.28f*wear+.16f*marks,.92f+.08f*grains};
    });
    bay.material(Ground,{.145f,.158f,.169f,1},.49f,false);
    bindFinish(bay,Ground,floor,4.2f,.33f,{47.f,.19f,.12f,.18f});
    auto& resin=bay.finish[Ground];
    resin.clearcoat=.48f;
    resin.clearcoatRoughness=.27f;
    resin.macroVariation=.23f;
    bay.cube(Ground,{0,-.17f,0},{31.f,.314f,35.f});

    const auto materials=rf::executableDirectory()/"assets"/"glassport"/"materials";
    bay.material(BoardConcrete,{.29f,.30f,.30f,1},.79f);
    bindFinish(bay,BoardConcrete,preparedFinish(bay,materials,"board-concrete",false,false,512).surface,2.4f,.42f);
    bay.material(PressedSteel,{.23f,.27f,.32f,1},.43f);
    bindFinish(bay,PressedSteel,preparedFinish(bay,materials,"pressed-steel",false,false,256).surface,1.75f,.36f);
    bay.finish[PressedSteel].metallic=.47f;
    bay.finish[PressedSteel].anisotropy=.28f;
    bay.material(Roof,{.052f,.066f,.078f,1},.82f);
    bay.cube(Roof,{0,5.55f,0},{31.f,.21f,35.f});
    for (const float side:{-1.f,1.f}) {
        bay.cube(BoardConcrete,{side*14.75f,1.32f,0},{.34f,2.64f,33.f});
        bay.cube(PressedSteel,{side*14.75f,4.08f,0},{.34f,2.86f,33.f});
        bay.cube(BoardConcrete,{0,1.28f,side*16.5f},{30.f,2.56f,.37f});
        bay.cube(PressedSteel,{0,4.05f,side*16.5f},{30.f,2.99f,.37f});
        bay.cube(Charcoal,{side*4.62f,-.006f,0},{.11f,.019f,25.f});
        bay.cube(RoadPaint,{side*2.85f,.002f,-.21f},{.081f,.012f,6.8f},{.78f,.76f,.54f,1});
        bay.cube(RoadPaint,{side*2.58f,.002f,3.24f},{.62f,.012f,.081f},{.78f,.76f,.54f,1});
        for (int rack=-2;rack<=2;++rack) {
            const float station=float(rack)*4.91f;
            bay.rounded(PressedSteel,{side*14.52f,2.60f,station},{.42f,5.18f,.48f},steel);
            bay.cube(AmberLamp,{side*14.28f,2.09f,station},{.041f,1.26f,.11f});
        }
    }

    for (int section=-2;section<=2;++section) {
        const float z=float(section)*4.82f-1.42f;
        bay.beam(PressedSteel,{-14.66f,5.05f,z},{14.66f,5.05f,z},.33f,.43f,steel);
        bay.cube(WeatheredMetal,{0,5.36f,z},{29.6f,.15f,.78f});
    }
    for (float x:{-9.2f,-2.86f,3.48f,9.82f}) {
        bay.rounded(Charcoal,{x,1.93f,-16.24f},{5.45f,3.79f,.14f});
        for (int slat=0;slat<17;++slat)
            bay.cube(PressedSteel,{x,.21f+float(slat)*.206f,-16.15f},{5.26f,.158f,.06f},steel);
        bay.cube(SignYellow,{x,.17f,-15.99f},{5.20f,.062f,.086f},{.60f,.62f,.58f,1});
        bay.cube(AmberLamp,{x,3.78f,-16.06f},{5.13f,.069f,.088f});
    }
    const std::array panels{
        StudioPanel{{-2.67f,4.22f,1.51f},.69f,2.69f,5450.f,490.f,3.62f,NeutralDiffuser,711020u},
        StudioPanel{{2.12f,4.14f,-1.77f},.53f,2.32f,7600.f,300.f,2.79f,CoolDiffuser},
        StudioPanel{{2.82f,4.61f,-7.12f},.83f,1.34f,2960.f,225.f,1.93f,WarmDiffuser},
        StudioPanel{{-5.22f,4.44f,6.94f},.48f,1.78f,4350.f,202.f,1.76f,NeutralDiffuser},
    };
    installStudioLights(bay,panels,{0,.77f,0},{.105f,.122f,.15f,1});
    bay.flush();
    bay.art.indexBatches();
    return std::move(bay.art);
}
}
