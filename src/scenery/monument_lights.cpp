#include "monument_lights.hpp"

namespace relay::scenery {
namespace {

struct Spotlight {
    V3 source, target;
    float lumens, range, innerCone, outerCone, kelvin;
    bool accent{};
};

void installSpotlight(Art& art,const CityDestination& site,const Spotlight& fixture) {
    const V3 direction=rf::normalized(fixture.target-fixture.source);
    const V3 reference=std::abs(direction.y)>.97f?V3{0,0,1}:V3{0,1,0};
    const V3 right=rf::normalized(rf::cross(reference,direction));
    const V3 up=rf::cross(direction,right);
    const auto source=fixture.source;
    const Mat4 housing{{right.x,right.y,right.z,0.f,up.x,up.y,up.z,0.f,
        direction.x,direction.y,direction.z,0.f,source.x,source.y,source.z,1.f}};
    const auto part=[&](Finish finish,V3 center,V3 size,Color tint,bool bevel) {
        art.bucket[finish].add(bevel?art.bevel:art.box,housing*rf::compose(center,{},size),tint);
    };
    const Color zinc{.58f,.66f,.66f,1}, black{.37f,.40f,.38f,1};
    const float scale=fixture.accent?.75f:1.f;
    if (source.y<.65f) {
        const V3 anchor{source.x,.05f,source.z};
        art.rounded(CastIron,anchor,{.41f*scale,.10f,.40f*scale},zinc);
        art.beam(WeatheredMetal,anchor+V3{0,.05f,0},source-direction*.15f,.08f,.082f,zinc);
        art.obstacle(anchor+V3{0,.11f,0},{.40f*scale,.32f,.39f*scale});
    }
    part(WeatheredMetal,V3{0,0,-.153f}*scale,V3{.36f,.25f,.31f}*scale,zinc,true);
    part(Charcoal,V3{0,0,-.007f}*scale,V3{.324f,.202f,.092f}*scale,black,true);
    const auto lensFinish=fixture.kelvin>3750.f?NeutralDiffuser:WarmDiffuser;
    part(lensFinish,V3{0,-.012f,.026f}*scale,V3{.238f,.134f,.017f}*scale,{.86f,.86f,.82f,1},false);
    part(Charcoal,V3{0,.092f,.056f}*scale,V3{.325f,.026f,.185f}*scale,black,true);
    for (const float vane:{-.045f,.004f,.054f})
        part(Charcoal,V3{0,vane,.057f}*scale,V3{.249f,.013f,.05f}*scale,black,false);
    const auto rotate=[&](V3 p) { return site.right*p.x+V3{0,p.y,0}+site.outward*p.z; };
    auto light=gfx::spotLightLumens(site.front+rotate(source+direction*.10f),rotate(direction),fixture.lumens,
        fixture.range,fixture.innerCone,fixture.outerCone,gfx::lightColorTemperature(fixture.kelvin));
    light.sourceSpan=rotate(right*(.099f*scale));
    light.sourceCrossSpan=rotate(up*(.056f*scale));
    light.sourceRadiusMetres=.063f*scale;
    light.fogScattering=fixture.accent?.065f:.12f;
    light.contactShadowReach=0.f;
    art.art.monumentSpots.push_back({light,fixture.accent});
}

} // namespace

void buildMonumentLights(Art& art,const CityDestination& site) {
    const auto fixture=[&](const Spotlight& spot) { installSpotlight(art,site,spot); };
    for (const float face:{1.f,-1.f}) {
        constexpr float depth=-12.f;
        const auto z=[&](float distance) { return depth+face*distance; };
        switch (site.kind) {
        case DestinationKind::MemorialArch:
            // Oblique washes pick out the piers before the smaller beams reach the relief and crown.
            for (const float side:{-1.f,1.f}) {
                fixture({{side*7.10f,.39f,z(5.41f)},{side*4.05f,5.63f,z(1.69f)},
                    148.f,22.f,.30f,.58f,face>0.f?3200.f:3550.f});
                fixture({{side*2.83f,.32f,z(4.80f)},{side*4.27f,2.95f,z(1.88f)},
                    15.f,7.8f,.14f,.34f,2800.f,true});
            }
            fixture({{face*1.72f,.34f,z(7.10f)},{0,8.48f,z(1.68f)},71.f,17.f,.15f,.29f,3790.f,true});
            break;
        case DestinationKind::FoundersColumn:
            for (const float side:{-1.f,1.f})
                fixture({{side*5.35f,.38f,z(5.15f)},{side*.94f,7.76f,z(1.12f)},
                    227.f,24.f,.23f,.58f,face>0.f?3470.f:3720.f});
            fixture({{face*1.81f,.34f,z(4.68f)},{.12f,1.67f,z(2.07f)},15.f,7.6f,.18f,.39f,2880.f,true});
            fixture({{-face*1.75f,.40f,z(7.43f)},{0,14.31f,z(1.41f)},96.f,23.f,.14f,.29f,3060.f,true});
            break;
        case DestinationKind::BeaconTower:
            for (const float side:{-1.f,1.f})
                fixture({{side*5.37f,.38f,z(6.34f)},{side*1.72f,10.38f,z(2.19f)},
                    219.f,30.f,.28f,.61f,face>0.f?3500.f:3910.f});
            fixture({{face*1.73f,.40f,z(6.90f)},{0,1.52f,z(3.43f)},17.f,9.f,.18f,.40f,2890.f,true});
            for (const float side:{-1.f,1.f})
                fixture({{side*1.28f,18.99f,z(2.74f)},{side*.64f,21.03f,z(2.36f)},
                    9.5f,6.f,.20f,.44f,3880.f,true});
            break;
        case DestinationKind::TreatyPavilion:
            for (const float side:{-1.f,1.f}) {
                fixture({{side*6.92f,.37f,z(4.81f)},{side*2.90f,3.70f,z(3.11f)},
                    122.f,19.f,.28f,.56f,face>0.f?3200.f:3610.f});
                fixture({{side*1.75f,4.92f,z(2.65f)},{side*1.34f,.78f,z(2.58f)},
                    22.f,8.f,.35f,.62f,2710.f,true});
            }
            fixture({{face*1.78f,.37f,z(6.79f)},{0,6.12f,z(3.10f)},44.f,13.f,.15f,.29f,4260.f,true});
            break;
        case DestinationKind::Observatory: case DestinationKind::Windmill:
        case DestinationKind::RailViaduct: case DestinationKind::WaterTower: {
            const float targetHeight=site.kind==DestinationKind::WaterTower?14.0f:
                site.kind==DestinationKind::Windmill?7.3f:4.7f;
            const float span=site.kind==DestinationKind::RailViaduct?8.3f:4.8f;
            for (float side:{-1.f,1.f})
                fixture({{side*(span+1.25f),.37f,-14.f+face*7.10f},{side*span*.75f,targetHeight,-14.f+face*2.7f},
                    171.f,targetHeight+15.f,.24f,.55f,face>0.f?3300.f:3990.f});
            break;
        }
        case DestinationKind::Hotel:
        case DestinationKind::Store: case DestinationKind::Supermarket: case DestinationKind::Mall:
        case DestinationKind::Airport:
        case DestinationKind::MotorPark: case DestinationKind::Stadium: case DestinationKind::Port: case DestinationKind::RidgeSign: case DestinationKind::RailStation:
            return;
        }
    }
}

} // namespace relay::scenery
