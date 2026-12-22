#pragma once

#include "port_plan.hpp"
#include "southhaven.hpp"
#include "vegetation.hpp"

namespace relay::scenery::southhaven {

inline void harborPark(Art& a,const Park& park,unsigned id) {
    const auto& plot=park.plot;
    const auto c=plot.center;
    a.art.mapRecreation.push_back({c,north,west,plot.width*.5f,plot.depth*.5f,park.access,park.street});
    for (float sx:{-1.f,1.f}) for (float sz:{-1.f,1.f}) {
        const auto g=port::gardens[id];
        const auto bed=g.bed(sx,sz);
        const auto p=plot.at(14.6f*sx,10.1f*sz);
        const auto seed=id*151u+unsigned(sx>0)*71u+unsigned(sz>0)*47u;
        for (auto x:{bed.x0,bed.x1}) a.cube(TidalGranite,{x,c.y+.046f,p.z},{.26f,.11f,13.8f});
        for (auto z:{bed.z0,bed.z1}) a.cube(TidalGranite,{p.x,c.y+.046f,z},{22.6f,.11f,.26f});
        for (float offset:{-6.f,6.f}) {
            const auto root=p+west*offset+north*(2.5f*sz);
            tree(a,root,7.4f+3.1f*random01(seed+unsigned(offset>0)),random01(seed+unsigned(offset>0)+41u));
            lowShrub(a,p+west*offset-north*(3.25f*sz),1.2f,seed,{.27f,.47f,.15f,1});
        }
        plantedFlowers(a,p-north*(5.6f*sz),west,18.f,.9f,seed+631u,62u);
        const auto seat=plot.at(sx*14.6f,sz*2.52f);
        for (float dx:{-.85f,.85f}) {
            a.cube(CastIron,seat+V3{dx,.28f,0},{.11f,.51f,.54f});
            a.cube(CastIron,seat+V3{dx,.65f,.24f*sz},{.08f,.75f,.08f});
        }
        for (int k=-1;k<=1;++k)
            a.cube(Timber,seat+V3{0,.56f,k*.17f},{2.36f,.076f,.14f});
        for (float y:{.77f,.94f}) a.cube(Timber,seat+V3{0,y,.19f*sz},{2.36f,.13f,.073f});
        a.obstacle(seat+rise*.44f,{2.32f,.88f,.52f});
        auto light=plot.at(3.66f*sx,3.66f*sz);
        a.cyl(BridgeSteel,light+rise*1.35f,{.14f,2.7f,.14f});
        a.cyl(WarmDiffuser,light+rise*2.83f,{.27f,.56f,.27f});
        a.cyl(CastIron,light+rise*3.13f,{.44f,.10f,.44f});
        a.obstacle(light+rise*1.4f,{.19f,2.8f,.19f});
        // Aim each downlight at the footpath outside the plinth. The art
        // itself has separate shielded uplights, away from passing drivers.
        const V3 beam=rf::normalized(V3{-sx*2.08f,-2.83f,-sz*2.08f});
        a.art.plazaLights.push_back(unsigned(a.art.lights.size()));
        a.art.lights.push_back(gfx::spotLightLumens(light+rise*2.83f,beam,
            49.f,8.f,.39f,.94f,gfx::lightColorTemperature(3700.f)));
    }
    a.flush();
    // Different pieces of maritime public art on the three crosswalk axes.
    a.cyl(TidalGranite,c+rise*.28f,{4.48f,.56f,4.48f});
    a.cube(EastBasalt,c+rise*1.13f,{2.48f,1.24f,2.48f});
    a.obstacle(c+rise*.26f,{3.68f,.52f,3.68f});
    a.obstacle(c+rise*1.21f,{2.48f,2.42f,2.48f});
    constexpr std::string_view names[]{"FIRST LIGHT","SHIPWRIGHTS","TIDAL GARDEN"};
    for (float side:{-1.f,1.f}) {
        nameplate(a,c+V3{0,1.09f,side*1.252f},west*side,names[id],2.08f,.26f);
        const V3 well=c+V3{side*.59f,.56f,side*1.93f};
        a.cyl(Charcoal,well,{.42f,.11f,.42f});
        a.cyl(side>0?WarmDiffuser:NeutralDiffuser,well+rise*.071f,{.31f,.035f,.31f});
        const V3 ray=rf::normalized(c+rise*(id?4.7f:6.25f)-well);
        auto key=gfx::spotLightLumens(well+rise*.116f,ray,side>0?48.f:27.f,
            12.f,.27f,.58f,gfx::lightColorTemperature(side>0?3220.f:4850.f));
        key.sourceRadiusMetres=.118f;
        key.fogScattering=.076f;
        key.contactShadowReach=0.f;
        a.art.monumentSpots.push_back({key,side<0});
    }
    if (!id) {
        // An open lantern above a tapered pair of weathered copper sails.
        for (float s:{-1.f,1.f}) for (int i=0;i<8;++i) {
            const float dx=.15f+i*.119f;
            a.beam(CopperPanel,c+V3{dx*s,1.71f,i*.096f},c+V3{-.18f*s,9.3f-i*.56f,-i*.151f},
                .148f,.21f,ochre);
        }
        a.cyl(WarmDiffuser,c+rise*9.63f,{.81f,.81f,.81f});
        a.cyl(CopperPanel,c+rise*10.08f,{1.f,.19f,1.f});
    } else if (id==1) {
        a.beam(MarineSteel,c+rise*1.75f,c+rise*7.f,.41f,.41f);
        a.cube(MarineSteel,c+rise*6.38f,{4.53f,.36f,.51f});
        for (float s:{-1.f,1.f}) {
            const auto wing=c+V3{s*2.04f,3.15f,0};
            a.beam(MarineSteel,c+rise*1.88f,wing,.48f,.62f);
            a.beam(MarineSteel,wing,c+V3{s*2.52f,4.32f,0},.45f,.68f);
        }
        a.cyl(ChampagneAlloy,c+rise*7.11f,{.72f,.42f,.72f});
    } else {
        for (int k=0;k<3;++k) {
            const float radius=2.57f-.56f*k,azimuth=k*rf::pi/3.f;
            const auto point=[&](int i) {
                const float theta=i*rf::pi/16.f;
                const auto dir=rf::rotate(west,azimuth);
                return c+rise*(4.22f+radius*std::sin(theta))+dir*(radius*std::cos(theta));
            };
            for (int j=0;j<32;++j)
                a.beam(k==1?CopperPanel:WestAlloy,point(j),point(j+1),.23f,.23f);
        }
        a.cyl(ChampagneAlloy,c+rise*2.31f,{.52f,1.32f,.52f});
    }
    a.flush();
}

} // namespace relay::scenery::southhaven
