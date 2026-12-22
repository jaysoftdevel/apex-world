#include "night_irradiance.hpp"
#include "art.hpp"
#include "city/southern_ridge.hpp"
#include "deck_irradiance.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <vector>

namespace relay::scenery {

void prepareNightReflectionBoxes(Art& art,const CityLayout& city) {
    auto& boxes=art.art.reflectionBoxes;
    for (const auto& sign:art.art.signs) {
        if (sign.type!=CitySignType::IlluminatedBillboard && sign.type!=CitySignType::BeltwayBillboard &&
            sign.type!=CitySignType::Storefront && sign.type!=CitySignType::Rooftop) continue;
        const float lodging=city.urbanDensity(sign.center);
        const auto glow=sign.design%3u==0u?Color{.78f,.36f,.15f,1}:Color{.18f,.54f,.80f,1};
        const float yaw=std::atan2(sign.normal.x,sign.normal.z);
        boxes.push_back({sign.center,{sign.width*.5f,sign.height*.5f,.14f},yaw,
            {.16f,.19f,.20f,1},0.f,colored(glow,rf::mix(.47f,.82f,lodging))});
    }
    std::set<std::pair<int,int>> sampled;
    for (const auto id:art.art.streetLights) {
        const auto& lamp=art.art.lights[id];
        if (city.urbanDensity(lamp.position)<.31f) continue;
        const auto cell=std::pair{int(std::floor(lamp.position.x/74.f)),int(std::floor(lamp.position.z/74.f))};
        if (!sampled.insert(cell).second) continue;
        const float span=std::max(.31f,rf::length(lamp.sourceSpan)*.72f);
        boxes.push_back({lamp.position,{span,.19f,.26f},std::atan2(-lamp.sourceSpan.z,lamp.sourceSpan.x),
            {.29f,.31f,.33f,1},0.f,colored(lamp.color,.67f)});
    }
    // Keep broad architectural fixtures in the off-screen radiance used by
    // glossy paint and water. Narrow door lamps remain direct-light details.
    sampled.clear();
    for (const auto id:art.art.entryLights) {
        const auto& lamp=art.art.lights[id];
        const float span=rf::length(lamp.sourceSpan);
        if (!lamp.stableDirectLighting || span<.70f) continue;
        const auto cell=std::pair{int(std::floor(lamp.position.x/27.f)),int(std::floor(lamp.position.z/27.f))};
        if (!sampled.insert(cell).second) continue;
        boxes.push_back({lamp.position,{span,.12f,.18f},std::atan2(-lamp.sourceSpan.z,lamp.sourceSpan.x),
            {.24f,.27f,.29f,1},0.f,colored(lamp.color,.88f)});
    }
    // Keep the expensive atlas and its ray fallback within the backend's fixed
    // budget. Protect small authored emitters and the skyline before plain blocks.
    constexpr std::size_t budget=4096;
    if (boxes.size()>budget) {
        const auto importance=[&](const gfx::ReflectionBox& box) {
            return std::min(40.f,box.halfExtent.y)*1.48f+city.urbanDensity(box.center)*20.f+
                82.f*std::max({box.nightEmission.r,box.nightEmission.g,box.nightEmission.b});
        };
        std::ranges::nth_element(boxes,boxes.begin()+budget,std::greater<>{},importance);
        boxes.resize(budget);
    }
}

void bakeNightIrradiance(Art& art,const CityLayout& city) {
    // The grid covers the suburbs as well as the beltway. Keep the lamp
    // pattern at block scale for diffuse lighting, separate from direct light.
    constexpr int width=145,depth=145,height=5;
    constexpr V3 origin{-4608.f,-9.f,-4608.f};
    constexpr V3 step{64.f,26.f,64.f};
    const auto index=[](int x,int y,int z) { return std::size_t(y*depth+z)*width+x; };
    std::vector<V3> field(std::size_t(width)*depth*height);
    for (int z=0;z<depth;++z) for (int x=0;x<width;++x) {
        const V3 world{origin.x+step.x*float(x),0.f,origin.z+step.z*float(z)};
        const float density=city.urbanDensity(world);
        const float centre=1.f-smooth((std::hypot(world.x-680.f,world.z-480.f)-280.f)/1740.f);
        const float strength=.165f*density+.082f*centre;
        const V3 coolFill{.020f+strength*.48f,.029f+strength*.63f,.043f+strength};
        for (int y=0;y<height;++y) field[index(x,y,z)]=coolFill*(1.f-.13f*float(y));
    }
    const auto inject=[&](V3 position,V3 radiance,float radius,float heightRange) {
        const auto axis=[](float metres,float start,float size) { return (metres-start)/size; };
        const int x0=std::max(0,int(std::floor(axis(position.x-radius,origin.x,step.x))));
        const int z0=std::max(0,int(std::floor(axis(position.z-radius,origin.z,step.z))));
        const int x1=std::min(width-1,int(std::ceil(axis(position.x+radius,origin.x,step.x))));
        const int z1=std::min(depth-1,int(std::ceil(axis(position.z+radius,origin.z,step.z))));
        for (int z=z0;z<=z1;++z) for (int x=x0;x<=x1;++x) {
            const float dx=origin.x+step.x*float(x)-position.x,dz=origin.z+step.z*float(z)-position.z;
            const float horizontal=1.f-smooth((dx*dx+dz*dz)/(radius*radius));
            if (horizontal<=0.f) continue;
            for (int y=0;y<height;++y) {
                const float dy=std::abs(origin.y+step.y*float(y)-position.y);
                field[index(x,y,z)]+=radiance*(horizontal*(1.f-smooth(dy/heightRange)));
            }
        }
    };
    for (const auto& lamp:art.art.lights) {
        if (lamp.radius<4.f || lamp.intensity<=0.f) continue;
        const auto tint=V3{lamp.color.r,lamp.color.g,lamp.color.b};
        // Preserve the chromatic contrast of a small storefront. A bollard
        // cannot light an entire city block like a motorway luminaire.
        const float scale=smooth((lamp.radius-4.f)/25.f);
        const float energy=std::min(.062f,std::sqrt(lamp.intensity)*.00121f)*(.31f+.69f*scale);
        const float aboveStreet=lamp.position.y-city.elevation(lamp.position.x,lamp.position.z);
        const float throwDistance=std::clamp(aboveStreet/std::max(.32f,-lamp.direction.y),1.f,12.f);
        const auto landing=lamp.position+lamp.direction*(throwDistance*.68f);
        inject(landing,tint*energy,rf::mix(24.f,72.f,scale),rf::mix(18.f,51.f,scale));
        if (aboveStreet>2.7f && lamp.direction.y<-.3f) {
            const auto bounce=lamp.position+lamp.direction*throwDistance+V3{0,1.4f,0};
            inject(bounce,tint*(energy*.69f),rf::mix(15.f,36.f,scale),19.f);
        }
    }
    for (const auto& box:art.art.reflectionBoxes) {
        if (box.litWindows<=.01f) continue;
        const float gain=std::clamp(box.litWindows*.048f,0.f,.049f);
        const float heightContribution=std::min(16.f,box.halfExtent.y*.38f);
        const auto position=box.center-V3{0,box.halfExtent.y-heightContribution,0};
        const V3 tint{.96f,.71f,.49f};
        inject(position,tint*gain,80.f,58.f);
    }
    for (const auto& sign:art.art.signs) {
        if (sign.type!=CitySignType::IlluminatedBillboard && sign.type!=CitySignType::BeltwayBillboard &&
            sign.type!=CitySignType::Storefront && sign.type!=CitySignType::Rooftop) continue;
        const bool cool=(sign.design%3u)!=0u;
        const V3 tint=cool?V3{.48f,.76f,.99f}:V3{.99f,.64f,.41f};
        inject(sign.center+sign.normal*7.f,tint*std::min(.037f,sign.width*.0033f),78.f,53.f);
    }
    // Broad indirect light from the floodlit letters on the exposed bluff.
    // Place the bounce in the highest slice of the irradiance grid.
    for (float t=-54.f;t<=54.f;t+=36.f)
        inject({southern::signX+t*.73f+12.f,95.f,southern::signZ-t*.68f+13.f},
            {.125f,.088f,.061f},59.f,61.f);
    // Planes side by side, then a 4 m sky-aperture map. A single resident
    // image avoids a new texture unit and works with the GL 3.3 sampler budget.
    constexpr int maskSize=2304;
    static_assert(width*height<=maskSize && width==depth && (width-1)*step.x==maskSize*4.f);
    std::vector<unsigned char> data(std::size_t(maskSize)*(maskSize+depth)*4u,0u);
    const auto mask=std::span(data).subspan(maskSize*depth*4u);
    bakeDeckMask(mask,maskSize,origin,4.f,height*step.y,city.highway());
    bakeBuildingMask(mask,maskSize,origin,4.f,height*step.y,art.art.mapBuildings);
    for (std::size_t i=0;i<field.size();++i) {
        const auto rgb=field[i];
        const float soften=1.f/(1.f+1.55f*std::max({rgb.x,rgb.y,rgb.z}));
        const auto byte=[=](float value) { return static_cast<unsigned char>(std::lround(255.f*rf::clamp(value*soften))); };
        const auto texel=((i/width)%depth*maskSize+(i/(width*depth))*width+i%width)*4u;
        data[texel]=byte(rgb.x);
        data[texel+1u]=byte(rgb.y);
        data[texel+2u]=byte(rgb.z);
        data[texel+3u]=255u;
    }
    const auto texture=art.uploadToRenderer([&](auto& renderer) {
        return renderer.createTexture(maskSize,maskSize+depth,data,false);
    });
    art.art.preparedTextures.push_back(texture);
    art.art.environment.diffuseIrradiance={texture,origin,step,{width,height,depth},1.f,maskSize};
}

} // namespace relay::scenery
