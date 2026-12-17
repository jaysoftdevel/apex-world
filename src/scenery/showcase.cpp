#include "studio_lighting.hpp"
#include "materials.hpp"

#include <frontier/platform.hpp>

namespace relay {

WorldArt buildShowcase(gfx::Renderer& renderer) {
    using namespace scenery;
    constexpr Color paint{.70f,.87f,.30f,1}, steel{.31f,.38f,.43f,1},
        bronze{.53f,.44f,.30f,1}, concrete{.61f,.67f,.68f,1};
    Art bay(renderer,paint);
    auto& environment=bay.art.environment;
    environment.sunIntensity=.0f;
    environment.shadowDistance=22.f;
    environment.ambientIntensity=.70f;
    environment.skyColor={.195f,.235f,.285f,1};
    environment.groundColor={.085f,.078f,.070f,1};
    environment.fogDensity=0.f;
    environment.atmosphere.enabled=false;
    environment.bloomScale=.43f;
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
    bay.cube(Ground,{0,-.175f,0},{31.f,.306f,33.f});

    const auto materials=rf::executableDirectory()/"assets"/"glassport"/"materials";
    bay.material(BoardConcrete,{.29f,.30f,.30f,1},.79f);
    bindFinish(bay,BoardConcrete,preparedFinish(bay,materials,"board-concrete",false,512).surface,2.4f,.42f);
    bay.material(PressedSteel,{.23f,.27f,.32f,1},.43f);
    bindFinish(bay,PressedSteel,preparedFinish(bay,materials,"pressed-steel",false,256).surface,1.75f,.36f);
    bay.finish[PressedSteel].metallic=.47f;
    bay.finish[PressedSteel].anisotropy=.28f;
    bay.material(Roof,{.109f,.144f,.166f,1},.74f);
    bay.material(AnodizedTrim,{.32f,.39f,.42f,1},.39f);
    bay.finish[AnodizedTrim].metallic=.62f;
    bay.material(Cement,{.28f,.32f,.34f,1},.46f,false);
    bindFinish(bay,Cement,floor,3.8f,.17f);
    bay.finish[Cement].clearcoat=.38f;
    bay.finish[Cement].clearcoatRoughness=.28f;
    bay.rounded(Cement,{0,-.051f,0},{7.26f,.091f,9.12f},{.70f,.78f,.79f,1});
    const Color floorLine{.57f,.72f,.37f,1};
    for (const float side:{-1.f,1.f}) {
        bay.rounded(AnodizedTrim,{side*3.59f,-.020f,0},{.071f,.031f,8.52f},steel);
        for (const float z:{-4.1f,4.1f}) {
            bay.cube(Accent,{side*3.34f,.002f,z},{.38f,.010f,.038f},floorLine);
            bay.cube(Accent,{side*3.53f,.002f,z-z*.041f},{.038f,.010f,.299f},floorLine);
        }
    }

    // The asymmetric gallery has a recessed display wall and a separate lounge wing.
    constexpr float rear=-13.05f, front=13.1f, ceiling=6.03f, half=13.24f;
    bay.cube(Roof,{0,ceiling+.10f,0},{2.f*half+.34f,.20f,front-rear+.20f});
    bay.cube(BoardConcrete,{0,ceiling*.50f,rear},{2.f*half,ceiling,.27f},concrete);
    bay.cube(Roof,{0,ceiling*.50f,front},{2.f*half,ceiling,.27f},steel);
    for (const float side:{-1.f,1.f}) {
        bay.cube(BoardConcrete,{side*half,ceiling*.50f,0},{.27f,ceiling,front-rear},concrete);
        bay.cube(PressedSteel,{side*(half-.15f),1.31f,-1.23f},{.084f,2.52f,15.10f},steel);
        bay.cube(AnodizedTrim,{side*(half-.211f),2.60f,-1.23f},{.090f,.066f,15.18f},steel);
        bay.cube(NeutralDiffuser,{side*(half-.26f),2.68f,-1.23f},{.070f,.046f,15.05f},
            side>0.f?Color{.75f,.91f,.93f,1}:Color{.83f,.86f,.72f,1});
    }

    bay.cube(PressedSteel,{2.32f,2.17f,rear+.19f},{14.65f,4.10f,.12f},steel);
    for (int section=0;section<7;++section) {
        const float x=-4.06f+float(section)*2.12f;
        bay.rounded(BoardConcrete,{x,1.93f,rear+.32f},{2.035f,3.40f,.151f},concrete);
        bay.cube(AnodizedTrim,{x+.98f,1.93f,rear+.425f},{.027f,3.42f,.061f},steel);
    }
    bay.cube(PressedSteel,{2.32f,4.09f,rear+.48f},{14.47f,.26f,.57f},steel);
    bay.cube(NeutralDiffuser,{2.32f,3.944f,rear+.52f},{14.15f,.031f,.27f},{.69f,.88f,.95f,1});
    bay.cube(AnodizedTrim,{2.32f,.32f,rear+.429f},{14.40f,.091f,.081f},steel);
    for (unsigned slat=0;slat<17;++slat) {
        const float x=-11.84f+float(slat)*.36f;
        bay.cube(AnodizedTrim,{x,2.09f,rear+.33f},{.099f,4.01f,.31f},bronze,.09f);
    }
    const auto banquette=V3{9.72f,0,-8.6f};
    bay.rounded(InteriorOak,banquette+V3{0,.23f,0},{3.74f,.46f,.90f},{.54f,.43f,.31f,1});
    bay.rounded(InteriorLinen,banquette+V3{0,.49f,.079f},{3.70f,.16f,.74f},{.43f,.48f,.50f,1});
    bay.rounded(InteriorLinen,banquette+V3{0,.77f,-.36f},{3.70f,.53f,.16f},{.48f,.51f,.54f,1});
    bay.cyl(AnodizedTrim,{8.38f,.36f,-7.12f},{.11f,.72f,.11f},bronze);
    bay.cyl(InteriorOak,{8.38f,.727f,-7.12f},{.89f,.093f,.68f},{.55f,.42f,.29f,1});
    const auto planter=V3{10.83f,0,-6.50f};
    bay.rounded(RusticatedStone,planter+V3{0,.29f,0},{.59f,.58f,.59f},concrete);
    for (unsigned stem=0;stem<6;++stem) {
        const float angle=2.f*rf::pi*float(stem)/6.f;
        const V3 branch=planter+V3{.21f*std::sin(angle),1.07f+.12f*float(stem%3u),.23f*std::cos(angle)};
        bay.beam(Timber,planter+V3{0,.52f,0},branch,.021f,.020f,{.40f,.47f,.24f,1});
        bay.bucket[HedgeLeaves].add(bay.crown,rf::compose(branch,Quat{},{.34f,.53f,.36f}),
            {.33f,.54f+.029f*float(stem),.25f,1});
    }
    for (const float side:{-1.f,1.f}) {
        bay.beam(PressedSteel,{side*7.9f,5.69f,rear+.28f},{side*4.85f,5.69f,front-.32f},.24f,.56f,steel);
        bay.beam(NeutralDiffuser,{side*7.9f,5.55f,rear+.28f},{side*4.85f,5.55f,front-.32f},.044f,.19f,
            {.77f,.87f,.89f,1});
    }
    const std::array panels{
        StudioPanel{{-2.67f,4.83f,1.48f},.48f,2.58f,5220.f,520.f,3.75f,NeutralDiffuser,711020u},
        StudioPanel{{2.55f,4.89f,-1.46f},.46f,2.49f,6070.f,417.f,3.19f,CoolDiffuser},
        StudioPanel{{2.82f,5.73f,-8.92f},1.88f,.39f,3700.f,315.f,2.19f,WarmDiffuser},
        StudioPanel{{-5.22f,5.72f,5.85f},.57f,1.74f,4490.f,293.f,1.82f,NeutralDiffuser},
    };
    installStudioLights(bay,panels,{0,.77f,0},{.105f,.122f,.15f,1});
    bay.flush();
    bay.art.indexBatches();
    return std::move(bay.art);
}
}
