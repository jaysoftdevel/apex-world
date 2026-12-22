#pragma once

#include "art.hpp"
#include "materials.hpp"

namespace relay::scenery {

// Periodic material shaders, evaluated once per texel during loading.
// The renderer filters the resulting normal and ORM channels separately.
// Avoid per-pixel noise loops on the driving path and keep a valid base
// colour on low presets even before a district has become visible.
inline SurfacePixel regionalTexel(Finish finish,float u,float v,unsigned pixel) {
    const auto fraction=[](float x){ return x-std::floor(x); };
    const auto distance=[&](float x){return .5f-std::abs(fraction(x)-.5f);};
    const auto seed=2713u+unsigned(finish)*1097u;
    const float grit=random01(pixel+seed)-.5f;
    const float wash=tileNoise(u,v,7,5,seed);
    const float grains=tileNoise(u,v,77,81,seed+7u);
    const float weather=.57f*wash+.43f*grains;
    if (finish==DockPavers) {
        // A 3.2 m basket weave. Two 200 by 100 mm bricks form each square.
        const int row=int(v*16),col=int(u*16);
        const bool turn=(row+col)%2!=0;
        const float across=(turn?v:u)*32.f,along=(turn?u:v)*16.f;
        const float gap=std::min(distance(across),2.f*distance(along));
        const float face=smooth((gap-.015f-.026f*grains)*10.f);
        const float brick=random01(unsigned(row*32+col*2+(int(across)&1))+seed);
        const float t=.52f+brick*.17f+.11f*weather+grit*.08f;
        const auto color=rf::mix(V3{.30f,.29f,.26f},V3{t+.065f*brick,t*.96f,t*(.95f-.13f*brick)},face);
        return {color,.44f*face+grit*.051f+weather*.11f,.86f-.18f*face+.08f*grit,
                .55f+.45f*face,0.f,.97f-.50f*face+.04f*grit};
    }
    if (finish==HullPlate || finish==FreightRibs) {
        const bool sheet=finish==HullPlate;
        const float weld=1.f-smooth(distance(v*(sheet?4:2))*32.f);
        const float joint=1.f-smooth(distance(u*2.f+.5f*std::floor(v*4.f))*60.f);
        const float streak=tileNoise(u,v,112,3,seed+11u);
        const float rust=smooth((.51f*streak+.38f*wash+.11f*grains+.11f*weld-.67f)*6.f);
        const float rib=sheet?.12f*joint:smooth((distance(u*12.f)-.13f)*4.7f);
        const float shade=.68f+weather*.14f+.11f*rib+.034f*grit;
        return {rf::mix(V3{shade,shade,shade},V3{.57f,.34f,.23f},rust*.74f),
            rib*.48f+weld*.15f+.06f*grains,.40f+.34f*rust+.13f*weather,
            .80f+.13f*rib+.065f*wash,.26f-.21f*rust,.58f+.30f*weld};
    }
    const bool clay=finish==SouthClay,alloy=finish==WestAlloy;
    const bool enamel=finish==NorthEnamel;
    const float x=u*(clay?8.f:alloy?6.f:4.f);
    const float y=v*(clay?16.f:enamel?4.f:8.f);
    const float stagger=(clay || finish==EastBasalt)?.5f*std::floor(y):0.f;
    const float seam=std::min(distance(x+stagger),distance(y));
    const float panel=smooth((seam-.007f)*(clay?15.f:32.f));
    const float flute=alloy?.5f+.5f*std::cos(u*2.f*rf::pi*48.f):0.f;
    const float stone=tileNoise(u,v,26,13,seed+63u);
    const float body=.64f+.21f*weather+.07f*stone+.034f*grit+.035f*flute;
    const V3 pigment=enamel?V3{.82f,1.04f,1.09f}:alloy?V3{.92f,1.01f,.99f}:
                     clay?V3{1.06f,.66f,.45f}:V3{.65f,.73f,.80f};
    const float rough=alloy?.29f:enamel?.20f:clay?.68f:.78f;
    return {rf::mix(V3{.36f,.345f,.32f},pigment*body,panel),
        .36f*panel+.12f*flute+(alloy || enamel?.02f:.14f)*stone+.04f*grit,
        rf::mix(.87f,rough,panel)+.06f*grit,.64f+.36f*panel,alloy?.72f*panel:.012f,
        .9f-.6f*panel};
}

inline void regionalFinishes(Art& a) {
    struct Response {
        Finish finish;
        float metres,relief,macro,coat,grain;
    };
    constexpr Response panels[]{
        {DockPavers,3.2f,.74f,.38f,0.f,57.f},
        {HullPlate,9.6f,.46f,.28f,.22f,16.f},
        {FreightRibs,3.2f,.76f,.19f,.17f,29.f},
        {NorthEnamel,4.8f,.34f,.08f,.52f,30.f},
        {EastBasalt,4.4f,.82f,.34f,.025f,52.f},
        {SouthClay,2.4f,.76f,.38f,.04f,38.f},
        {WestAlloy,3.6f,.55f,.13f,.24f,42.f}
    };
    for (const auto& p:panels) {
        const bool ground=p.finish==DockPavers;
        // The compact renderer omits ORM. Store the base response on the
        // material and only modulate it with the map on higher presets.
        const float metal=ground?0.f:p.finish==WestAlloy?.72f:
            (p.finish==HullPlate || p.finish==FreightRibs)?.26f:.012f;
        const int size=std::min(a.textureSourceLimit,ground || p.finish==HullPlate?512:256);
        auto pixels=shadeSurface(size,1.64f,[&](float u,float v,unsigned n) {
            auto pixel=regionalTexel(p.finish,u,v,n);
            if (metal>0.f) pixel.metalness=std::clamp(pixel.metalness/metal,0.f,1.f);
            return pixel;
        },a.loadHeartbeat);
        const auto maps=a.uploadToRenderer([&](auto& renderer){return std::move(pixels).upload(renderer);});
        a.material(p.finish,{1,1,1,1},1.f,!ground);
        bindFinish(a,p.finish,maps,p.metres,p.relief,{p.grain,.034f,p.relief*.077f,.052f});
        auto& m=a.finish[p.finish];
        m.macroVariation=p.macro;
        m.metallic=metal;
        m.clearcoat=p.coat;
        m.clearcoatRoughness=.15f+.13f*p.relief;
        m.wetnessVariation=.82f;
        m.anisotropy=p.finish==WestAlloy?.46f:0.f;
        m.surfaceSeed=697u+unsigned(p.finish);
        if (ground) {
            m.receivesTireDecals=true;
            m.textureScale=1.f;
            m.projection=gfx::TextureProjection::UV;
            m.surfaceWaterFilm=true;
            m.parallaxDepthMetres=.004f;
        }
    }
}

} // namespace relay::scenery
