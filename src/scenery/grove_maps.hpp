#pragma once

#include "grove_lod.hpp"
#include <jsd/assets.hpp>
#include <cstdint>

namespace relay::grove {

inline float grain(unsigned x,unsigned y,unsigned seed) {
    std::uint32_t h=x*0x85ebca6bu+y*0x9e3779b9u+seed*0xc2b2ae35u;
    h=(h^(h>>16))*0x7feb352du;
    h=(h^(h>>15))*0x846ca68bu;
    return float((h^(h>>16))>>8)*(1.f/16777216.f);
}

inline unsigned char byte(float value) {
    return static_cast<unsigned char>(std::clamp(value,0.f,255.f)+.5f);
}

// A single sampler and material for plane, birch, willow and orchard wood.
// Duplicate the borders and wrap the ridges around the trunk circumference.
inline jsd::Image barkTrims() {
    constexpr int n=512,w=n/4;
    jsd::Image image{n,n,4,std::vector<unsigned char>(n*n*4)};
    // Species share ridge coordinates, including the gutter samples.
    // Evaluate the sine waves once per row/column pair across all trims.
    for (int y=0;y<n;++y) for (int i=0;i<w;++i) {
        const float u=float(std::clamp(i-8,0,w-16))/float(w-16);
        const float v=float(y)/float(n);
        const float ridge=std::sin(6.2831853f*13.f*u+1.25f*std::sin(6.2831853f*(2.f*v+u)));
        const auto fibre=unsigned(57.f*u)%57u;
        const auto knot=grain(unsigned(7.f*u)%7u,unsigned(y)/3u,1u);
        for (unsigned species=0;species<4;++species) {
            const unsigned x=species*w+unsigned(i);
            const float relief=species==1u?(knot<.11f?-.38f:.18f):
                .095f*ridge+.19f*(grain(fibre,unsigned(y)/16u,species)-.5f);
            const float tone=1.f+relief+.13f*(grain(x,unsigned(y),5)-.5f);
            const auto offset=4*(y*n+x);
            image.rgba[offset]=byte(tone*(species==1u?203.f:species==2u?125.f:151.f));
            image.rgba[offset+1]=byte(tone*(species==1u?196.f:species==2u?118.f:133.f));
            image.rgba[offset+2]=byte(tone*(species==1u?173.f:species==2u?93.f:107.f));
            image.rgba[offset+3]=255;
        }
    }
    return image;
}

// Derive tangent normals and roughness from the same bark ridges, keeping
// the sampling kernel inside the strip even along the wrap seam.
struct Relief { jsd::Image normal,orm; };
inline Relief barkRelief(const jsd::Image& color) {
    const int n=color.width,w=n/4;
    auto map=[n]{return jsd::Image{n,n,4,std::vector<unsigned char>(std::size_t(n)*n*4,255)};};
    Relief relief{map(),map()};
    for (int y=0;y<n;++y) for (int x=0;x<n;++x) {
        const int base=x/w*w;
        const auto h=[&](int i,int j) {
            const int s=std::clamp(i,base,base+w-1);
            return float(color.rgba[4*(((j+n)%n)*n+s)+1])/255.f;
        };
        const auto normal=rf::normalized(rf::V3{(h(x-1,y)-h(x+1,y))*1.65f,
                                                (h(x,y-1)-h(x,y+1))*1.2f,1.f});
        const int off=4*(y*n+x);
        auto* pixel=relief.normal.rgba.data()+off;
        pixel[0]=byte(127.5f*(1.f+normal.x));
        pixel[1]=byte(127.5f*(1.f+normal.y));
        pixel[2]=byte(127.5f*(1.f+normal.z));
        pixel=relief.orm.rgba.data()+off;
        pixel[0]=byte(202.f+53.f*h(x,y));
        pixel[1]=byte(253.f-35.f*h(x,y));
        pixel[2]=0;
    }
    return relief;
}

// Build a cutout atlas on the world preparation thread. Different species
// share the four quadrant convention of the leaf-spray atlas. Height is
// measured upwards from the root. Both crossed cards use this same bake.
inline jsd::Image crownAtlas() {
    constexpr int n=512,e=n/2;
    jsd::Image image{n,n,4,std::vector<unsigned char>(n*n*4)};
    const auto& bake=sky();
    for (unsigned species=0;species<4;++species) {
        const bool willow=species==2u,orchard=species==3u;
        const float join=orchard?.28f:.36f;
        const auto pixel=[&](int x,int y) {
            const int j=(1+int(species)/2)*e-1-y;
            const int i=x+int(species%2u)*e;
            return image.rgba.data()+4*(j*n+i);
        };
        // The coverage mask is binary. Traverse the original paint stack
        // front to back so only the visible lobe needs a skylight sample.
        for (unsigned j=97;j-- >0;) {
            const float a=2.3999632f*float(j);
            const float radius=std::sqrt(grain(j,species,9));
            const float height=(orchard?.625f:.672f)+.228f*std::sin(a)*radius;
            const float taper=species==1u?1.36f-height:orchard?1.09f:1.f;
            const int cx=e/2+int(83.f*std::cos(a)*radius*taper);
            const int cy=int(e*height);
            const int rx=j?int(12.f+18.f*grain(j,species,37)):39;
            const int ry=willow?rx*2:orchard?rx*4/5:rx;
            const float variation=.12f*grain(j,9,species);
            for (int y=std::max(4,cy-ry);y<=std::min(e-1,cy+ry);++y)
                for (int x=std::max(5,cx-rx);x<=std::min(e-6,cx+rx);++x) {
                    auto* p=pixel(x,y);
                    if (p[3]) continue;
                    const float dx=float(x-cx)/float(rx),dy=float(y-cy)/float(ry);
                    const auto f=grain(unsigned(x),unsigned(y),j+species);
                    if (dx*dx+dy*dy>.74f+.3f*f || f<.045f) continue;
                    const float skyGain=bake.sample(std::abs(float(x-e/2))/95.f,float(y)/e);
                    const float shade=skyGain*(.68f+.35f*f+.13f*dy+variation);
                    p[0]=byte((willow?96.f:109.f)*shade);
                    p[1]=byte((orchard?137.f:152.f)*shade);
                    p[2]=byte(72.f*shade);
                    p[3]=255;
                }
        }
        const auto stem=[&](int x,int y,unsigned char r,unsigned char g,unsigned char b) {
            auto* p=pixel(x,y);
            if (!p[3]) { p[0]=r; p[1]=g; p[2]=b; p[3]=255; }
        };
        for (int y=4;y<176;++y) {
            const float t=float(y)/e;
            if (t>join && t<join+.24f) {
                const int widthAtY=int((t-join)*275.f);
                for (int x=-2;x<=2;++x) {
                    stem(e/2+x-widthAtY,y,79,70,53);
                    stem(e/2+x+widthAtY,y,79,70,53);
                }
            }
            const int width=int((species==1u?5.f:6.f)*(1.f-t));
            for (int x=-width;x<=width;++x) stem(e/2+x,y,88,77,58);
        }
    }
    return image;
}
}
