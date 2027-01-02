#pragma once

#include "geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace relay::scenery::salvage {

namespace shells {

inline constexpr Color voidBlack{.017f,.016f,.016f}, rubber{.045f,.043f,.041f},
    soot{.083f,.076f,.068f}, iron{.20f,.18f,.155f}, rim{.39f,.375f,.33f},
    rot{.195f,.068f,.028f}, oxide{.44f,.153f,.052f}, chalk{.71f,.675f,.546f},
    shard{.236f,.341f,.348f}, glass{.057f,.104f,.119f};
inline constexpr Color enamel[]{
    {.49f,.093f,.058f},{.104f,.21f,.339f},{.212f,.329f,.277f},{.63f,.58f,.465f},
    {.67f,.375f,.065f},{.201f,.206f,.229f},{.346f,.135f,.108f},{.076f,.135f,.092f},
    {.405f,.459f,.497f},{.31f,.263f,.201f},{.452f,.238f,.134f},{.13f,.256f,.282f}
};
inline constexpr V3 up{0,1,0};
struct Silhouette {
    float width, lengthScale, belt, height, rearGlass, rearRoof, frontRoof;
};
// Sedan, wagon, hatch, fastback and two-door hardtop.
inline constexpr Silhouette shapes[]{
    {.87f,1.f,.812f,1.42f,-1.34f,-.89f,.40f},
    {.91f,1.01f,.891f,1.59f,-1.83f,-1.61f,.52f},
    {.828f,.84f,.829f,1.51f,-1.78f,-1.49f,.59f},
    {.886f,.962f,.795f,1.32f,-1.71f,-.72f,.383f},
    {.894f,.994f,.754f,1.30f,-1.151f,-.72f,.32f}
};
struct Build {
    MeshBuilder& out;
    V3 base,across,front;
    uint32_t seed;
    int lod;
    Silhouette shape;
    Color paint;
    float height,hitSide,hitEnd,crush;

    // Separate salts keep the same accident, missing parts and silhouette at every distance.
    float noise(uint32_t key) const { return random01(seed+key*0x85ebca6bu); }
    V3 direction(V3 v) const { return across*v.x+up*v.y+front*v.z; }
    V3 pos(V3 v) const { return base+direction({v.x,v.y,v.z*shape.lengthScale}); }
    void face(V3 a,V3 b,V3 c,V3 d,Color color,V3 n) const {
        out.quad(pos(a),pos(b),pos(c),pos(d),color,direction(n));
    }
    void tri(V3 a,V3 b,V3 c,Color color,V3 n) const {
        out.triangle(pos(a),pos(b),pos(c),color,direction(n));
    }
    // A folded edge follows the point of impact, fading out before the second axle.
    V3 bend(float x,float y,float z) const {
        const float k=rf::clamp((hitEnd*z-.97f)/1.17f)*(.58f+.42f*hitSide*x)*crush;
        return {x-.18f*k*hitSide,y+k*(.274f-.35f*y),z-k*hitEnd*.29f};
    }
    V3 belt(float side,float z) const {
        // Each arch meets the same straight edge as its adjacent window and bonnet.
        const float rear=shape.rearGlass;
        const V3 middle{side*shape.width,shape.belt,z};
        if (z>1.f) return rf::mix({middle.x,middle.y,1.f},bend(
            side*(shape.width-.119f),shape.belt-.133f,2.14f),(z-1.f)/1.14f);
        if (z<rear) return rf::mix({middle.x,middle.y,rear},bend(
            side*(shape.width-.119f),shape.belt-.057f,-2.14f),(rear-z)/(2.14f+rear));
        return middle;
    }
    V3 roof(float s,float end) const {
        const float sag=(s==hitSide?.125f:.032f)*crush;
        return {s*(shape.width-.199f)-.061f*hitSide*crush,height-sag*(end==hitEnd?1.f:.25f),
                (end>0?shape.frontRoof:shape.rearRoof)-.061f*hitEnd*crush};
    }
    // Draw aged paint chips on one specific triangle of a folded panel. The separate
    // corners matter here because a decal on the bilinear surface can cut through it.
    void peel(V3 a,V3 b,V3 c,V3 n,uint32_t salt) const {
        if (lod) return;
        if (noise(salt+421)<.19f) return;
        const V3 u=b-a,v=c-a;
        const float scale=.32f+.68f*noise(salt+1);
        const float x0=.253f+.301f*noise(salt),y0=.173f+(.65f-x0)*noise(salt+3);
        const V3 p=a+u*x0+v*y0+n*.0045f;
        const auto at=[&](float x,float y){return p+u*(x*scale)+v*(y*scale);};
        face(at(-.249f,.089f),at(-.079f,-.162f),at(.178f,-.087f),at(.089f,.036f),rot,n);
        tri(at(-.201f,.089f),at(.083f,.038f),at(-.082f,.167f),oxide,n);
        tri(at(-.122f,.196f),at(-.144f,.259f),at(-.068f,.187f),rot,n);
        if (noise(salt+7)>.49f) {
            tri(at(.133f,-.063f),at(.216f,-.016f),at(.16f,.028f),oxide,n);
            tri(at(.098f,.094f),at(.223f,.068f),at(.117f,.146f),rot,n);
        }
    }
    // Close off the lower shell behind open windows. The backs, headrests and
    // dash all flatten with the roof so a crushed hardtop cannot sprout seats.
    void interior() const {
        const float h=shape.belt;
        const float clearance=height-h-.236f*crush;
        const auto bl=belt(-1,shape.rearGlass),br=belt(1,shape.rearGlass);
        const auto fl=belt(-1,1),fr=belt(1,1);
        const V3 drop{0,-.27f,0},aft{0,0,-1};
        const auto inset=[&](V3 p){ return V3{p.x*.73f,p.y,p.z*.68f}+drop; };
        for (auto edge:std::array{std::pair{bl,br},std::pair{br,fr},std::pair{fr,fl},std::pair{fl,bl}})
            face(edge.first,edge.second,inset(edge.second),inset(edge.first),rubber,up);
        face(inset(bl),inset(br),inset(fr),inset(fl),voidBlack,up);
        if (clearance<.04f) return;
        const V3 lip{.654f,h-.027f,.6f};
        const V3 left{-lip.x,lip.y,lip.z};
        face(fl,fr,lip,left,soot,up);
        face(left,lip,lip-up*.14f,left-up*.14f,rubber,aft);
        face(left,lip,lip+aft*.021f,left+aft*.021f,iron,up);
        const Color fabric=colored(noise(615)<.5f?Color{.34f,.204f,.119f}:shard,.48f+.34f*noise(616));
        for (float side:{-1.f,1.f}) {
            const uint32_t key=side<0?617u:622u;
            const float top=h+std::min(.248f,clearance*.60f)-.15f*noise(key);
            const V3 a{side*.341f,h-.246f,.003f};
            const V3 b{a.x,top,-.078f-noise(key+1)*.201f};
            const auto back=[&](float x,float t) {
                return rf::mix(a,b,t)+V3{x*(.228f-.044f*t),0,.068f*x*x};
            };
            const V3 thick{0,0,-.116f};
            for (float s:{-1.f,1.f}) {
                const V3 lo=back(s,0),hi=back(s,1);
                face(lo,hi,hi+thick,lo+thick,rubber,{s,0,0});
                face(lo,back(s*.69f,0),back(s*.69f,1),hi,colored(fabric,.78f),aft*(-1.f));
            }
            face(back(-.69f,0),back(.69f,0),back(.69f,1),back(-.69f,1),fabric,aft*(-1.f));
            face(back(-1,0)+thick,back(1,0)+thick,back(1,1)+thick,back(-1,1)+thick,soot,aft);
            face(back(-1,1),back(1,1),back(1,1)+thick,back(-1,1)+thick,fabric,up);
            // Frayed upholstery exposes a wedge of foam. A stripped seat
            // retains the two chrome guides even after losing its headrest.
            if (noise(key+2)<.67f) {
                const V3 lift{0,0,.041f};
                tri(back(-.56f,.76f)+lift,back(.34f,.45f)+lift,back(.02f,.81f)+lift,
                    {.46f,.317f,.143f},aft*(-1.f));
                tri(back(-.37f,.73f)+lift,back(-.13f,.61f)+lift,back(-.54f,.29f)+lift,rot,aft*(-1.f));
            }
            const float gap=std::min(.156f,h+clearance-top);
            for (float s:{-1.f,1.f}) {
                const V3 p=b+V3{s*.052f,0,.003f},q=p+V3{.014f,0,0};
                face(p,q,q+up*(gap*.48f),p+up*(gap*.48f),rim,aft);
            }
            if (gap>.085f && noise(key+3)>.32f) {
                const V3 p=b+V3{-.114f,gap*.41f,.028f},q=p+V3{.228f,0,0};
                const V3 v{.019f,gap*.59f,-.027f},w{-v.x,v.y,v.z};
                face(p,q,q+w,p+v,fabric,aft*(-1.f));
                face(p+thick,q+thick,q+w+thick,p+v+thick,soot,aft);
                face(p,p+v,p+v+thick,p+thick,soot,{-1,0,0});
                face(q,q+w,q+w+thick,q+thick,soot,{1,0,0});
                face(p+v,q+w,q+w+thick,p+v+thick,fabric,up);
            }
        }
        // A dropped steering column, sometimes with part of the hoop torn away.
        const V3 hub{-.36f,h-.068f,.46f};
        const V3 dx{.024f,0,0};
        face(hub-dx,hub+dx,hub+dx-aft*.23f-up*.06f,hub-dx-aft*.23f-up*.06f,iron,up);
        const auto ring=[&](int i,float r) {
            const float angle=float(i)*rf::pi*.2f;
            return hub+V3{std::cos(angle),.84f*std::sin(angle),.54f*std::sin(angle)}*r;
        };
        const int steps=noise(632)>.26f?10:7;
        for (int i=0;i<steps;++i) {
            face(ring(i,.17f),ring(i+1,.17f),ring(i+1,.147f),ring(i,.147f),soot,up);
            if (i%4==0) tri(hub,ring(i,.15f),ring(i+1,.15f),iron,up);
        }
    }
    void cabin() const {
        const auto a=roof(-1,-1),b=roof(1,-1),c=roof(1,1),d=roof(-1,1);
        bool open=false;
        if (lod) face(a,b,c,d,paint,up);
        else if (noise(873)<.24f && height>shape.belt+.26f) {
            // Partially sheared roof. Keep the four drip rails in place and
            // fold the torn edge downwards into the passenger compartment.
            const auto corner=[&](V3 p,V3 q) {
                return rf::mix(p,q,.103f)-up*(.018f*crush);
            };
            const V3 w=corner(a,c),x=corner(b,d),y=corner(c,a),z=corner(d,b);
            face(a,b,x,w,paint,up); face(b,c,y,x,paint,up);
            face(c,d,z,y,paint,up); face(d,a,w,z,paint,up);
            const V3 cut=rf::mix(z,w,.36f),torn=rf::mix(y,x,.28f);
            const V3 dip=rf::mix(cut,torn,.61f)-up*(.11f*crush);
            face(z,y,torn,dip,colored(paint,.89f),up);
            tri(z,dip,cut,paint,up);
            peel(z,y,torn,up,876);
            for (auto edge:std::array{std::pair{cut,dip},std::pair{dip,torn}}) {
                const V3 mid=rf::mix(edge.first,edge.second,.46f);
                tri(edge.first,edge.second,mid+V3{.064f,-.044f,-.127f},rot,up);
                tri(edge.first,mid,mid+V3{-.21f,-.062f,-.085f},rim,up);
            }
            const V3 cross=rf::mix(w,z,.23f),brace=rf::mix(x,y,.23f);
            const V3 strap{0,0,.065f};
            face(cross,brace,brace+strap,cross+strap,iron,up);
            face(cross,brace,brace-up*.048f,cross-up*.048f,rot,{0,0,-1});
            open=true;
        }
        else {
            // Creased roof skin, exposed primer and an off-centre impact depression.
            const V3 p=(a+b+c+d)*.25f+V3{.21f*hitSide,-.169f*crush,.093f};
            tri(a,b,p,paint,up); tri(b,c,p,colored(paint,.9f),up);
            tri(c,d,p,colored(paint,.82f),up); tri(d,a,p,paint,up);
            peel(a,b,p,up,11); peel(c,d,p,up,13);
        }
        for (int j=0;j<4;++j) {
            const float s=(j%2)?1.f:-1.f;
            const bool side=j<2;
            const float lowBack=shape.rearGlass;
            const V3 n=side?V3{s,0,0}:V3{0,0,s};
            const auto lo=side?belt(s,lowBack):belt(-1,s>0?1.f:lowBack);
            const auto hi=side?belt(s,1.f):belt(1,s>0?1.f:lowBack);
            const auto left=side?roof(s,-1):roof(-1,s);
            const auto right=side?roof(s,1):roof(1,s);
            const auto key=80u+uint32_t(j)*11u;
            const bool shattered=noise(key)<.60f;
            const Color tintColor=shattered?voidBlack:glass;
            if (lod>1) { face(lo,hi,right,left,tintColor,n); continue; }
            const auto pane=[&](float u,float v) {
                return rf::mix(rf::mix(lo,hi,u),rf::mix(left,right,u),v);
            };
            const float post=side?.143f:.032f;
            const auto p=pane(post,0),q=pane(post,1);
            const auto r=pane(.958f,0),t=pane(.958f,1);
            face(lo,p,q,left,paint,n); face(hi,r,t,right,paint,n);
            if (lod || !shattered) face(p,r,t,q,tintColor,n);
            else open=true;
            if (lod) continue;
            const auto trim=[&](V3 x,V3 y,V3 z,V3 w,Color color){
                const V3 lift=n*.018f;
                face(x+lift,y+lift,z+lift,w+lift,color,n);
            };
            trim(lo,hi,pane(1,.058f),pane(0,.058f),iron);
            trim(left,right,pane(1,.916f),pane(0,.916f),colored(paint,.73f));
            if (side) {
                const float split=shape.rearGlass<-1.5f?.535f:.404f;
                trim(pane(split,0),pane(split+.037f,0),pane(split+.042f,1),pane(split,1),soot);
            }
            if (shattered) {
                // Jagged safety-glass teeth remaining at the seals.
                for (int k=0;k<6;++k) {
                    const float u=post+(.958f-post)*float(k)/6.f;
                    const float v=k%2?.032f:.952f;
                    const float h=.068f+.34f*noise(key+uint32_t(k)+1u);
                    const V3 lift=n*.018f;
                    const auto tip=pane(u+.033f,v+(k%2?h:-h))+n*(.069f*noise(key+uint32_t(k))-.035f);
                    tri(pane(u,v)+lift,pane(u+.113f,v)+lift,tip,k%3?glass:shard,n);
                    tri(pane(u+.113f,v)+lift,pane(u+.12f,v)+lift,tip,rim,n);
                }
            } else {
                const V3 p0=pane(.35f+.33f*noise(key+2),.38f)+n*.023f;
                for (int k=0;k<5;++k) {
                    const V3 point=pane(.18f+.15f*float(k),k%2?.12f:.892f)+n*.021f;
                    const V3 kink=rf::mix(p0,point,.47f)+up*(k%2?.036f:-.031f);
                    tri(p0,kink,p0+V3{.008f,.009f,.012f},shard,n);
                    tri(kink,point,kink+V3{.007f,.007f,.008f},shard,n);
                }
                // Grease-pencil cross on glass awaiting removal.
                if (noise(key+8)>.54f) {
                    const V3 lift=n*.022f;
                    const Color mark{.846f,.588f,.097f};
                    const auto line=[&](float x,float y) {
                        face(pane(x,.51f)+lift,pane(x+.023f,.51f)+lift,pane(y+.022f,.8f)+lift,
                             pane(y,.8f)+lift,mark,n);
                    };
                    line(.683f,.801f);line(.815f,.69f);
                }
            }
            if (!side && s>0) {
                for (int i=0;i<2;++i) {
                    if (noise(637u+unsigned(i))<.32f) continue;
                    const float u=.064f+.43f*float(i);
                    const float v=.08f+.53f*noise(639u+unsigned(i));
                    const V3 pivot=pane(u+.338f,.033f)+n*.018f;
                    const V3 blade=pane(u,v)+n*.033f;
                    const V3 tip=pane(u+.326f,.156f)+n*.033f;
                    const V3 mid=rf::mix(blade,tip,.45f);
                    face(pivot,pivot+up*.022f,mid+up*.017f,mid,iron,n);
                    face(blade,tip,tip+up*.018f,blade+up*.018f,rubber,n);
                }
            }
        }
        if (open) interior();
    }
    void door(float s,int j) const {
        const V3 n{s,0,0};
        const V3 ll{s*(shape.width-.051f),.136f,-1.f},lr{ll.x,ll.y,1.f};
        const V3 tl=belt(s,-1),tr=belt(s,1);
        const uint32_t key=200u+uint32_t(j)*11u;
        const int missing=noise(key)<.27f?int(noise(key+1)*2.f):-1;
        if (lod) {
            const V3 bl=rf::mix(ll,lr,.5f),br=rf::mix(tl,tr,.5f);
            face(ll,bl,br,tl,missing==0?soot:paint,n);
            face(bl,lr,tr,br,missing==1?soot:paint,n);
            return;
        }
        const V3 l=rf::mix(ll,tl,.135f),r=rf::mix(lr,tr,.135f);
        face(ll,lr,r,l,rot,n);
        peel(ll,lr,r,n,key+3);
        for (int i=0;i<2;++i) {
            const float u=.5f*float(i);
            const auto a=rf::mix(l,r,u),b=rf::mix(l,r,u+.5f);
            const auto c=rf::mix(tl,tr,u+.5f),d=rf::mix(tl,tr,u);
            if (i==missing) {
                const V3 in=n*(-.121f);
                face(a,b,b+in,a+in,iron,up);
                face(a,d,d+in,a+in,rot,{0,0,1});
                face(b,c,c+in,b+in,rot,{0,0,-1});
                face(d,c,c+in,d+in,iron,up);
                face(a+in,b+in,c+in,d+in,voidBlack,n);
                for (float v:{.22f,.77f})
                    face(rf::mix(a,d,v),rf::mix(a,d,v+.084f),rf::mix(a,d,v+.088f)+V3{0,0,.097f},
                         rf::mix(a,d,v)+V3{0,0,.115f},rim,n);
                face(rf::mix(a,d,.42f)+in*.7f,rf::mix(a,d,.493f)+in*.7f,
                     rf::mix(b,c,.25f)+in*.7f,rf::mix(b,c,.206f)+in*.7f,iron,n);
                // Stripped door with crossed regulator arms, an exposed latch
                // and a frayed loom left hanging from the window channel.
                const auto inside=[&](float x,float y) {
                    return rf::mix(rf::mix(a,b,x),rf::mix(d,c,x),y)+in*.55f;
                };
                face(inside(.1f,.19f),inside(.16f,.19f),inside(.72f,.91f),inside(.67f,.91f),rot,n);
                face(inside(.79f,.24f),inside(.84f,.24f),inside(.28f,.91f),inside(.21f,.91f),iron,n);
                face(inside(.11f,.86f),inside(.79f,.86f),inside(.79f,.93f),inside(.11f,.93f),rim,n);
                face(inside(.91f,.58f),inside(1,.58f),inside(1,.72f),inside(.91f,.72f),rim,n);
                const V3 wire=inside(.75f,.91f)+n*.022f;
                const V3 elbow=wire+V3{0,-.256f,-.076f};
                const V3 end=elbow+V3{0,-.138f,.054f};
                const V3 w{0,0,.019f};
                face(wire,elbow,elbow+w,wire+w,oxide,n);
                face(elbow,end,end+w,elbow+w,oxide,n);
                face(end-w,end+w*2.f,end+w*2.f-up*.049f,end-w-up*.049f,chalk,n);
                continue;
            }
            const bool dent=s==hitSide && (i==1)==(hitEnd>0);
            const auto p=(a+b+c+d)*.25f-n*(dent?.22f*crush:.019f);
            const Color skin=noise(key+5+uint32_t(i))<.192f?iron:paint;
            tri(a,b,p,colored(skin,.77f),n); tri(b,c,p,skin,n);
            tri(c,d,p,skin,n); tri(d,a,p,colored(skin,.89f),n);
            peel(a,b,p,n,key+7+uint32_t(i)); if (dent) peel(d,a,p,n,key);
            face(c+n*.002f,b+n*.002f,b+V3{0,0,-.013f},c+V3{0,0,-.013f},soot,n);
            const V3 h=d+V3{0,-.101f,.081f};
            face(h,h+V3{0,0,.162f},h+V3{0,.032f,.162f},h+V3{0,.032f,0},rim,n);
            // Each scratch stays on its own deformed triangle, including
            // the deep side intrusion. Avoid a floating straight decal.
            if (dent || noise(650u+uint32_t(i+j*2))<.42f) {
                for (int k=0;k<4;++k) {
                    const float t=.24f+.149f*float(k);
                    const V3 from=rf::mix(d,p,t)+n*.004f;
                    const V3 v=rf::mix(c,p,t)+n*.004f;
                    const V3 start=rf::mix(from,v,.132f*noise(key+24u+unsigned(k)));
                    const V3 end=rf::mix(from,v,.71f+.26f*noise(key+34u+unsigned(k)));
                    tri(start,end,start+(p-start)*.083f,k%2?rot:rim,n);
                }
            }
            for (int k=0;k<3;++k) {
                const float t=.13f+.272f*float(k);
                const V3 v=rf::mix(a,b,t)+n*.005f;
                tri(v,rf::mix(a,b,t+.127f)+n*.005f,
                    rf::mix(v,p,.052f+.37f*noise(key+42u+unsigned(k+i*4))),k==1?rot:oxide,n);
            }
        }
    }
    void wheel(float s,float e,unsigned index) const {
        const V3 n{s,0,0};
        const bool present=noise(320+index)>.45f;
        const V3 centre{(shape.width-.067f)*s,.298f,e*1.392f};
        if (lod>1) {
            V3 c=centre+n*.08f;
            face(c+V3{0,-.298f,-.265f},c+V3{0,-.298f,.265f},
                 c+V3{0,.242f,.311f},c+V3{0,.242f,-.311f},present?rubber:soot,n);
            return;
        }
        // Six-sided dark holes at medium distance, rolled arches and visible tubs nearby.
        const V3 sill{s*(shape.width-.051f),.136f,e};
        const V3 foot=bend((shape.width-.122f)*s,.166f,2.14f*e);
        const int steps=lod?4:8;
        V3 prev=sill,top=belt(s,e);
        bool crossed=false;
        for (int i=0;i<=steps+1;++i) {
            const float a=rf::pi*float(i)/float(steps);
            const float z=1.392f-.374f*std::cos(a);
            const auto v=i>steps?foot:V3{shape.width*s,.284f+.364f*std::sin(a),z*e};
            const float edge=i>steps?2.14f*e:e*z;
            const auto h=belt(s,edge);
            if (!crossed && edge<shape.rearGlass) {
                tri(top,h,belt(s,shape.rearGlass),paint,n+up);
                crossed=true;
            }
            if (lod) {
                tri(prev,v,centre,voidBlack,n);
                tri(prev,v,h,paint,n); tri(prev,h,top,paint,n);
            } else {
                const auto lip=[&](V3 p){ return p-n*.133f; };
                tri(lip(prev),lip(v),centre-n*.133f,voidBlack,n);
                face(prev,v,lip(v),lip(prev),soot,centre-(prev+v)*.5f);
                const auto p=rf::mix(prev,top,.18f);
                const auto q=rf::mix(v,h,.18f);
                face(prev,v,q,p,(i+index)%4==0?rot:colored(paint,.72f),n);
                face(p,q,h,top,paint,n);
                if (i==1 || i==steps) peel(p,q,h,n,index+uint32_t(i));
            }
            prev=v;top=h;
        }
        if (!present) {
            // Blocks under the sill keep stripped shells resting on the ground.
            const V3 p{(shape.width-.097f)*s,0,e*.96f}, q=p-V3{0,0,e*.247f};
            const V3 a=p-n*.218f,b=q-n*.218f,h=up*.143f;
            face(p,q,q+h,p+h,iron,n);
            face(a,p,p+h,a+h,soot,{0,0,e});
            face(b,q,q+h,b+h,soot,{0,0,-e});
            if (lod) return;
            face(a,b,b+h,a+h,iron,n*(-1.f));
            face(a,b,q,p,soot,up*(-1.f));
        }
        const bool flat=present && noise(660u+index)<.47f;
        const int sides=lod?6:12;
        const auto disc=[&](int i,float radius,float x){
            const float a=2*rf::pi*float(i)/float(sides)-(lod?.5f*rf::pi:0.f);
            const float y=std::sin(a)*radius;
            const float spread=flat && !lod && y<-.232f?1.31f:1.f;
            return centre+V3{x*s,spread>1.f?-.298f:std::max(-.298f,y),
                             std::cos(a)*radius*spread/shape.lengthScale};
        };
        const Color hub=noise(330+index)<.55f?rot:iron;
        for (int i=0;i<sides;++i) {
            if (lod) {
                tri(centre+n*.076f,disc(i,.314f,.076f),disc(i+1,.314f,.076f),rubber,n);
                continue;
            }
            if (present) {
                const V3 a=disc(i,.317f,.095f),b=disc(i+1,.317f,.095f);
                face(a,b,b-n*.205f,a-n*.205f,rubber,a+b-centre*2.f);
                face(a,b,disc(i+1,.199f,.102f),disc(i,.199f,.102f),rubber,n);
                face(disc(i,.199f,.102f),disc(i+1,.199f,.102f),disc(i+1,.158f,.065f),
                    disc(i,.158f,.065f),noise(680u+index*12u+unsigned(i))<.24f?oxide:rim,n);
                tri(centre+n*.081f,disc(i,.158f,.065f),disc(i+1,.158f,.065f),hub,n);
                if (i%2==0)
                    face(disc(i,.139f,.076f),disc(i+1,.139f,.076f),disc(i+1,.092f,.083f),
                        disc(i,.092f,.083f),voidBlack,n);
                if (noise(750u+index*12u+unsigned(i))<.32f && i!=8 && i!=9) {
                    const auto mid=rf::mix(a,b,.5f)+n*.003f;
                    tri(mid,mid+(b-a)*.31f,disc(i,.215f,.102f),iron,n);
                }
            } else {
                const auto a=disc(i,.144f,.017f),b=disc(i+1,.144f,.017f);
                face(a,b,b-n*.142f,a-n*.142f,soot,a+b-centre*2.f);
                face(a,b,disc(i+1,.071f,.04f),disc(i,.071f,.04f),hub,n);
                tri(centre+n*.062f,disc(i,.071f,.04f),disc(i+1,.071f,.04f),rim,n);
            }
        }
        if (lod) return;
        // Wheel nuts on the remaining steel rims and empty studs on the rotors.
        const float stud=present?.094f:.064f;
        const V3 dz{0,0,.023f};
        for (int i=0;i<12;i+=3) {
            const V3 p=disc(i,.041f,stud)-up*.011f-dz*.5f;
            face(p,p+dz,p+dz+up*.022f,p+up*.022f,present?soot:rot,n);
        }
        if (!present) {
            const V3 q=centre-n*.044f;
            face(q+V3{0,.08f,-.04f},q+V3{0,.342f,-.05f},q+V3{0,.342f,.05f},
                 q+V3{0,.08f,.04f},iron,n);
            // Stagger the coil windings in depth across the damper. Missing
            // callipers leave a brake line hanging beside the rusted disc.
            const int turns=noise(805u+index)<.3f?2:4;
            const V3 cap=up*.015f;
            for (int i=0;i<turns;++i) {
                const V3 p=q+V3{.068f*s,.162f+.042f*float(i),-.081f};
                const V3 r=p+V3{0,.023f,.162f};
                const V3 t=p+up*.042f-n*.121f;
                face(p,r,r+cap,p+cap,i%2?oxide:rot,n);
                face(r,t,t+cap,r+cap,rot,{0,0,1});
            }
            const V3 p=centre+V3{.044f*s,-.062f,e*.087f};
            const V3 w{0,0,e*.078f};
            if (noise(815u+index)>.39f) {
                const V3 rise=up*.142f;
                face(p,p+w,p+w+rise,p+rise,rot,n);
                face(p+w,p+w+rise,p+w+rise-n*.112f,p+w-n*.112f,iron,{0,0,e});
                face(p+rise,p+w+rise,p+w+rise-n*.112f,p+rise-n*.112f,oxide,up);
            } else {
                const V3 anchor=q+up*.204f,end=p+w*1.41f,tip=p-up*.141f;
                face(anchor,end,end+dz,anchor+dz,rim,n);
                face(end,tip,tip+dz,end+dz,rot,n);
            }
        }
    }
    void engineParts() const {
        const float h=shape.belt;
        // Bent exhaust runners from the block into the shadowed side of the
        // bay. The other side sometimes retains a battery and terminal clamps.
        const float s=-hitSide;
        const V3 w{0,0,.051f};
        const int runners=noise(825)<.34f?2:4;
        for (int i=0;i<runners;++i) {
            const float z=1.293f+.104f*float(i);
            const auto part=[&](V3 p,V3 q,Color color) {
                face(p,q,q+w,p+w,color,up+V3{s,0,0});
                face(p,q,q-up*.035f,p-up*.035f,iron,{0,0,-1});
                face(p+w,q+w,q+w-up*.035f,p+w-up*.035f,rot,{0,0,1});
            };
            const V3 a{.035f*s,h-.05f,z},b{.137f*s,h+.054f,z};
            const V3 c{.301f*s,h+.048f,z},d{.387f*s,h-.14f,z};
            part(a,b,iron); part(b,c,i==1?oxide:rim); part(c,d,iron);
        }
        if (noise(826)>.24f) {
            const V3 a{-.376f*s,h+.043f,1.235f},b{-.591f*s,a.y,a.z};
            const V3 c=b+w*5.f,d=a+w*5.f;
            face(a,b,c,d,rubber,up);
            for (auto edge:std::array{std::pair{a,b},std::pair{b,c},std::pair{c,d},std::pair{d,a}})
                face(edge.first,edge.second,edge.second-up*.171f,edge.first-up*.171f,
                     soot,(edge.first+edge.second-a-c)*.5f);
            const V3 strap=rf::mix(a,d,.42f)+up*.005f,t=rf::mix(b,c,.42f)+up*.005f;
            face(strap,t,t+w,strap+w,iron,up);
            for (int k=0;k<2;++k) {
                const V3 p=rf::mix(a,d,k?.077f:.754f)+V3{-.025f*s,.008f,0};
                const V3 q=p+V3{-.049f*s,0,0};
                face(p,q,q+w,p+w,k?oxide:rim,up);
                const V3 bend1=p+V3{.097f*s,.026f,.027f};
                const V3 plug=rf::mix(a,d,.68f)+V3{.193f*s,-.089f,0};
                const V3 lead=w*.34f;
                face(p,bend1,bend1+lead,p+lead,k?rot:rubber,up);
                face(bend1,plug,plug+lead,bend1+lead,k?rot:rubber,up);
            }
        }
        // Bundled coolant hose, with a bright clamp above the radiator.
        const std::array<V3,5> hose{{{-.28f*s,h-.105f,1.42f},{-.36f*s,h+.033f,1.54f},
            {-.39f*s,h+.058f,1.64f},{-.345f*s,h+.048f,1.745f},{-.29f*s,h-.05f,1.77f}}};
        const V3 acrossHose{.034f,0,0},high{0,.029f,0};
        for (unsigned j=1;j<hose.size();++j) {
            const V3 start=hose[j-1],end=hose[j];
            face(start,end,end+acrossHose,start+acrossHose,rubber,up);
            face(start,end,end-high,start-high,soot,{-1,0,0});
            face(start+acrossHose,end+acrossHose,end+acrossHose-high,start+acrossHose-high,soot,{1,0,0});
            if (j==3u) {
                const auto p=rf::mix(start,end,.4f)+up*.004f,q=rf::mix(start,end,.6f)+up*.004f;
                face(p,q,q+acrossHose,p+acrossHose,rim,up);
            }
        }
        // The radiator stops short of the pushed-in front corner.
        const V3 p{-.405f,h-.029f,1.731f},q{.405f,h-.029f,1.731f};
        const V3 depth=w*1.82f;
        face(p,q,q+depth,p+depth,voidBlack,up);
        face(p,q,q-up*.14f,p-up*.14f,iron,{0,0,-1});
        face(p+depth,q+depth,q+depth-up*.14f,p+depth-up*.14f,iron,{0,0,1});
        for (int i=0;i<15;++i) {
            const V3 v=rf::mix(p,q,.017f+.066f*float(i))+up*.006f;
            const V3 dx{.024f,0,0};
            face(v,v+dx,v+dx+depth,v+depth,i%5?iron:rim,up);
        }
    }
    // Hand-painted inventory number on the tailgate or surviving plate.
    // Build the strokes into the row without separate text batches.
    void lotTag(V3 start,V3 right,V3 rise,V3 n,Color ink) const {
        constexpr unsigned strokes[]{63,6,91,79,102,109,125,7,127,111};
        unsigned value=seed%1000u;
        for (int k=0;k<3;++k,value/=10u) {
            const V3 p=start+right*(.98f*float(2-k));
            const unsigned mask=strokes[value%10u];
            const auto stroke=[&](int bit,float u,float v,float width,float length) {
                if ((mask&(1u<<bit))==0u) return;
                const V3 a=p+right*u+rise*v,b=a+right*width;
                face(a,b,b+rise*length,a+rise*length,ink,n);
            };
            stroke(0,.05f,.88f,.58f,.12f); stroke(1,.53f,.47f,.15f,.47f);
            stroke(2,.53f,.05f,.15f,.47f); stroke(3,.05f,0,.58f,.12f);
            stroke(4,0,.05f,.15f,.47f); stroke(5,0,.47f,.15f,.47f);
            stroke(6,.05f,.44f,.58f,.12f);
        }
    }
    void endPanel(float e) const {
        const bool fore=e>0;
        const V3 n{0,0,e};
        const float z=2.14f*e,back=fore?1.f:shape.rearGlass;
        const auto l=belt(-1,z),r=belt(1,z),a=belt(-1,back),b=belt(1,back);
        const auto f=bend(.122f-shape.width,.166f,z),g=bend(shape.width-.122f,.166f,z);
        const auto at=[&](float x,float y,float off){
            return rf::mix(rf::mix(f,g,x),rf::mix(l,r,x),y)+n*off;
        };
        const auto strip=[&](float x,float y,float w,float h,float off,Color col){
            face(at(x,y,off),at(x+w,y,off),at(x+w,y+h,off),at(x,y+h,off),col,n);
        };
        const bool robbed=noise(fore?434:435)<.45f;
        const auto lens=fore?chalk:Color{.476f,.042f,.021f};
        if (lod>1) {
            face(f,g,r,l,colored(paint,.66f),n);
            face(l,r,b,a,paint,up);
            strip(.09f,.47f,.82f,.34f,.045f,soot);
            return;
        }
        const float damage=e==hitEnd?crush:.19f;
        V3 fold=(l+r+a+b)*.25f+V3{hitSide*.22f,.186f*damage,0};
        fold.y=std::min(fold.y,height-.032f);
        const bool bare=fore && noise(436)<.34f;
        const auto panel=bare?soot:paint;
        if (bare && !lod) {
            // Form the well from the damaged wing edges. Its recessed floor
            // keeps the block and hoses visible even on a deeply folded nose.
            const auto inner=[&](V3 p,float fraction) {
                return rf::mix(p,(a+b+l+r)*.25f,fraction)-up*.018f;
            };
            const auto al=inner(a,.101f),ar=inner(b,.101f);
            const auto fl=inner(l,.153f),fr=inner(r,.153f);
            face(a,b,ar,al,iron,up);
            face(b,r,fr,ar,colored(paint,.82f),up);
            face(r,l,fl,fr,rot,up);
            face(l,a,al,fl,colored(paint,.76f),up);
            const auto bottom=[&](V3 v) { return V3{v.x*.94f,shape.belt-.385f,v.z}; };
            for (auto edge:std::array{std::pair{al,ar},std::pair{ar,fr},
                                    std::pair{fr,fl},std::pair{fl,al}}) {
                const auto p=edge.first,q=edge.second;
                face(p,q,bottom(q),bottom(p),iron,fold-(p+q)*.5f);
            }
            face(bottom(al),bottom(ar),bottom(fr),bottom(fl),voidBlack,up);
            for (float t:{.21f,.54f,.85f}) {
                const auto latch=rf::mix(fl,fr,t)+up*.007f;
                const V3 w{.069f,0,0},len{0,.008f,.061f};
                face(latch,latch+w,latch+w+len,latch+len,rim,up);
            }
        } else {
            if (bare) fold.y-=.255f;
            tri(a,b,fold,panel,up); tri(b,r,fold,colored(panel,.86f),up);
            tri(l,r,fold,colored(panel,.75f),up);tri(l,a,fold,panel,up);
        }
        face(f,g,r,l,robbed?soot:colored(paint,.83f),n);
        if (lod) {
            strip(.22f,.34f,.56f,.48f,.026f,voidBlack);
            for (float x:{.025f,.768f}) strip(x,.53f,.21f,.31f,.031f,robbed?iron:lens);
            return;
        }
        // A missing hood reveals the radiator core, top rails and remaining engine parts.
        if (bare) {
            // Some shells still have a torn bonnet pinned back on its surviving hinge.
            if (noise(433)<.54f && height>shape.belt+.34f) {
                const V3 hinge=hitSide<0?a:b;
                const V3 stop=hitSide<0?l:r;
                const V3 root=rf::mix(a,b,hitSide<0?.423f:.577f);
                const V3 tip=rf::mix(hinge,stop,.67f)+up*.263f;
                const V3 curl=tip-V3{hitSide*.338f,-.084f,.185f};
                face(hinge,tip,curl,root,colored(paint,.77f),up);
                const V3 inner{0,-.008f,0};
                face(hinge+inner,root+inner,curl+inner,tip+inner,rot,up*(-1.f));
                peel(hinge,tip,curl,up,499);
                const V3 torn=curl+V3{-.072f*hitSide,-.096f,-.073f};
                tri(root,curl,torn,oxide,up);
                tri(torn+inner,curl+inner,root+inner,iron,up*(-1.f));
            }
            // The firewall and its corroded seam remain visible at the
            // back of the gutted bay, with two cable runs and a brake line.
            const auto wall=[&](float x,float h,float depth){return V3{x,shape.belt+h,depth};};
            face(wall(-.64f,-.21f,1.19f),wall(.64f,-.21f,1.19f),
                 wall(.64f,.026f,1.085f),wall(-.64f,.026f,1.085f),iron,n);
            face(wall(-.64f,.026f,1.085f),wall(.64f,.026f,1.085f),
                 wall(.64f,.026f,1.124f),wall(-.64f,.026f,1.124f),rot,up);
            for (int i=0;i<3;++i) {
                const float y=.012f-float(i)*.031f;
                face(wall(-.4f,y,1.148f),wall(.44f,y-.015f,1.187f),
                     wall(.44f,y-.024f,1.187f),wall(-.4f,y-.01f,1.148f),i?rubber:rim,n);
            }
            for (int j=-1;j<=1;++j) {
                const float x=float(j)*.229f;
                const auto core=[&](float xx,float zz,float h){return V3{x+xx,shape.belt+h,1.49f+zz};};
                const auto c=core(-.098f,-.236f,-.052f),d=core(.098f,-.236f,-.052f);
                const auto p=core(.098f,.236f,-.052f),q=core(-.098f,.236f,-.052f);
                face(c,d,p,q,j==0?rim:iron,up);
                for (auto v:std::array{std::pair{c,d},std::pair{d,p},std::pair{p,q},std::pair{q,c}})
                    face(v.first,v.second,v.second-up*.21f,v.first-up*.21f,iron,(v.first+v.second)*.5f-core(0,0,0));
                for (int k=-2;k<=2;++k) {
                    const float t=float(k)*.082f;
                    face(core(-.096f,t,-.045f),core(.096f,t,-.045f),core(.096f,t+.021f,-.045f),
                         core(-.096f,t+.021f,-.045f),soot,up);
                }
            }
            engineParts();
        } else {
            peel(l,r,fold,up,450); peel(a,b,fold,up,457);
            if (e==hitEnd || noise(440)<.24f) {
                const V3 kink=rf::mix(fold,hitSide<0?l:r,.29f+.37f*noise(476))+up*.005f;
                tri(kink,fold+up*.008f,fold+V3{.044f,.008f,0},rim,up);
            }
        }
        strip(.229f,.318f,.542f,.55f,.041f,voidBlack);
        if (fore) {
            for (int i=0;i<10;++i) {
                const float x=.256f+.054f*float(i);
                const float dx=robbed && i>4?.06f*noise(840u+unsigned(i))-.04f:0.f;
                const float y=robbed && i>4?.42f+.41f*noise(850u+unsigned(i)):.843f;
                face(at(x,.352f,.047f),at(x+.012f,.352f,.047f),at(x+.012f+dx,y,.047f),
                     at(x+dx,y,.047f),robbed?rot:soot,n);
            }
            for (int i=0;i<5;++i) {
                const float y=.399f+float(i)*.091f;
                strip(.254f,y,robbed?.21f:.49f,.029f,.054f,i%2?iron:rim);
            }
        } else {
            strip(.377f,.43f,.246f,.232f,.058f,iron);
            strip(.393f,.456f,.209f,.181f,.064f,robbed?rot:chalk);
            const auto p=at(.577f,.479f,.071f);
            lotTag(p,at(.518f,.479f,.071f)-p,at(.577f,.613f,.071f)-p,n,robbed?chalk:soot);
            for (float x:{.402f,.578f}) strip(x,.568f,.014f,.039f,.073f,soot);
        }
        for (float x:{.036f,.774f}) {
            const bool smashed=robbed || (damage>.5f && (x>.5f)==(hitSide>0));
            strip(x,.523f,.19f,.32f,.048f,soot);
            if (smashed) {
                strip(x+.022f,.579f,.149f,.204f,.053f,voidBlack);
                strip(x+.086f,.63f,.048f,.104f,.058f,iron);
                tri(at(x+.177f,.802f,.06f),at(x+.057f,.825f,.06f),at(x+.15f,.747f,.063f),shard,n);
                tri(at(x,.525f,.057f),at(x+.126f,.55f,.057f),at(x+.004f,.717f,.057f),lens,n);
                const V3 p=at(x+.131f,.654f,.055f),q=at(x+.078f,.324f,.097f);
                face(p,p+V3{.011f,0,0},q+V3{.011f,0,0},q,oxide,n);
                const V3 w{.032f,0,0};
                face(q-w,q+w,q+w-up*.05f,q-w-up*.05f,rim,n);
            } else {
                strip(x+.015f,.574f,.153f,.24f,.056f,lens);
                strip(x+.042f,.622f,.023f,.187f,.062f,oxide);
                strip(x+.015f,.574f,.153f,.041f,.062f,fore?rim:rot);
                const auto p=at(x+.119f,.72f,.063f);
                tri(at(x+.072f,.811f,.063f),p,p-up*.019f,iron,n);
                tri(at(x+.149f,.593f,.063f),p,p-up*.019f,iron,n);
            }
        }
        const V3 u=at(.017f,.259f,.09f)-up*(hitSide<0?.146f*damage:0.f);
        const V3 v=at(.982f,.259f,.09f)-up*(hitSide>0?.146f*damage:0.f);
        const V3 h=at(.54f,.242f,.034f);
        for (auto ends:std::array{std::pair{u,h},std::pair{h,v}}) {
            const auto p=ends.first,q=ends.second;
            face(p,q,q+up*.081f,p+up*.081f,robbed?rot:iron,n);
            face(p+up*.081f,q+up*.081f,q+up*.081f-n*.095f,p+up*.081f-n*.095f,rim,up);
        }
        peel(f,g,r,n,461);
    }
    void body() const {
        cabin();
        for (float e:{-1.f,1.f}) endPanel(e);
        unsigned index=0;
        for (float s:{-1.f,1.f}) {
            if (lod>1) {
                const auto tip=[&](float e){return bend((shape.width-.122f)*s,.166f,2.14f*e);};
                const auto a=belt(s,shape.rearGlass),b=belt(s,1.f),p=tip(-1),q=tip(1);
                const V3 n{s,0,0};
                tri(p,belt(s,-2.14f),a,paint,n);
                face(p,a,b,q,paint,n);
                tri(q,b,belt(s,2.14f),paint,n);
            } else door(s,s>0?1:0);
            for (float e:{-1.f,1.f}) wheel(s,e,index++);
        }
        // A closed floorpan is visible from below on piles and storage racks.
        const float u=shape.width-.051f;
        const V3 down{0,-1,0};
        face({-u,.136f,-1},{u,.136f,-1},{u,.136f,1},{-u,.136f,1},soot,down);
        for (float e:{-1.f,1.f}) {
            const V3 a=bend(.122f-shape.width,.166f,2.14f*e);
            const V3 b=bend(shape.width-.122f,.166f,2.14f*e);
            face({-u,.136f,e},{u,.136f,e},b,a,soot,down);
            if (!lod) {
                // Both rails and the differential housing can be seen under the axles.
                const V3 c{-.266f,.105f,e*1.52f},d{.266f,c.y,c.z};
                const V3 v{0,0,e*(-.231f)};
                face(c,d,d+v,c+v,iron,down);
                face(c,d,d+up*.112f,c+up*.112f,rot,{0,0,e});
                face(c+v,d+v,d+v+up*.112f,c+v+up*.112f,iron,{0,0,-e});
                const V3 l{e*.453f,.118f,-1.43f},r{l.x,l.y,1.43f},w{.097f,0,0};
                face(l,r,r+w,l+w,rot,down);
                face(l,r,r+up*.093f,l+up*.093f,iron,{-1,0,0});
                face(l+w,r+w,r+w+up*.093f,l+w+up*.093f,iron,{1,0,0});
            }
        }
    }
};

inline Silhouette silhouette(uint32_t seed) {
    return shapes[int(random01(seed+0x1253u)*5.f)];
}

} // namespace shells

inline float wreckHeight(uint32_t seed) {
    const auto body=shells::silhouette(seed);
    const float crush=random01(seed+0x5c31u);
    return body.height-.41f*crush*crush;
}

// Emit directly into the caller's spatial tile. No random state, one vertex-colour finish.
inline void wreck(MeshBuilder& m,V3 base,float yaw,uint32_t seed,int lod) {
    const float c=std::cos(yaw),s=std::sin(yaw);
    const auto paint=shells::enamel[int(random01(seed+0x474u)*12.f)];
    const float crush=random01(seed+0x5c31u);
    shells::Build{m,base,{c,0,-s},{s,0,c},seed,lod,shells::silhouette(seed),
        colored(paint,.64f+.35f*random01(seed+27)),wreckHeight(seed),
        random01(seed+18)<.5f?-1.f:1.f,random01(seed+87)<.58f?1.f:-1.f,.34f+.66f*crush}.body();
}

} // namespace relay::scenery::salvage
