#pragma once

#include "art.hpp"

namespace relay::scenery {

// Only the fine canopy needs relief. One normal per 2x2 colour texels
// keeps the shared atlas compact. Neutral gutters avoid black edge halos.
struct CanopyRelief {
    jsd::Image normals,orm;
    void init(int size) {
        const auto count=std::size_t(size)*size;
        normals={size,size,4,std::vector<unsigned char>(count*4u,255)};
        orm={size,size,4,std::vector<unsigned char>(count*4u,255)};
        for (std::size_t i=0;i<count*4u;i+=4) {
            normals.rgba[i]=normals.rgba[i+1]=128;
            orm.rgba[i+1]=216;
            orm.rgba[i+2]=0;
        }
    }

    void mark(int x,int y,V3 axis,float t,float side,bool leaf) {
        const auto i=(std::size_t(y/2)*normals.width+x/2)*4;
        // The fold follows the midrib of each leaf, independent of tint.
        // Taper the cross slope near the tip and base. Stems are rounder.
        const float across=leaf?(.23f*side+.12f*rf::clamp(side*4.f,-1.f,1.f))*(4.f*t*(1.f-t)):.47f*side;
        const float along=leaf?.28f*(t-.5f):0.f;
        const V3 n=rf::normalized(V3{axis.x*along-axis.y*across,axis.y*along+axis.x*across,1.f});
        normals.rgba[i]=surfaceByte(.5f+.5f*n.x);
        normals.rgba[i+1]=surfaceByte(.5f+.5f*n.y);
        normals.rgba[i+2]=surfaceByte(.5f+.5f*n.z);
        orm.rgba[i]=surfaceByte(.85f+.15f*t);
        orm.rgba[i+1]=surfaceByte(leaf?.90f-.15f*t+.07f*std::abs(side):.98f);
    }
};

// Each quadrant holds one spray, with a transparent gutter for the mip chain.
// Work in atlas texels. The cutout mip builder filters the colour with alpha
// weights and preserves the area covered by the leaves at a distance.
class FoliageAtlas {
    jsd::Image image_;
    CanopyRelief* relief_{};
    int edge_,x0_{},y0_{};
    unsigned state_{};
    float pick(float lo,float hi) { return rf::mix(lo,hi,random01(++state_)); }
    static V3 normal(V3 v) { return {-v.y,v.x,0.f}; }

    // A tapered stem or a folded leaf with a central vein. Use linear
    // interpolation of shape coordinates along each scanline.
    void stroke(V3 a,V3 b,float width,V3 rgb,bool leaf=false) {
        const V3 d=b-a;
        const float span=rf::length(d);
        if (span<.1f) return;
        const auto axis=d/span;
        const int border=edge_/32;
        const int left=std::max(border,int(std::min(a.x,b.x)-width));
        const int right=std::min(edge_-border,int(std::max(a.x,b.x)+width)+1);
        const int top=std::max(border,int(std::min(a.y,b.y)-width));
        const int bottom=std::min(edge_-border,int(std::max(a.y,b.y)+width)+1);
        if (left>=right || top>=bottom) return;
        for (int y=top;y<bottom;++y) {
            const float dy=float(y)-a.y;
            float t=((float(left)-a.x)*axis.x+dy*axis.y)/span;
            float offset=dy*axis.x-(float(left)-a.x)*axis.y;
            for (int x=left;x<right;++x,t+=axis.x/span,offset-=axis.y) {
                if (t<0.f || t>1.f) continue;
                const float outline=leaf?4.f*t*(1.f-t):1.f-.46f*t;
                if (std::abs(offset)>outline*width) continue;
                const float value=(leaf?(std::abs(offset)<.52f?1.19f:offset<0.f?.83f:1.04f):
                    (offset<0.f?.82f:1.f))*(.81f+.25f*t);
                auto* pixel=image_.rgba.data()+4u*(unsigned(y+y0_)*unsigned(image_.width)+unsigned(x+x0_));
                const auto channel=[&](float v) { return static_cast<unsigned char>(std::min(255.f,v*value)); };
                pixel[0]=channel(rgb.x);
                pixel[1]=channel(rgb.y);
                pixel[2]=channel(rgb.z);
                pixel[3]=255;
                if (relief_ && (x&1) && (y&1))
                    relief_->mark(x+x0_,y+y0_,axis,t,offset/width,leaf);
            }
        }
    }

    void branch(unsigned species) {
        const bool birch=species==1,willow=species==2;
        const float sway=pick(-84,84);
        const auto spine=[&](float t) {
            return V3{512.f+sway*t+32.f*std::sin(t*5.f),971.f-731.f*t,0};
        };
        constexpr V3 bark{85,68,46};
        for (int i=0;i<15;++i) {
            const float t=float(i)/15.f;
            stroke(spine(t),spine(float(i+1)/15.f),13.f-10.f*t,bark);
        }
        // Opposed scaffold branches feed alternating finer twigs. Group the
        // lighting by twig, then vary each leaf's angle, age and light.
        for (unsigned i=0;i<22;++i) {
            const float t=(float(i)+pick(.5f,1.f))/23.f;
            const float side=i%2u?1.f:-1.f;
            const auto root=spine(t);
            const float extent=std::sqrt(1.f-std::pow((t-.49f)*1.70f,2.f));
            const auto tip=root+V3{side*extent*pick(202.f,324.f),-pick(72.f,191.f)*(1.f-.57f*t),0};
            const auto joint=rf::mix(root,tip,.45f)+V3{0,pick(-28.f,41.f),0};
            stroke(root,joint,5.2f,bark);
            stroke(joint,tip,3.8f,bark);
            const float light=pick(.66f,1.08f)*(.77f+.32f*t);
            for (unsigned j=0;j<13;++j) {
                const auto along=(float(j)+pick(0.f,1.f))/13.f;
                const auto foot=along<.45f?rf::mix(root,joint,along/.45f):rf::mix(joint,tip,(along-.45f)/.55f);
                const float sign=j%2u?1.f:-1.f;
                const auto twig=V3{side*pick(16.f,87.f),willow?pick(31.f,138.f)*(.30f+.70f*t):sign*pick(38.f,105.f)*(1.f-.55f*(1.f-t)),0};
                const auto axis=rf::normalized(twig);
                const auto right=normal(axis);
                stroke(foot,foot+twig,1.63f,bark);
                const float patch=light*pick(.73f,1.31f);
                for (unsigned k=0;k<22;++k) {
                    const float u=pick(.09f,.99f);
                    const auto base=foot+twig*u;
                    const float lean=(k%2u?1.f:-1.f)*pick(.31f,1.19f);
                    const float length=willow?pick(38.f,78.f):pick(24.f,55.f);
                    const auto direction=rf::normalized(axis*pick(.14f,1.23f)+right*lean);
                    const float width=length*(willow?.108f:birch?.187f:.236f)*pick(.57f,1.12f);
                    constexpr std::array<V3,4> pigment{{{76,102,52},{94,119,57},{79,109,77},{80,101,46}}};
                    const auto color=pigment[species]+V3{pick(-13.f,16.f),pick(-9.f,9.f),pick(-8.f,10.f)};
                    stroke(base,base+direction*length,width,color*(patch*pick(.69f,1.29f)*(.79f+.37f*u)),true);
                }
            }
        }
    }

    void reeds(unsigned species) {
        const float breeze=pick(-54.f,54.f);
        for (unsigned i=0;i<231;++i) {
            const float x=pick(87.f,425.f),tilt=pick(-1.f,1.f);
            const float height=pick(.36f,.91f)*(415.f-std::abs(x-256.f)*.63f);
            const float width=pick(.83f,3.65f);
            const auto point=[&](float t) {
                return V3{x+(tilt*93.f+breeze)*t*t,500.f-height*(t-.17f*t*t*std::abs(tilt)),0};
            };
            const auto tint=rf::mix(V3{67,90,45},V3{159,138,76},
                pick(0,.35f+.19f*float(species)))*pick(.6f,1.29f);
            for (unsigned j=0;j<5;++j) {
                const float t=.2f*float(j);
                stroke(point(t),point(t+.21f),width*(1.f-.68f*t),tint*(.48f+.67f*t));
            }
            if (i%10u==0u) stroke(point(.94f),point(1.09f),2.6f,{182,155,100},true);
        }
    }

    explicit FoliageAtlas(int size) : edge_(size/2) {
        image_={size,size,4,std::vector<unsigned char>(std::size_t(size)*size*4u)};
    }
public:
    static jsd::Image generate(bool grass,CanopyRelief* relief=nullptr) {
        FoliageAtlas atlas(grass?1024:2048);
        if (relief) {
            relief->init(atlas.edge_);
            atlas.relief_=relief;
        }
        return atlas.bake(grass);
    }
private:
    jsd::Image bake(bool grass) {
        for (unsigned i=0;i<4;++i) {
            state_=13897u+i*3179189u;
            x0_=int(i%2u)*edge_;
            y0_=int(i/2u)*edge_;
            if (grass) reeds(i); else branch(i);
        }
        return std::move(image_);
    }
};

inline jsd::Image canopyAtlas(CanopyRelief* relief=nullptr) { return FoliageAtlas::generate(false,relief); }
inline jsd::Image meadowAtlas() { return FoliageAtlas::generate(true); }
}
