#pragma once

#include "art.hpp"
#include "road_surface.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace relay::scenery::inlay {

// A single masked material per terrain tile. UV islands leave clear texels
// around each silhouette so the atlas can be filtered at grazing angles.
constexpr int edge=256,side=edge*4;
constexpr float cutoff=.38f;

struct Texel {
    V3 color{.20f,.19f,.18f};
    float coverage{},height{},ao=1.f,roughness=.84f,metallic{},retention=.75f;
};

inline Texel casting(float x,float y,unsigned variant,unsigned seed) {
    // All radii and relief values are in metres.
    const float r=std::sqrt(x*x+y*y);
    if (r>.51f) return {};
    const float grain=random01(seed);
    const float angle=std::atan2(y,x);
    const auto circle=[&](float radius,float width) {
        return smooth((width-std::abs(r-radius))/.006f);
    };
    const float rust=tileNoise(x+.5f,y+.5f,14,13,variant+1943u);
    const float wear=tileNoise(x+.5f,y+.5f,5,4,variant+3989u);
    const float oxide=smooth((.76f*rust+.24f*wear+.15f*grain-.52f)*3.f);
    const auto iron=[&](float value,float relief,float polish,float occlusion=1.f) {
        const float tone=value*(.83f+.18f*grain+.15f*wear);
        const float stain=oxide*(1.f-.82f*polish);
        return Texel{{tone+.09f*stain,tone*.98f-.021f*stain,tone*.93f-.057f*stain},1.f,
            relief+.00083f*grain,occlusion,.68f-.34f*polish+.18f*stain,
            .83f-.50f*stain,.79f-.23f*polish};
    };
    if (r>.392f) {
        // Bitumen cutback, broken outer lip and contact darkening around the casting.
        const float outer=.443f+.017f*std::sin(7.f*angle+float(variant))+
            .019f*std::cos(5.f*angle)+.024f*rust+.011f*grain;
        if (r>outer) return {};
        const float shade=smooth((r-.392f)/.020f);
        const float feather=smooth((r-.4f)/.067f);
        const float grit=.133f+.104f*grain+.036f*rust+.116f*feather;
        return {{grit,grit*.97f,grit*.94f},1.f,.0014f*grain,.32f+.68f*shade,.87f,0.f,.85f};
    }
    const float recess=std::min(std::abs(r-.326f),std::abs(r-.385f));
    if (recess<.0085f) return iron(.102f,-.006f,.03f,.28f);
    if (r>.326f) {
        const float bevel=circle(.339f,.0095f)+circle(.372f,.010f);
        // Short cast lugs break up the two machined edges on the frame.
        const float lug=smooth((.013f-std::abs(std::remainder(angle,rf::pi/16.f))*r)/.007f);
        const float ridge=std::max(bevel,lug);
        return iron(.34f+.18f*ridge,.002f+.0035f*ridge,.35f+.55f*ridge);
    }

    // Recessed lifting slots, captive fasteners and a worn raised seating ring.
    const float slot=std::hypot(std::max(0.f,std::abs(x)-.038f),std::abs(std::abs(y)-.243f));
    if (slot<.014f) return iron(.10f,-.012f,.02f,.22f);
    if (slot<.022f) return iron(.44f,.003f,.85f);
    const float boltAngle=std::remainder(angle+.39f,rf::pi*.25f);
    const float bolt=std::hypot(r-.285f,boltAngle*.285f);
    if (bolt<.011f) return iron(.47f,.0009f,.70f);
    if (bolt<.020f) return iron(.13f,-.005f,.06f,.39f);
    if (r>.267f) {
        const float bead=circle(.309f,.010f);
        return iron(.31f+.17f*bead,.0005f+.004f*bead,.34f+.63f*bead);
    }

    // Two lids have a perforated grate. Keep the recessed bore opaque and
    // dark, otherwise alpha testing would expose the road directly below.
    // Resolve the chamfer in height, occlusion and roughness together.
    if (ventedCasting(variant)) {
        const auto slotDistance=[](float u,float v,float span) {
            return std::hypot(std::max(0.f,std::abs(u)-span),v);
        };
        float distance=slotDistance(x,y,.022f);
        if (variant==1u) {
            const float theta=std::remainder(angle+rf::pi/16.f,rf::pi/8.f);
            distance=std::min(distance,slotDistance(r*std::cos(theta)-.166f,r*std::sin(theta),.042f));
        } else {
            // Stagger the short rows on either side of the solid central web.
            for (float row:{-.150f,-.075f,0.f,.075f,.150f}) {
                const float end=std::sqrt(.202f*.202f-row*row);
                const float begin=std::abs(row)>.13f?.049f:.109f;
                distance=std::min(distance,slotDistance(std::abs(x)-(begin+end)*.5f,y-row,(end-begin)*.5f));
            }
        }
        if (distance<.031f) {
            const float wall=smooth((distance-.011f)/.010f);
            const float lip=wall*smooth((.031f-distance)/.007f);
            return iron(.066f+.20f*wall+.22f*lip,-.014f+.013f*wall+.004f*lip,
                        .05f+.79f*lip,.11f+.89f*wall);
        }
    }

    // Cast ribs, radial grooves, chevrons or a diamond tread. Raised edges
    // are both lighter and smoother where tires have polished their tops.
    const float a=std::abs(std::remainder(x+y,.067f));
    const float b=std::abs(std::remainder(x-y,.067f));
    float rib{};
    switch (variant) {
    case 0: rib=std::min(a,b); break;
    case 1: rib=std::min(std::abs(std::remainder(r-.011f,.052f)),
                         r*std::abs(std::remainder(angle,rf::pi/8.f))); break;
    case 2: rib=std::abs(std::remainder(y+.49f*std::abs(x),.042f)); break;
    default: rib=std::max(a,b)-.008f; break;
    }
    if (r<.084f) {
        const float badge=circle(.072f,.009f)+circle(.043f,.009f);
        return iron(.29f+.16f*badge,.0016f+.003f*badge,.24f+.45f*badge);
    }
    const float tread=smooth((.012f-rib)/.009f);
    return iron(.27f+.17f*tread,-.001f+.0053f*tread,.15f+.74f*tread,.72f+.28f*tread);
}

using Tile=std::vector<Texel>;

inline void fracture(Tile& texels,unsigned variant) {
    // Distort a coarse path independently at successively smaller scales.
    // The branch ends narrow to individual grains of exposed aggregate.
    const unsigned seed=variant*10949u+383u;
    const bool sealed=variant%4u==0u;
    auto stroke=[&](V3 p,V3 q,float width,unsigned key) {
        const auto d=q-p;
        const float inverse=1.f/std::max(.0001f,rf::dot(d,d));
        const int left=std::max(10,int(std::min(p.x,q.x))-4),right=std::min(edge-11,int(std::max(p.x,q.x))+4);
        const int top=std::max(10,int(std::min(p.z,q.z))-4),bottom=std::min(edge-11,int(std::max(p.z,q.z))+4);
        for (int y=top;y<=bottom;++y) for (int x=left;x<=right;++x) {
            const unsigned i=unsigned(y*edge+x);
            const auto v=V3{float(x),0.f,float(y)}-p;
            const auto delta=v-d*rf::clamp(rf::dot(v,d)*inverse);
            const float distance=std::sqrt(rf::dot(delta,delta));
            const float grain=random01(i+seed);
            // Keep the open fissure narrow inside a much softer margin
            // of abraded grains. Break up both ends instead of drawing a
            // constant-width black line across the asphalt.
            const float grit=random01(i*65537u+seed+3041u);
            const float taper=smooth(std::min(float(y)-18.f,238.f-float(y))*.044f);
            const float radius=width*(.32f+.51f*random01(key))*(.36f+.64f*taper);
            const float edgeDistance=distance-radius-.42f*(grain-.5f);
            const float chip=grit*grit*grain;
            const float coverage=rf::clamp(.79f+.86f*chip-edgeDistance);
            auto& out=texels[i];
            if (coverage<=out.coverage) continue;
            const float opening=smooth(.56f-1.42f*edgeDistance);
            const float loose=grain*(1.f-.56f*opening);
            const float tone=.286f+.091f*loose-.105f*opening+.05f*(grit-.5f);
            out={{tone+.013f*loose,tone,tone*.976f},coverage,
                sealed?.00335f*opening:.0021f*loose-.0054f*opening,
                sealed?.90f:1.f-.30f*opening,sealed?.52f+.14f*grain:.78f+.16f*grain,0.f,sealed?.42f:.99f};
        }
    };
    const auto split=[&](auto& self,V3 p,V3 q,unsigned depth,float width,unsigned key)->void {
        if (!depth) {
            stroke(p,q,width,key);
            return;
        }
        const auto d=q-p;
        const auto m=rf::mix(p,q,.36f+.28f*random01(key))+
            V3{-d.z,0.f,d.x}*(.41f*(random01(key+41u)-.5f));
        self(self,p,m,depth-1u,width,key*61u+1u);
        self(self,m,q,depth-1u,width*.94f,key*61u+3u);
    };
    // Fatigue cracks form linked islands. Sealed repairs retain a
    // raised bead. Keep both inside the existing padded atlas cells.
    if (variant==6u || variant==11u || variant==15u) {
        const float shift=18.f*(random01(seed)-.5f);
        for (unsigned row=0;row<5;++row) {
            const float a=39.f+float(row)*35.f;
            const auto k=seed+row*2039u;
            const float radius=rf::mix(24.f,55.f,random01(k));
            const float mid=126.f+shift+20.f*(random01(k+19u)-.5f);
            const V3 p{mid,0.f,a},q{mid+radius,0.f,a+13.f},r{mid+15.f,0.f,a+39.f},s{mid-radius*.8f,0.f,a+24.f};
            split(split,p,q,3u,.53f,k);
            split(split,q,r,3u,.45f,k+3u);
            split(split,r,s,3u,.61f,k+5u);
            if (row%2u || variant==11u) split(split,s,p,3u,.49f,k+7u);
        }
    }
    V3 start{86.f+83.f*random01(seed),0.f,20.f};
    const float branching=variant%3u==0u?.32f:variant%3u==1u?.98f:.69f;
    for (unsigned k=0;k<6u;++k) {
        const unsigned key=seed+13579u*(k+1u);
        const V3 end{std::clamp(start.x+72.f*(random01(key)-.5f),62.f,190.f),0.f,56.f+36.f*float(k)};
        const float width=(k==0 || k==5)?.47f:sealed?1.22f:.73f;
        split(split,start,end,3u,width,key);
        if (k>0 && k<5 && random01(key+205u)<branching) {
            const float side=random01(key+311u)<.5f?1.f:-1.f;
            const float span=side*std::min(30.f+67.f*random01(key+97u),105.f+side*(128.f-end.x));
            const auto branch=end+V3{span*.54f,0.f,44.f*(random01(key+395u)-.5f)};
            const auto tip=branch+V3{span*.46f,0.f,58.f*(random01(key+491u)-.5f)};
            split(split,end,branch,3u,.68f,key+19u);
            split(split,branch,tip,3u,.41f,key+77u);
            if (random01(key+79u)>.37f) {
                const auto spur=branch+V3{18.f*side,0.f,-30.f};
                split(split,branch,spur,3u,.33f,key+141u);
                // Interconnected fatigue cells occur only on heavily worn patches.
                if (branching>.9f) split(split,spur,start,3u,.44f,key+197u);
            }
        }
        start=end;
    }
}

struct Atlas {
    jsd::Image albedo,normal,orm;
};
inline Atlas bake() {
    const auto image=[] { return jsd::Image{side,side,4,std::vector<unsigned char>(side*side*4u)}; };
    Atlas atlas{image(),image(),image()};
    Tile tile(edge*edge);
    for (unsigned variant=0;variant<16u;++variant) {
        const bool cover=variant<4u;
        if (cover) {
            for (int y=0;y<edge;++y) for (int x=0;x<edge;++x) {
                const auto i=y*edge+x;
                tile[i]=casting(((float(x)+.5f)/edge-.5f)*manholeSpan,((float(y)+.5f)/edge-.5f)*manholeSpan,
                    variant,unsigned(i)+variant*79843u);
            }
        } else {
            std::fill(tile.begin(),tile.end(),Texel{});
            fracture(tile,variant);
        }
        const float gradient=.5f*edge/(cover?manholeSpan:3.55f);
        for (int y=0;y<edge;++y) for (int x=0;x<edge;++x) {
            const auto i=y*edge+x;
            const auto j=((variant/4u*edge+unsigned(y))*side+variant%4u*edge+unsigned(x))*4u;
            const auto& t=tile[i];
            V3 normal{0,0,1};
            if (x>0 && y>0 && x+1<edge && y+1<edge && t.coverage>0.f)
                normal=rf::normalized({(tile[i-1].height-tile[i+1].height)*gradient,
                    (tile[i-edge].height-tile[i+edge].height)*gradient,1.f});
            auto write=[&](jsd::Image& map,V3 rgb,float alpha) {
                map.rgba[j]=surfaceByte(rgb.x);
                map.rgba[j+1]=surfaceByte(rgb.y);
                map.rgba[j+2]=surfaceByte(rgb.z);
                map.rgba[j+3]=surfaceByte(alpha);
            };
            write(atlas.albedo,t.color,t.coverage);
            write(atlas.normal,normal*.5f+V3{.5f,.5f,.5f},1.f);
            write(atlas.orm,{t.ao,t.roughness,t.metallic},t.retention);
        }
    }
    return atlas;
}

} // namespace relay::scenery::inlay
