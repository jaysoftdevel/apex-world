#include "facilities.hpp"
#include "props.hpp"
#include "materials.hpp"

#include <cstdio>
#include <frontier/platform.hpp>

namespace relay::scenery {

void serviceModule(Art& a,V3 origin,Color paint) {
    const Color raw{.76f,.71f,.61f,1};
    a.rounded(Cement,origin+V3{0,.117f,0},{2.16f,.23f,1.05f},{.70f,.65f,.58f,1});
    a.rounded(WeatheredMetal,origin+V3{.27f,.77f,-.05f},{1.43f,1.10f,.76f},paint);
    a.rounded(Charcoal,origin+V3{.27f,.79f,.352f},{1.31f,.93f,.079f},{.73f,.69f,.61f,1});
    for (int grille=0;grille<8;++grille) {
        const V3 lip=origin+V3{.088f,.409f+float(grille)*.092f,.405f};
        a.cube(Steel,lip,{.83f,.043f,.063f},raw);
    }
    a.rounded(WeatheredMetal,origin+V3{.735f,.83f,.426f},{.26f,.49f,.147f},paint);
    a.rounded(Charcoal,origin+V3{.735f,.93f,.506f},{.181f,.17f,.032f});
    a.cube(BlueLamp,origin+V3{.737f,.937f,.527f},{.126f,.074f,.019f},{.60f,.77f,.73f,1});
    for (int x=0;x<3;++x)
        a.cube(Accent,origin+V3{.673f+.061f*float(x),.77f,.519f},{.028f,.032f,.031f},raw);
    a.pipe(Steel,std::array{origin+V3{-.585f,.266f,.25f},origin+V3{-.585f,1.21f,.25f},
        origin+V3{-.51f,1.31f,.207f},origin+V3{-.303f,1.31f,.107f}},.089f,raw);
    a.pipe(WeatheredMetal,std::array{origin+V3{-.87f,.24f,.16f},origin+V3{-.87f,1.98f,.16f},
        origin+V3{-.80f,2.09f,.14f},origin+V3{-.57f,2.15f,.09f},
        origin+V3{-.48f,2.25f,.07f},origin+V3{-.48f,2.57f,.07f}},.103f,paint);
    for (const float height:{.31f,.52f,1.19f,1.93f,2.43f})
        a.cyl(Steel,origin+V3{-.87f+(height>2.1f?.39f:0.f),height,height>2.1f?.07f:.16f},
            {.24f,.073f,.24f},raw);
    const V3 valve=origin+V3{-.87f,.93f,.31f};
    std::array<V3,17> wheel;
    for (unsigned i=0;i<wheel.size();++i) {
        const float angle=float(i)*2.f*rf::pi/float(wheel.size()-1);
        wheel[i]=valve+V3{std::cos(angle)*.157f,std::sin(angle)*.157f,.05f};
    }
    a.pipe(Vermilion,wheel,.020f,{.79f,.69f,.58f,1});
    a.beam(Steel,valve-V3{.138f,0,-.05f},valve+V3{.138f,0,.05f},.034f,.032f,raw);
    a.beam(Steel,valve-V3{0,.138f,-.05f},valve+V3{0,.138f,.05f},.034f,.032f,raw);
}
void ventSteam(Art& a,V3 outlet,float size) {
    gfx::FogVolume plume;
    plume.position=outlet+V3{0,size*.96f,0};
    plume.halfExtent={size*.72f,size,size*.72f};
    plume.albedo={.79f,.85f,.88f,1};
    plume.density=.115f/size;
    plume.noiseScale=1.43f/size;
    plume.anisotropy=.41f;
    plume.velocity={.18f,.62f,.07f};
    a.art.plumes.push_back(plume);
}
void garageEquipment(Art& a,bool bodyShop) {
    const Color equipment=bodyShop?Color{.34f,.78f,.98f,1}:Color{.89f,.45f,.24f,1};
    const Color satin{.61f,.69f,.75f,1},rubber{.21f,.24f,.27f,1},safety{.94f,.75f,.30f,1};
    // Two floor-mounted service bays leave the foreground inspection pad open.
    for (const float x:{-1.6f,11.6f}) {
        const V3 bay{x,0,-8.25f};
        for (const float side:{-1.f,1.f}) {
            const V3 post=bay+V3{side*1.65f,0,0};
            a.rounded(Steel,post+V3{0,.070f,0},{.52f,.14f,.58f},satin);
            a.rounded(Accent,post+V3{0,1.58f,0},{.247f,3.04f,.31f},equipment);
            a.cube(Charcoal,post+V3{0,1.67f,.163f},{.16f,2.39f,.026f},satin);
            a.cube(WeatheredMetal,post+V3{0,.54f,.194f},{.209f,.36f,.123f},satin);
            for (float end:{-1.f,1.f}) {
                const auto arm=post+V3{0,.38f,end*.18f};
                const auto knee=arm+V3{-side*.78f,0,end*.40f};
                const auto pad=knee+V3{-side*.39f,.012f,end*.47f};
                a.beam(Steel,arm,knee,.135f,.105f,safety);
                a.beam(WeatheredMetal,knee,pad,.102f,.079f,satin);
                a.cyl(Charcoal,pad+V3{0,.055f,0},{.17f,.064f,.17f},rubber);
            }
            a.rounded(Charcoal,post+V3{side*.21f,1.07f,.04f},{.18f,.39f,.25f},satin);
            a.cube(Glow,post+V3{side*.21f,1.13f,.176f},{.060f,.039f,.013f},{.53f,.88f,.95f,1});
        }
        a.cube(Steel,bay+V3{0,3.08f,0},{3.47f,.18f,.24f},satin);
        a.cube(Glow,bay+V3{0,2.96f,.03f},{2.85f,.045f,.083f},{.79f,.89f,1,1});
        for (float side:{-1.f,1.f})
            a.cube(Accent,bay+V3{side*1.45f,.006f,1.49f},{.10f,.008f,2.60f},safety);
    }

    const V3 rack{7.f,0,-5.80f};
    for (float side:{-1.f,1.f}) for (float end:{-1.f,1.f})
        a.cube(Steel,rack+V3{side*1.06f,1.07f,end*.39f},{.077f,2.14f,.077f},satin);
    for (float level:{.45f,1.14f,1.83f}) {
        a.cube(WeatheredMetal,rack+V3{0,level-.24f,0},{2.16f,.072f,.87f},satin);
        for (int i=0;i<4;++i) {
            const V3 wheel=rack+V3{-.79f+float(i)*.52f,level,.052f};
            const Quat upright{.7071068f,0,0,.7071068f};
            a.bucket[Charcoal].add(a.cylinder,rf::compose(wheel,upright,{.456f,.267f,.456f}),rubber);
            a.bucket[Steel].add(a.cylinder,rf::compose(wheel+V3{0,0,.141f},upright,{.31f,.031f,.31f}),satin);
            a.bucket[Charcoal].add(a.cylinder,rf::compose(wheel+V3{0,0,.159f},upright,{.12f,.012f,.12f}),rubber);
            for (int bolt=0;bolt<5;++bolt) {
                const float angle=float(bolt)*2*rf::pi/5.f;
                const V3 center=wheel+V3{.072f*std::cos(angle),.072f*std::sin(angle),.170f};
                a.rounded(WeatheredMetal,center,{.019f,.019f,.013f},satin);
            }
        }
    }

    const V3 balancer{4.68f,0,-5.94f};
    a.rounded(Accent,balancer+V3{0,.53f,0},{.68f,.96f,.66f},equipment);
    a.rounded(Charcoal,balancer+V3{0,1.03f,0},{.72f,.13f,.70f},rubber);
    a.rounded(Charcoal,balancer+V3{0,1.32f,-.21f},{.43f,.31f,.091f},satin,-.12f);
    a.rounded(Glow,balancer+V3{0,1.36f,-.155f},{.25f,.095f,.020f},{.42f,.80f,.90f,1},-.12f);
    a.beam(Steel,balancer+V3{.32f,.92f,0},balancer+V3{.77f,.92f,0},.081f,.081f,satin);
    a.cyl(Charcoal,balancer+V3{.76f,.15f,.01f},{.67f,.21f,.67f},rubber);
    a.cyl(WeatheredMetal,balancer+V3{.76f,.27f,.01f},{.46f,.047f,.46f},satin);
    const V3 cart{3.28f,0,-7.22f};
    a.rounded(Charcoal,cart+V3{0,.17f,0},{.84f,.080f,.51f},rubber);
    a.rounded(Accent,cart+V3{0,.60f,0},{.79f,.75f,.48f},equipment);
    for (const float x:{-.32f,.32f}) for (const float z:{-.18f,.18f})
        a.cyl(Charcoal,cart+V3{x,.08f,z},{.13f,.11f,.13f},rubber);
    for (unsigned drawer=0;drawer<5;++drawer) {
        const V3 face=cart+V3{0,.32f+.138f*float(drawer),.251f};
        a.rounded(WeatheredMetal,face,{.72f,.106f,.032f},satin);
        a.rounded(Steel,face+V3{0,.015f,.025f},{.38f,.017f,.037f});
    }
    a.beam(Steel,cart+V3{-.37f,.99f,0},cart+V3{.37f,.99f,0},.042f,.042f,satin);

    const V3 station{14.6f,0,-7.3f};
    a.cube(WeatheredMetal,station+V3{0,1.23f,-.31f},{2.28f,2.36f,.093f},satin);
    a.cube(Charcoal,station+V3{0,.99f,0},{2.34f,.09f,.77f},rubber);
    for (const float x:{-.96f,.96f})
        a.cube(Steel,station+V3{x,.47f,0},{.13f,.94f,.65f},satin);
    if (bodyShop) {
        for (const float y:{1.40f,1.94f}) for (const float side:{-1.f,1.f}) {
            const V3 mount=station+V3{side*.56f,y,-.211f};
            a.beam(Steel,mount-V3{.36f,.09f,0},mount+V3{.32f,-.09f,0},.049f,.043f,satin);
            a.rounded(Accent,mount+V3{0,.067f,.136f},{.96f,.30f,.24f},colored(equipment,.89f+side*.13f),side*.16f);
            a.rounded(Charcoal,mount+V3{0,.042f,.266f},{.57f,.081f,.031f},rubber);
        }
    } else {
        for (int i=0;i<6;++i) {
            const V3 hook=station+V3{-.87f+float(i)*.34f,1.91f,-.216f};
            a.beam(Steel,hook,hook-V3{0,.48f,.014f},.068f,.061f,satin);
            a.beam(WeatheredMetal,hook,hook-V3{0,.63f,-.013f},.024f,.024f);
            std::array<V3,34> spring{};
            for (unsigned j=0;j<spring.size();++j) {
                const float t=float(j)/float(spring.size()-1),angle=t*rf::pi*8.f;
                spring[j]=hook+V3{.071f*std::cos(angle),-.09f-.30f*t,.071f*std::sin(angle)+.020f};
            }
            a.pipe(Accent,spring,.0125f,equipment);
        }
    }

    const V3 compressor{12.95f,0,-5.80f};
    const Quat crosswise{0,0,.7071068f,.7071068f};
    a.bucket[Accent].add(a.cylinder,rf::compose(compressor+V3{0,.29f,0},crosswise,{.42f,.96f,.42f}),equipment);
    for (float x:{-.42f,.42f})
        a.rounded(Accent,compressor+V3{x,.29f,0},{.22f,.415f,.413f},equipment);
    a.rounded(Charcoal,compressor+V3{0,.54f,0},{.52f,.16f,.31f},rubber);
    a.rounded(WeatheredMetal,compressor+V3{.12f,.69f,-.025f},{.28f,.22f,.23f},satin);
    a.pipe(Steel,std::array{compressor+V3{.29f,.70f,.06f},compressor+V3{.46f,.69f,.061f},
        compressor+V3{.47f,.37f,.09f}},.024f,satin);
    a.pipe(Accent,std::array{compressor+V3{.48f,.29f,.14f},compressor+V3{.59f,.04f,.38f},
        compressor+V3{.43f,.041f,.83f},compressor+V3{.10f,.042f,.94f},compressor+V3{-.27f,.047f,.77f}},.015f,safety);
}
void performanceGarageFixtures(Art& a) {
    for (float z:{-14.97f,14.97f}) {
        const float front=z<0?1.f:-1.f;
        a.cube(Cement,{0,1.38f,z},{48,2.76f,.63f},{.47f,.51f,.54f,1});
        for (int i=-4;i<=4;++i) {
            const float x=float(i)*3.95f;
            a.cube(WeatheredMetal,{x,1.28f,z+front*.30f},{2.92f,2.56f,.063f},{.39f,.48f,.55f,1});
            a.cube(Charcoal,{x,1.23f,z+front*.342f},{2.74f,2.31f,.029f},{.51f,.54f,.56f,1});
            for (int slot=0;slot<15;++slot)
                a.cube(WeatheredMetal,{x,.24f+float(slot)*.143f,z+front*.368f},{2.73f,.083f,.028f},{.54f,.59f,.61f,1});
            a.cube(WeatheredMetal,{x,3.2f,z+front*.296f},{3.11f,.55f,.41f},{.63f,.69f,.70f,1});
            a.cube(Glow,{x,3.03f,z+front*.54f},{2.68f,.072f,.103f},{.66f,.74f,.89f,1});
        }
    }
    for (const float x:{-11.4f,-7.f,-2.9f,2.2f,7.36f,11.3f}) {
        a.cube(Charcoal,{x,4.9f,0},{.18f,.39f,19.5f},{.39f,.45f,.48f,1});
        a.cube(WeatheredMetal,{x,5.12f,0},{.66f,.115f,19.5f},{.58f,.70f,.79f,1});
        for (float z=-7.6f;z<8.f;z+=3.8f) {
            const V3 c{x,4.80f,z};
            a.cube(WeatheredMetal,c,{.83f,.11f,1.45f},{.55f,.62f,.68f,1});
            for (float side:{-.23f,.23f})
                a.cube(Glow,c+V3{side,-.061f,0},{.165f,.036f,1.20f},{.76f,.83f,.96f,1});
        }
    }
    for (const float z:{-5.4f,5.4f}) {
        a.cube(WeatheredMetal,{0,-.041f,z},{13.6f,.028f,.16f},{.71f,.75f,.76f,1});
        for (int i=-30;i<=30;++i)
            a.cube(Tar,{float(i)*.218f,-.024f,z},{.017f,.003f,.12f},{.28f,.30f,.32f,1});
    }
    for (int x=-3;x<=3;++x) {
        for (int z=-3;z<=3;++z) {
            const float n=random01(unsigned((x+3)*11+z+3)+312u);
            const V3 p{float(x)*3.65f,-.041f,float(z)*3.84f};
            a.cube(Paving,p,{3.636f,.013f,3.821f},colored({.42f,.47f,.54f,1},.87f+n*.25f));
        }
    }
    const V3 sign{4.75f,3.83f,-14.61f};
    a.cube(Charcoal,sign,{7.4f,.91f,.101f},{.57f,.62f,.62f,1});
    lettering(a,White,"PERFORMANCE LAB",sign+V3{0,0,.059f},{1,0,0},{0,1,0},.081f,{.88f,.92f,.86f,1});
    a.cube(Accent,sign+V3{-3.36f,0,.064f},{.081f,.62f,.038f},{.69f,.72f,.46f,1});
    for (const float z:{-8.8f,-7.55f,-6.29f}) {
        a.rounded(WeatheredMetal,{9.5f,.66f,z},{.81f,1.26f,1.13f},{.53f,.49f,.42f,1});
        for (int drawer=0;drawer<7;++drawer) {
            const float y=.43f+float(drawer)*.102f;
            a.cube(Charcoal,{9.066f,y,z},{.037f,.085f,1.06f},{.50f,.53f,.56f,1});
            a.cube(Steel,{9.033f,y+.014f,z},{.023f,.015f,.37f},{.71f,.74f,.78f,1});
        }
    }
    for (const float x:{-8.5f,7.9f}) {
        const V3 bench{x,.92f,-8.72f};
        a.cube(WeatheredMetal,bench,{2.57f,.105f,.87f},{.61f,.68f,.71f,1});
        for (float side:{-1.f,1.f}) {
            a.cube(Steel,bench+V3{side*1.09f,-.45f,.29f},{.094f,.91f,.11f},{.55f,.63f,.66f,1});
            a.cube(Steel,bench+V3{side*1.09f,-.45f,-.29f},{.094f,.91f,.11f},{.55f,.63f,.66f,1});
        }
        a.cube(Charcoal,bench+V3{0,-.25f,0},{2.27f,.052f,.72f},{.56f,.57f,.58f,1});
        a.cube(WeatheredMetal,bench+V3{0,.73f,-.37f},{2.54f,1.28f,.081f},{.36f,.41f,.45f,1});
        a.cube(Glow,bench+V3{0,1.34f,-.27f},{2.26f,.038f,.098f},{.67f,.76f,.82f,1});
        for (int bin=-3;bin<=3;++bin) {
            const V3 tray=bench+V3{float(bin)*.297f,.105f,-.23f};
            a.rounded(bin%3==0?Accent:Steel,tray,{.245f,.116f,.28f},{.62f,.67f,.68f,1});
            a.cube(Charcoal,tray+V3{0,.06f,0},{.190f,.015f,.209f},{.57f,.61f,.64f,1});
        }
    }
    const Color serviceGreen{.68f,.76f,.56f,1};
    for (const float x:{-5.65f,8.26f}) {
        serviceModule(a,{x,0,-7.3f},serviceGreen);
        a.rounded(Charcoal,{x,3.55f,-7.46f},{2.08f,.43f,.34f},{.70f,.72f,.66f,1});
        a.cube(Glow,{x,3.35f,-7.39f},{1.63f,.065f,.19f},{.82f,.75f,.61f,1});
        auto workLight=gfx::spotLightLumens({x,3.29f,-7.34f},{0,-.97f,.24f},1350.f,8.f,.37f,.68f,
            gfx::lightColorTemperature(3350.f));
        workLight.sourceRadiusMetres=.16f;
        a.art.lights.push_back(workLight);
        for (float side:{-1.f,1.f}) {
            const float post=x+side*1.35f;
            a.cube(WeatheredMetal,{post,2.11f,-7.76f},{.142f,4.22f,.18f},serviceGreen);
            a.beam(Steel,{post,.28f,-7.55f},{post,1.14f,-7.76f},.067f,.079f,serviceGreen);
        }
    }
    for (const float z:{-7.6f,-7.94f}) {
        a.pipe(WeatheredMetal,std::array{V3{-14.f,2.81f,z},V3{-10.4f,2.81f,z},V3{-10.16f,3.f,z},
            V3{12.6f,3.f,z},V3{12.89f,3.22f,z},V3{12.89f,4.91f,z}},.081f,{.80f,.69f,.52f,1});
        for (int bracket=-5;bracket<=5;++bracket)
            a.cube(WeatheredMetal,{float(bracket)*1.9f,3.f,z},{.074f,.236f,.235f},serviceGreen);
    }
    for (float z:{-1.65f,1.65f}) {
        a.rounded(WeatheredMetal,{1.12f,.049f,z},{4.93f,.091f,.104f},{.83f,.77f,.58f,1});
        for (float x:{-.49f,2.78f})
            a.cube(Glow,{x,.10f,z},{.38f,.019f,.026f},{.74f,.81f,.87f,1});
    }
    const Color shutter{.57f,.61f,.61f,1};
    for (const float z:{-6.15f,1.2f,8.55f}) {
        a.rounded(Cement,{24.03f,2.0f,z},{.52f,4.48f,6.3f},{.64f,.64f,.59f,1});
        a.cube(Charcoal,{23.712f,1.91f,z},{.183f,3.78f,5.97f},shutter);
        for (int slat=0;slat<16;++slat) {
            const V3 lip{23.605f,.183f+float(slat)*.228f,z};
            a.rounded(WeatheredMetal,lip,{.061f,.205f,5.75f},colored(shutter,.91f+.09f*float(slat%3)));
        }
        for (float side:{-1.f,1.f}) {
            const float offset=z+side*2.95f;
            a.beam(Steel,{23.52f,.12f,offset},{23.52f,3.77f,offset},.164f,.146f,shutter);
            for (float y:{.21f,.52f,.83f})
                a.cube(Accent,{23.42f,y,offset},{.039f,.073f,.147f},{.79f,.70f,.40f,1});
        }
        const V3 board{23.71f,4.21f,z};
        a.cube(Charcoal,board,{.124f,.45f,3.71f});
        lettering(a,White,z>4.f?"PARCELS":z<0.f?"WORKSHOP":"DYNAMOMETER",board+V3{-.071f,0,0},
            {0,0,1},{0,1,0},.044f,{.73f,.76f,.73f,1});
        a.cube(Glow,board+V3{-.267f,-.39f,0},{.13f,.061f,4.64f},{.76f,.83f,.94f,1});
    }
    ventSteam(a,{7.78f,2.46f,-7.18f},.74f);
    garageEquipment(a,false);
}

} // namespace relay::scenery

namespace relay {

using namespace scenery;

WorldArt buildShowroom(gfx::Renderer& renderer,Facility facility) {
    const auto& site=cityLayout().facility(facility);
    const unsigned tier=unsigned(site.tier());
    Art a(renderer,{.74f,.79f,.72f,1});
    auto& env=a.art.environment;
    env.sunIntensity=.32f;
    env.sunDirection=rf::normalized(V3{.33f,.76f,.52f});
    env.skyColor={.49f,.55f,.63f,1};
    env.groundColor={.32f,.30f,.29f,1};
    env.ambientIntensity=.58f;
    env.fogDensity=0.f;
    env.atmosphere.enabled=false;
    env.bloomScale=.54f;
    const bool luxury=site.tier()>=DealerTier::Premium;
    const auto finishRoot=rf::executableDirectory()/"assets"/"glassport"/"materials";
    const auto bind=[&](Finish slot,const char* name,Color color,float roughness,float span) {
        a.material(slot,color,roughness);
        bindFinish(a,slot,preparedFinish(a,finishRoot,name,false,false,256).surface,span,.36f);
    };
    if (tier==0) {
        bind(BoardConcrete,"board-concrete",{.64f,.66f,.66f,1},.85f,1.83f);
        bind(LimeRender,"lime-render",{.69f,.70f,.68f,1},.88f,1.30f);
        bind(PressedSteel,"pressed-steel",{.63f,.67f,.69f,1},.62f,1.2f);
    } else if (tier==1) {
        bind(InteriorAcoustic,"acoustic-panels",{.67f,.72f,.73f,1},.89f,1.15f);
        bind(InteriorPlaster,"painted-room",{.78f,.79f,.74f,1},.84f,1.36f);
    } else if (tier==2) {
        bind(InteriorOak,"parquet",{.48f,.33f,.23f,1},.56f,.92f);
        bind(InteriorLinen,"curtain-linen",{.76f,.71f,.65f,1},.81f,.64f);
    } else {
        bind(RusticatedStone,"rusticated-stone",{.49f,.52f,.56f,1},.55f,.81f);
        bind(AnodizedTrim,"pitted-galvanized",{.60f,.53f,.40f,1},.30f,.62f);
        a.finish[AnodizedTrim].metallic=.74f;
    }
    const auto floor=bakeSurfaceMaps(renderer,256,.44f,[tier,luxury](float u,float v,uint32_t seed) {
        const float matrix=tileNoise(u,v,23,29,3591u);
        const float grains=tileNoise(u,v,116,103,4319u);
        const float stone=smooth((grains-.57f)*4.7f);
        const float mottling=tileNoise(u,v,9,13,7211u);
        const float veins=std::abs(std::sin(rf::pi*(u*5.f-v*3.f+mottling*.65f)));
        const float vein=(1.f-smooth((veins-.024f)*7.5f))*(.45f+.55f*matrix);
        const float pores=(1.f-smooth((grains-.21f)*3.9f))*smooth((matrix-.45f)*4.5f);
        const float closer=.73f+.125f*matrix-.073f*mottling;
        const float shade=luxury?closer+.11f*stone-(tier==3?.155f:.065f)*vein:
            closer+.063f*stone-.13f*pores;
        const float height=.36f+.13f*matrix+.10f*stone+.018f*(random01(seed*16487u)-.5f)-.07f*pores;
        const float rough=luxury?.74f+.22f*matrix-.129f*stone+.059f*vein:
            .80f+.13f*matrix-.041f*stone+.080f*pores;
        return SurfacePixel{{shade,shade*(luxury?.984f:.996f),shade*(luxury?.966f:1.021f)},height,
            rough,.956f+.042f*grains-.075f*pores};
    });
    a.finish[Cement].albedo=std::array{Color{.46f,.48f,.49f,1},Color{.68f,.71f,.69f,1},
        Color{.54f,.50f,.45f,1},Color{.40f,.43f,.48f,1}}[tier];
    bindFinish(a,Cement,floor,luxury?1.84f:2.65f,luxury?.19f:.48f,{55.f,.082f,.074f,.17f});
    a.finish[Cement].roughness=luxury?.42f:.87f;
    a.finish[Cement].clearcoat=luxury?.27f:.04f;
    a.finish[Cement].clearcoatRoughness=luxury?.23f:.41f;
    a.art.probes.push_back({560u+tier,{0,2.38f,0},{25.f,12.f,25.f},0,175,3.8f});
    dealerShowroom(a,site,false,true);
    a.flush();
    dealerShowroom(a,site,true,true);
    a.flush();
    a.art.indexBatches();
    return std::move(a.art);
}

WorldArt buildGarage(gfx::Renderer& renderer,WorkshopRoom room,const GarageSite* site) {
    const bool bodyShop=room==WorkshopRoom::Body,paint=room==WorkshopRoom::Paint;
    const bool performance=room==WorkshopRoom::Performance;
    const auto role=unsigned(room);
    GarageSite defaultSite;
    defaultSite.kind=performance?Facility::Tuning:room==WorkshopRoom::Repair?Facility::Repair:Facility::BodyWorks;
    const auto& location=site?*site:defaultSite;
    const auto plan=workshopLayout(location);
    const V3 offices{plan.officeOffset,3.54f,-11.68f+plan.officeSetback*.32f};
    const float roofHeight=std::max(10.46f,offices.y+plan.floorHeight*float(plan.floors)+.48f);
    const std::array highlight{Color{.66f,.88f,.34f,1},Color{.32f,.80f,.94f,1},
        Color{.64f,.85f,.99f,1},Color{.98f,.58f,.30f,1}};
    Art a(renderer,highlight[role]);
    const auto assets=rf::executableDirectory()/"assets"/"glassport";
    workshopMaterials(a,assets,true);
    const auto finishes=assets/"materials";
    const auto bind=[&](Finish slot,const char* name,Color color,float roughness,float span,float normal) {
        a.material(slot,color,roughness);
        bindFinish(a,slot,preparedFinish(a,finishes,name,false,false,256).surface,span,normal);
    };
    bind(PressedSteel,"pressed-steel",{.63f,.67f,.69f,1},.49f,1.1f,.32f);
    bind(CastIron,"iron-tread",{.45f,.48f,.49f,1},.77f,.81f,.66f);
    a.finish[CastIron].metallic=.61f;
    if (paint) {
        bind(InteriorTile,"kitchen-tile",{.86f,.89f,.92f,1},.46f,1.f,.26f);
        bind(Galvanized,"pitted-galvanized",{.60f,.64f,.68f,1},.62f,.70f,.33f);
        bind(InteriorAcoustic,"acoustic-panels",{.32f,.39f,.46f,1},.86f,1.15f,.33f);
        a.material(PaintedCladding,{.83f,.87f,.93f,1},.33f);
        a.finish[PaintedCladding].clearcoat=.35f;
        a.material(BlueBrick,{.39f,.53f,.67f,1},.57f);
    } else {
        bind(BoardConcrete,"board-concrete",{.63f,.62f,.60f,1},.83f,1.8f,.55f);
        bind(CorrugatedMetal,"corrugated-zinc",{.54f,.61f,.64f,1},.65f,.91f,.38f);
    }
    a.art.environment=lighting();
    a.art.environment.atmosphere.enabled=false;
    auto& e=a.art.environment;
    e.fogDensity=0; e.sunDirection={-.50f,.85f,.39f}; e.sunIntensity=paint?1.38f:2.25f;
    e.sunColor={.99f,.95f,.88f,1}; e.skyColor={.31f,.35f,.40f,1}; e.ambientIntensity=.78f; e.shadowDistance=30;
    e.sunAngularRadius=.048f;
    e.imageLightingWeight=.82f;
    constexpr int w=128,h=64;
    std::vector<float> hdri(w*h*3);
    for (int y=0;y<h;++y) {
        for (int x=0;x<w;++x) {
            const float t=float(y)/h, theta=2.f*rf::pi*float(x)/w;
            const float broad=std::pow(std::max(0.f,std::cos(theta-.8f)),18.f)*std::exp(-std::pow((t-.37f)*9.0f,2.f));
            const float narrow=std::pow(std::max(0.f,std::cos(theta+1.95f)),30.f)*std::exp(-std::pow((t-.31f)*14.f,2.f));
            const float strip=std::exp(-std::pow((t-.48f)*28.f,2.f))*(.5f+.5f*std::cos(theta*3.f));
            const auto i=std::size_t((y*w+x)*3);
            const float bounce=.12f+.11f*std::sin(t*rf::pi);
            hdri[i]=bounce+2.20f*broad+1.07f*narrow+strip*.52f;
            hdri[i+1]=bounce*.94f+2.34f*broad+.82f*narrow+strip*.66f;
            hdri[i+2]=bounce*.87f+2.55f*broad+.61f*narrow+strip*.78f;
        }
    }
    e.image=renderer.createEnvironment(w,h,hdri,2.65f);
    a.art.probes.push_back({500u+role,{0,2.15f,-1.3f},{20.f,9.f,14.f},0,180,2.7f});
    const auto epoxy=bakeSurfaceMaps(renderer,384,.63f,[paint,bodyShop,performance](float u,float v,uint32_t seed) {
        const float fine=random01(seed*3491u),dust=tileNoise(u,v,19,17,7139u);
        const float streak=tileNoise(u,v,13,7,4783u)*tileNoise(u,v,49,27,7717u);
        const float joint=std::min(std::abs(std::sin(u*rf::pi)),std::abs(std::sin(v*rf::pi)));
        const float expansion=smooth((joint-.006f)*(paint?79.f:48.f));
        const float flecks=smooth((tileNoise(u,v,102,108,55973u)-.60f)*5.5f);
        const float scuff=smooth((tileNoise(u,v,18,53,3331u)*tileNoise(u,v,26,11,8369u)-.38f)*3.6f);
        const float wear=bodyShop?.27f:performance?.18f:paint?.055f:.14f;
        const float resin=paint?.034f:performance?.13f:.085f;
        const float tone=.75f+.088f*dust+.029f*fine-wear*streak-
            (paint?.16f:.23f)*(1.f-expansion)+resin*flecks-wear*.7f*scuff;
        const float relief=.29f*expansion+.18f*dust+(paint?.036f:.085f)*fine-.069f*scuff;
        const float rough=.64f+.20f*dust+resin*flecks+wear*.47f*scuff;
        return SurfacePixel{{tone*.964f,tone,tone*1.037f},relief,rough,.82f+.18f*expansion};
    });
    const auto floorColor=std::array{Color{.225f,.244f,.267f,1},Color{.29f,.33f,.34f,1},
        Color{.57f,.65f,.69f,1},Color{.34f,.31f,.29f,1}};
    a.material(Ground,floorColor[role],paint?.57f:bodyShop?.87f:.73f,false);
    bindFinish(a,Ground,epoxy,paint?2.45f:3.60f,paint?.24f:.49f,{61.f,.13f,.16f,.23f});
    a.finish[Ground].clearcoat=paint?.55f:performance?.34f:.14f;
    a.finish[Ground].clearcoatRoughness=paint?.23f:.34f;
    a.cube(Ground,{0,-.227f,0},{66,.36f,64});
    if (!paint) a.rounded(Charcoal,{0,-.097f,0},{7.7f,.195f,9.3f},{.78f,.85f,.91f,1});
    for (const float side:{-1.f,1.f}) {
        a.cube(Roof,{0,roofHeight*.5f,side*16.f},{51,roofHeight,.54f},plan.masonry);
        a.cube(Roof,{side*24.5f,roofHeight*.5f,0},{.63f,roofHeight,32.f},plan.trim);
    }
    for (float z:{-15.66f,15.66f}) {
        for (int i=-14;i<15;++i) {
            const float x=float(i)*1.72f;
            const float tone=float(i%3==0)*.055f+.43f;
            const auto finish=paint?PaintedCladding:bodyShop?CorrugatedMetal:Roof;
            const Color tint=paint?Color{.88f,.93f,.96f,1}:Color{tone,tone*1.10f,tone*1.16f,1};
            a.cube(finish,{x,5.2f,z},{1.63f,11.1f,.12f},tint);
            a.cube(Charcoal,{x-.84f,5.f,z},{.052f,10.3f,.21f},{.57f,.61f,.67f,1});
            if (i%4==0)
                a.cube(Glow,{x,4.9f,z+(z<0?.079f:-.079f)},{.085f,4.95f,.069f},{.52f,.81f,.90f,1});
        }
        if (performance) a.cube(Glow,{0,.82f,z+(z<0?.13f:-.13f)},{48,.055f,.062f},highlight[role]);
        else a.cube(paint?BlueBrick:BoardConcrete,{0,.48f,z+(z<0?.13f:-.13f)},{48,.95f,.055f},highlight[role]);
    }
    a.cube(Roof,{0,roofHeight,0},{50.f,.19f,32.f},plan.trim);
    for (float z:{-6.94f,11.4f}) {
        a.beam(Steel,{-24.f,6.42f,z},{24.f,6.42f,z},.21f,.26f,{.59f,.67f,.72f,1});
        for (int i=-4;i<5;++i) {
            const float x=float(i)*5.31f;
            a.beam(WeatheredMetal,{x-2.53f,6.48f,z},{x,8.35f,z},.14f,.14f,{.59f,.68f,.73f,1});
            a.beam(WeatheredMetal,{x,8.35f,z},{x+2.53f,6.48f,z},.14f,.14f,{.59f,.68f,.73f,1});
            a.rounded(Glow,{x,6.28f,z},{2.61f,.072f,.22f},{.73f,.84f,.99f,1});
        }
    }
    for (float x:{-6.1f,6.1f}) {
        a.cube(White,{x,-.035f,0},{.053f,.028f,25.f},{.56f,.60f,.58f,1});
        for (int i=-4;i<=4;++i)
            a.cube(Accent,{x-std::copysign(.48f,x),-.033f,float(i)*.67f},{.37f,.028f,.076f},{.94f,.87f,.62f,1},.43f);
    }
    for (float x:{-5.0f,0.f,5.0f}) {
        for (float z:{-4.f,4.f}) {
            const V3 p{x,5.65f,z};
            a.cube(Glow,p,{2.56f,.073f,1.13f},{.66f,.83f,1,1});
        }
    }
    a.finish[Paving].roughness=.69f;
    bindFinish(a,Paving,epoxy,3.8f,.41f,{52.f,.19f,.26f,.24f});
    a.finish[Paving].clearcoat=.075f;
    a.finish[Paving].wetness=0.f;
    a.flush();
    if (performance) performanceGarageFixtures(a);
    else {
        const std::array<std::string_view,4> title{"PERFORMANCE LAB","CANAL BODY WORKS","PAINT AND FINISH","HARBOR SERVICE"};
        const V3 sign{5.4f,4.59f,-15.49f};
        a.cube(SignHousing,sign,{9.81f,1.11f,.147f},{.51f,.57f,.60f,1});
        lettering(a,White,title[role],sign+V3{0,0,.082f},{1,0,0},{0,1,0},.097f,highlight[role]);
        if (!paint) garageEquipment(a,bodyShop);
    }
    workshopRoomFixtures(a,room);
    workshopOfficeFloors(a,plan,room,offices,plan.officeWidth,plan.officeDepth,true,false);
    workshopOfficeFloors(a,plan,room,offices,plan.officeWidth,plan.officeDepth,true,true);
    const bool leftStair=plan.facade%2u==0u;
    const float stair=offices.x+(leftStair?-1.f:1.f)*(plan.officeWidth*.5f+.67f);
    const float landing=offices.z+plan.officeDepth*.5f;
    a.cube(PressedSteel,{(leftStair?stair+.55f:stair-.55f),offices.y-.068f,landing+.42f},
        {2.28f,.22f,1.08f},plan.trim);
    workshopOfficeStairs(a,plan,{stair,offices.y,landing+.69f},false);
    const auto baySign=paint?std::string_view{"Paint studio"}:location.label();
    a.cube(SignHousing,{offices.x,offices.y-.37f,landing+.049f},{plan.officeWidth*.71f,.54f,.16f},plan.trim);
    lettering(a,White,baySign,{offices.x,offices.y-.37f,landing+.151f},{1,0,0},{0,1,0},
        std::min(.062f,plan.officeWidth/(float(baySign.size())*8.f)),plan.accent);
    for (const float side:{-1.f,1.f}) {
        const float support=offices.x+side*(plan.officeWidth*.49f);
        a.cube(PressedSteel,{support,offices.y*.49f,landing-.39f},{.24f,offices.y,.27f},plan.trim);
    }
    a.flush();
    return std::move(a.art);
}

} // namespace relay
