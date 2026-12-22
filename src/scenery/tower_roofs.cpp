#include "architecture.hpp"
#include "roof_profiles.hpp"
#include "windows.hpp"
#include "tower_massing.hpp"
#include "sign_atlas.hpp"
#include "props.hpp"

namespace relay::scenery {

void buildSlopedRoof(Art& a,float w,float d,float h,Finish wall,Color coat,unsigned seed,const RoofPlan& plan,
                     bool trim,MeshBuilder* silhouette) {
    const float half=(plan.across?d:w)*.5f,run=(plan.across?w:d)*.5f;
    const float peak=std::max(.35f,plan.rise);
    const auto at=[&](float x,float y,float z) {
        return plan.across?V3{z,h+y,-x}:V3{x,h+y,z};
    };
    const V3 along=plan.across?V3{1,0,0}:V3{0,0,1};
    const V3 across=plan.across?V3{0,0,-1}:V3{1,0,0};
    const bool seams=plan.form==RoofForm::Sawtooth || plan.form==RoofForm::Shed || plan.form==RoofForm::RaisedRidge;
    const auto tile=seams?StandingSeamRoof:plan.form==RoofForm::Gambrel?TerracottaRoof:
        std::array{SuburbanShingles,TerracottaRoof,RoofTile,StandingSeamRoof}[seed/17u%4u];
    const Color slate=tile==TerracottaRoof?Color{.94f,.81f,.72f,1}:Color{.70f,.75f,.79f,1};
    const auto mesh=[&](Finish slot)->MeshBuilder& { return silhouette?*silhouette:a.bucket[slot]; };
    const auto plane=[&](V3 p,V3 q,V3 r,V3 s) {
        mesh(tile).quad(p,q,r,s,silhouette?colored(coat,.73f):slate,{0,1,0});
    };
    // A continuous return below the sloped overhang stops light leaks at
    // the eaves. Use the existing roof batch, also on instanced cottages.
    const auto fascia=[&](V3 p,V3 q,V3 outward) {
        if (silhouette) return;
        const V3 drop{0,.118f,0};
        mesh(tile).quad(p,q,q-drop,p-drop,colored(slate,.66f),outward);
    };
    const auto end=[&](float z,float l,float r,float top,float height) {
        mesh(wall).triangle(at(l,0,z),at(r,0,z),at(top,height,z),coat,along*std::copysign(1.f,z),
            {l,h},{r,h},{top,h+height});
    };
    // Extend the terminal slopes beyond each wall at their actual pitch.
    const auto profile=[&](const auto& points) {
        for (std::size_t i=1;i<points.size();++i) {
            const auto [l,low]=points[i-1];
            const auto [r,high]=points[i];
            const float dx=.26f;
            const float slope=(high-low)/(r-l);
            const float x0=l-(i==1?dx:0.f),x1=r+(i+1==points.size()?dx:0.f);
            const float y0=low+slope*(x0-l),y1=high+slope*(x1-r);
            const auto a0=at(x0,y0,-run),a1=at(x0,y0,run),b0=at(x1,y1,-run),b1=at(x1,y1,run);
            plane(a0,a1,b1,b0);
            fascia(a0,b0,along*-1.f);
            fascia(a1,b1,along);
            if (i==1) fascia(a0,a1,across*-1.f);
            if (i+1==points.size()) fascia(b0,b1,across);
            if (!silhouette && (i==1 || i+1==points.size())) {
                const auto outer=i==1?a0:b0;
                const auto outerEnd=i==1?a1:b1;
                const float edge=i==1?l:r;
                const V3 drop{0,.118f,0};
                mesh(tile).quad(outer-drop,outerEnd-drop,at(edge,i==1?low:high,run)-drop,
                    at(edge,i==1?low:high,-run)-drop,colored(slate,.56f),{0,-1,0});
            }
            for (float z:{-run,run})
                mesh(wall).quad(at(l,0,z),at(r,0,z),at(r,high,z),at(l,low,z),coat,along*std::copysign(1.f,z));
        }
        for (auto [x,y]:{points.front(),points.back()}) {
            if (y>0.f)
                mesh(wall).quad(at(x,0,-run),at(x,0,run),at(x,y,run),at(x,y,-run),coat,across*std::copysign(1.f,x));
            if (trim)
                a.beam(WeatheredMetal,at(x,y-.07f,-run),at(x,y-.07f,run),.13f,.106f,colored(slate,.75f));
        }
    };
    if (plan.form==RoofForm::Saltbox) {
        profile(std::array{std::pair{-half,0.f},std::pair{half*.255f,peak},std::pair{half,.10f*peak}});
        return;
    }
    if (plan.form==RoofForm::Gambrel) {
        profile(std::array{std::pair{-half,0.f},std::pair{-half*.66f,peak*.74f},std::pair{0.f,peak*1.14f},
            std::pair{half*.66f,peak*.74f},std::pair{half,0.f}});
        return;
    }
    if (plan.form==RoofForm::RaisedRidge) {
        profile(raisedRidge(half,peak));
        return;
    }
    if (plan.form==RoofForm::Mansard) {
        const auto ring=[&](float scale,float y) {
            const float x=scale*half,z=scale*run;
            return std::array{at(-x,y,-z),at(-x,y,z),at(x,y,z),at(x,y,-z)};
        };
        const auto lower=ring(1.f,0.f),breakLine=ring(.82f,h*.235f),cap=ring(.57f,h*.29f);
        for (std::size_t side=0;side<lower.size();++side) {
            const auto next=(side+1u)%lower.size();
            plane(lower[side],lower[next],breakLine[next],breakLine[side]);
            plane(breakLine[side],breakLine[next],cap[next],cap[side]);
            if (trim) a.beam(WeatheredMetal,breakLine[side],breakLine[next],.078f,.082f,colored(slate,.76f));
        }
        plane(cap[0],cap[1],cap[2],cap[3]);
        return;
    }
    if (plan.form==RoofForm::Sawtooth) {
        const unsigned teeth=half>=7.f?3u:2u;
        const float rise=peak*.64f;
        const bool reversed=plan.offset<0.f;
        const float direction=reversed?-1.f:1.f;
        for (unsigned i=0;i<teeth;++i) {
            const float low=direction*rf::mix(-half,half,float(i)/float(teeth));
            const float high=direction*rf::mix(-half,half,float(i+1u)/float(teeth));
            plane(at(low,0,-run),at(low,0,run),at(high,rise,run),at(high,rise,-run));
            mesh(Glass).quad(at(high,0,-run),at(high,0,run),at(high,rise,run),
                at(high,rise,-run),{.69f,.84f,.90f,1},across*direction);
            for (float z:{-run,run}) end(z,low,high,high,rise);
            if (trim) a.beam(WeatheredMetal,at(high,rise,-run),at(high,rise,run),.15f,.10f);
        }
        return;
    }
    if (plan.form==RoofForm::Shed) {
        const float high=std::copysign(half,plan.offset);
        for (float z:{-run,run}) end(z,-high,high,high,peak*.81f);
        mesh(wall).quad(at(high,0,-run),at(high,0,run),at(high,peak*.81f,run),
            at(high,peak*.81f,-run),coat,across*std::copysign(1.f,high));
        const float extension=.24f/half;
        const float extra=peak*.405f*extension;
        const float outer=high*(1.f+extension);
        const auto l0=at(-outer,-extra,-run),l1=at(-outer,-extra,run);
        const auto h0=at(outer,peak*.81f+extra,-run),h1=at(outer,peak*.81f+extra,run);
        plane(l0,l1,h1,h0);
        fascia(l0,h0,along*-1.f);
        fascia(l1,h1,along);
        fascia(l0,l1,across*std::copysign(1.f,-high));
        fascia(h0,h1,across*std::copysign(1.f,high));
        if (trim) a.beam(WeatheredMetal,at(-high,0,-run),at(-high,0,run),.16f,.12f);
        return;
    }
    const float ridge=half*std::clamp(plan.offset,-.28f,.28f);
    const bool hip=plan.form==RoofForm::Hip;
    const float spine=hip?run*.46f:run+.20f;
    // Extend all hip planes about the same ridge, so the four drip
    // edges meet exactly. The wall triangles stay on the original parcel.
    const float extension=.30f/half;
    const float edgeY=-peak*extension;
    const float edgeZ=hip?run+(run-spine)*extension:spine;
    for (float side:{-1.f,1.f}) {
        const float x=side*half;
        const float outer=x+(x-ridge)*extension;
        const auto rear=at(outer,edgeY,-edgeZ),front=at(outer,edgeY,edgeZ);
        plane(rear,front,at(ridge,peak,spine),at(ridge,peak,-spine));
        fascia(rear,front,across*side);
        const V3 drop{0,.118f,0};
        if (!silhouette) {
            mesh(tile).quad(rear-drop,front-drop,at(x,0,run)-drop,at(x,0,-run)-drop,
                colored(slate,.61f),{0,-1,0});
            if (!hip) for (float sign:{-1.f,1.f}) {
                fascia(at(outer,edgeY,sign*edgeZ),at(ridge,peak,sign*spine),along*sign);
                mesh(tile).quad(at(x,0,sign*edgeZ)-drop,at(x,0,sign*run)-drop,
                    at(ridge,peak,sign*run)-drop,at(ridge,peak,sign*spine)-drop,colored(slate,.68f),{0,-1,0});
            }
        }
        if (trim) a.beam(WeatheredMetal,at(x,-.064f,-run),at(x,-.064f,run),.14f,.12f,colored(slate,.71f));
        const float z=side*run;
        if (hip) {
            const auto l=at(-half+(-half-ridge)*extension,edgeY,side*edgeZ);
            const auto r=at(half+(half-ridge)*extension,edgeY,side*edgeZ);
            mesh(tile).triangle(l,r,at(ridge,peak,side*spine),silhouette?colored(coat,.73f):slate,{0,1,0});
            fascia(l,r,along*side);
            if (!silhouette) mesh(tile).quad(l-drop,r-drop,at(half,0,z)-drop,at(-half,0,z)-drop,
                colored(slate,.61f),{0,-1,0});
        } else end(z,-half,half,ridge,peak);
    }
    if (silhouette) return;
    a.beam(tile,at(ridge,peak,-spine),at(ridge,peak,spine),.20f,.124f,slate);
    if (!trim) return;
    const float chimneyX=std::copysign(half*.45f,plan.offset);
    const V3 chimney=at(chimneyX,peak*.65f,-spine*.36f);
    a.cube(wall==SootBrick || wall==CreamBrick || wall==RedBrick?Brick:AnodizedTrim,chimney+V3{0,.47f,0},{.69f,1.85f,.74f},colored(coat,.93f));
    a.cube(FoundryStone,chimney+V3{0,1.41f,0},{.84f,.13f,.87f});
}

RoofPavilion roofPavilion(MeshBuilder& walls,MeshBuilder* trim,float w,float d,float height,
                         Color color,Color metal,unsigned seed,const RoofPlan& plan) {
    // Use one footprint in both LODs. A penthouse along the rear parapet, a
    // side stairwell and a low plant screen each leave a different roofline.
    const bool terrace=plan.form==RoofForm::Terrace;
    const unsigned style=height>=13.f?unsigned(4.f*random01(seed+5339u)):0u;
    const bool gallery=style==1u,stair=style==2u,sloping=style==3u;
    const float width=w*rf::mix(gallery?.59f:stair?.24f:.31f,
        gallery?.79f:stair?.36f:terrace?.61f:.44f,random01(seed+1271u));
    const float depth=d*rf::mix(stair?.49f:.26f,stair?.68f:terrace?.47f:.39f,random01(seed+1831u));
    const float rise=terrace?rf::mix(2.46f,3.52f,random01(seed+137u)):
        rf::mix(stair?2.36f:1.04f,stair?3.24f:1.91f,random01(seed+137u));
    const float sweep=sloping?std::min(depth*.31f,1.66f):0.f;
    const float shift=stair?std::copysign(.34f,plan.offset):plan.offset;
    const V3 base{(w-width)*shift,height,
        (d-depth)*(terrace?-.34f:rf::mix(-.30f,.24f,random01(seed+2491u)))};
    // Keep a full-width bay for the street-facing glass. Clipping the
    // rear returns adds two facets without the cost of a bevelled box.
    const float cut=style==0u?0.f:std::min(width,depth)*rf::mix(.14f,.38f,random01(seed+31u));
    const float x=width*.5f,z=depth*.5f;
    const std::array<V3,6> edge{{{-x,0,z},{x,0,z},{x,0,-z+cut},
        {x-cut,0,-z},{-x+cut,0,-z},{-x,0,-z+cut}}};
    const auto top=[&](V3 p) { return base+p+V3{0,rise+sweep*(.5f-p.z/depth),0}; };
    const V3 cap{0,.166f,0};
    for (unsigned i=0;i<edge.size();++i) {
        const auto l=edge[i],r=edge[(i+1u)%edge.size()];
        if (cut==0.f && (i==2u || i==4u)) continue;
        const auto normal=rf::normalized(rf::cross(r-l,{0,1,0}));
        const Color panel=colored(color,i==0u && terrace?.64f:i==2u || i==4u?.57f:.78f);
        const auto a=top(l),b=top(r);
        // The distant wall incorporates the coping height in its existing
        // face. Both versions share the exact same roof plane.
        const auto wallTrim=trim?V3{}:cap;
        walls.quad(base+l,base+r,b+wallTrim,a+wallTrim,panel,normal);
        if (trim) trim->quad(a,b,b+cap,a+cap,metal,normal);
        auto& roof=trim?*trim:walls;
        roof.triangle(top({})+cap,a+cap,b+cap,colored(metal,.73f),{0,1,0},
            {.5f,.5f},{.5f+l.x/width,.5f+l.z/depth},{.5f+r.x/width,.5f+r.z/depth});
    }
    return {base+V3{0,rise*.5f,0},{width,rise,depth}};
}

void buildFlatRoof(Art& a,float w,float d,float height,Finish finish,Finish trim,Color color,Color metal,
                   unsigned seed,const RoofPlan& plan) {
    const bool terrace=plan.form==RoofForm::Terrace;
    const auto [wing,size]=roofPavilion(a.bucket[finish],&a.bucket[trim],w,d,height,color,metal,seed,plan);
    const float wingWidth=size.x,wingHeight=size.y,wingDepth=size.z;
    a.obstacle(wing,size);
    if (terrace) {
        const float z=wing.z+wingDepth*.5f+.013f;
        const float width=wingWidth*.83f;
        const float y=height+wingHeight*.55f;
        a.cube(Glass,{wing.x,y,z},{width,wingHeight*.62f,.05f},{.71f,.89f,.98f,1});
        a.cube(InteriorWarm,{wing.x+width*.29f,y,z+.031f},
            {width*.14f,wingHeight*.53f,.012f},{.92f,.80f,.63f,1});
        const unsigned bays=width>5.f?4u:3u;
        for (unsigned i=0;i<=bays;++i) {
            const float x=wing.x+width*(float(i)/float(bays)-.5f);
            a.cube(AnodizedTrim,{x,y,z+.043f},{.075f,wingHeight*.65f,.083f},metal);
        }
        const float landing=std::max(.7f,d*.46f-z);
        const float terraceZ=z+landing*.5f;
        a.cube(FoundryPaving,{wing.x,height+.084f,terraceZ},{wingWidth+.27f,.10f,landing},colored(color,.95f));
        a.cube(Glass,{wing.x,height+.66f,z+landing},{wingWidth+.21f,.76f,.063f},{.67f,.83f,.90f,1});
        a.beam(WeatheredMetal,{wing.x-wingWidth*.5f,height+1.06f,z+landing},
            {wing.x+wingWidth*.5f,height+1.06f,z+landing},.073f,.074f,metal);
        return;
    }
    const V3 plant{std::copysign(w*.29f,-wing.x),height+.38f,
        rf::mix(-.29f,.30f,random01(seed+4379u))*d};
    a.cube(WeatheredMetal,plant,{1.44f,.67f,1.07f},metal);
    for (float x:{-.40f,-.135f,.135f,.40f})
        a.cube(Charcoal,plant+V3{x,.35f,0},{.13f,.035f,.84f});
}

void towerShaft(Art& a,float w,float d,const BuildingDesign& design,int podium,unsigned seed) {
    const float floor=design.floorHeight;
    const auto massing=towerMassing(seed);
    const auto outline=towerOutline(massing);
    const bool stone=design.family==FacadeFamily::Concrete;
    const auto appearance=buildingFacadeAppearance(design,seed);
    const TowerFinish finish(appearance,stone,seed);
    const auto frame=finish.frame;
    const auto metal=finish.metal,glaze=finish.glaze,coat=finish.coat;
    const auto section=[&](float width,float depth,int first,int levels,V3 position,bool ribs) {
        const float bottom=BuildingDesign::base+float(first)*floor;
        const float height=float(levels)*floor;
        const float top=bottom+height;
        a.obstacle(position+V3{0,bottom+height*.5f,0},{width,height,depth});
        const auto corner=[&](std::size_t i,float y,float lip=0.f) {
            const auto point=outline[i%outline.size()];
            return position+V3{point.x*(width+2.f*lip),y,point.z*(depth+2.f*lip)};
        };
        for (std::size_t side=0;side<outline.size();++side) {
            const V3 left=corner(side,bottom),rightEdge=corner(side+1u,bottom);
            const V3 edge=rightEdge-left,up{0,height,0};
            const float span=rf::length(edge);
            const V3 right=edge*(1.f/span),normal=rf::cross(right,{0,1,0});
            const auto cornerNormal=[&](std::size_t index) {
                if (!curvedTower(massing)) return normal;
                const auto t=towerCornerTangent(outline,index);
                return rf::normalized(V3{-t.z*depth,0.f,t.x*width});
            };
            const V3 face=left+edge*.5f-V3{0,bottom,0};
            const bool major=span>=std::min(width,depth)*.45f;
            const int bays=std::max(1,int(std::round(span/finish.pitch)));
            const auto atlas=appearance.atlas;
            const unsigned faceSeed=appearance.seed+unsigned(side)*43117u;
            const FacadeExposure exposure(faceSeed,!stone);
            facadePanels(a.bucket[atlas],left,rightEdge,up,cornerNormal(side),cornerNormal(side+1u),
                atlas,faceSeed,first,levels,bays,coat,exposure,float(first)/design.floors,
                float(first+levels)/design.floors);
            if (a.finish[atlas].alphaMode==gfx::AlphaMode::Opaque)
                a.art.opaqueFacades.push_back({left,edge,up,normal});
            const float yaw=std::atan2(normal.x,normal.z);
            const float rhythm=rf::mix(.13f,.31f,random01(seed+109u*unsigned(side)+111u*unsigned(first)));
            if (major) for (float col:{-.482f,-rhythm,rhythm,.482f}) {
                if (!ribs && std::abs(col)<.4f) continue;
                a.cube(frame,face+right*(span*col)+normal*.075f+V3{0,bottom+height*.5f,0},
                    {stone?.40f:.25f,height+.04f,stone?.34f:.23f},metal,yaw);
                if (!stone && ribs && std::abs(col)>.4f)
                    a.cube(TowerBand,face+right*(span*col)+normal*.25f+V3{0,bottom+height*.5f,0},
                        {.078f,height+.08f,.21f},glaze,yaw);
            }
            const int beltSpacing=major?(stone?2:3+int(seed%2u)):std::max(4,levels/2);
            for (int ring=beltSpacing;ring<levels;ring+=beltSpacing) {
                const auto belt=face+V3{0,bottom+float(ring)*floor,0};
                // Continue the folded slab around the true outline, without a
                // second intersecting box and hidden faces inside the tower.
                const auto rise=V3{0,stone?.26f:.15f,0};
                const float y=belt.y-rise.y*.5f;
                const float reach=stone?.29f:.21f;
                const auto l=corner(side,y),r=corner(side+1u,y);
                const auto a0=corner(side,y,reach),a1=corner(side+1u,y,reach);
                auto& band=a.bucket[frame];
                band.quad(l,r,a1,a0,colored(metal,.57f),{0,-1,0});
                band.quad(a0,a1,a1+rise,a0+rise,metal,normal);
                band.quad(l+rise,r+rise,a1+rise,a0+rise,colored(metal,1.07f),{0,1,0});
                if (major && (stone || ring%2==0)) for (float joint:{-.375f,-.126f,.126f,.375f}) {
                    const auto bracket=belt+right*(joint*span)+normal*(reach*.59f);
                    a.cube(frame,bracket+V3{0,-.143f,0},{.183f,.245f,.25f},colored(metal,.91f),yaw);
                }
            }
            if (!major && ribs)
                a.cube(TowerBand,left+edge*.05f+normal*.065f+up*.5f,{.156f,height,.138f},metal,yaw);
            if (major && first==podium && design.towerStyle==TowerStyle::Braced) {
                const Color enamel=stone?Color{.86f,.74f,.57f,1}:Color{.74f,.87f,.91f,1};
                const auto joint=[&](float x,float y) { return face+right*x+V3{0,y,0}+normal*.56f; };
                const float half=span*.406f;
                for (float column:{-half,half})
                    a.cube(TowerBand,joint(column,bottom+height*.5f),{.49f,height,.54f},enamel,yaw);
                for (int level=0;level<levels;level+=7) {
                    const float low=bottom+float(level)*floor+.28f;
                    const float high=bottom+float(std::min(level+7,levels))*floor-.28f;
                    if (high-low<floor*1.46f) break;
                    const auto center=joint(0,(low+high)*.5f);
                    for (float side:{-1.f,1.f}) {
                        a.beam(TowerBand,joint(side*half,low),center,.43f,.37f,enamel);
                        a.beam(TowerBand,center,joint(side*half,high),.43f,.37f,enamel);
                        a.cube(WeatheredMetal,joint(side*half,low)+normal*.24f,{.67f,.71f,.07f},enamel,yaw);
                    }
                    a.cube(TowerBand,center+normal*.218f,{.81f,.81f,.141f},enamel,yaw);
                }
            }
            if (major && first==podium && design.towerStyle==TowerStyle::Finned) {
                const Color anodized=side<2?Color{.71f,.85f,.91f,1}:Color{.89f,.77f,.60f,1};
                for (float side:{-1.f,1.f}) for (unsigned blade=0;blade<3;++blade) {
                    const float column=side*span*(.27f+float(blade)*.082f);
                    const float finHeight=height*(.79f+float(blade)*.091f);
                    const auto root=face+right*column+normal*.40f+V3{0,bottom+finHeight*.5f,0};
                    a.cube(TowerBand,root,{.225f,finHeight,.78f},anodized,yaw);
                    a.cube(Steel,root+normal*.429f,{.154f,finHeight+.07f,.129f},anodized,yaw);
                    a.cube(TowerBand,root+V3{0,finHeight*.5f+.17f,0},{.43f,.33f,1.08f},anodized,yaw);
                }
                a.cube(TowerBand,face+normal*.52f+V3{0,top-.74f,0},{span+.44f,.59f,1.08f},anodized,yaw);
                a.cube(CoolWindow,face+normal*1.061f+V3{0,top-.73f,0},
                    {span-.59f,.11f,.036f},{.55f,.73f,.90f,1},yaw);
            }
            if (major && span>5.5f && (massing==TowerMassing::Prow || massing==TowerMassing::ChamferedSlab)) {
                // A recessed mechanical band breaks up long runs of curtain
                // wall. Slim horizontal sun shades cast real shadow lines.
                const V3 strip=face+normal*.27f+V3{0,top-.69f,0};
                a.cube(Charcoal,strip,{span*.89f,1.14f,.22f},colored(metal,.55f),yaw);
                for (int louver=-2;louver<=2;++louver)
                    a.cube(AnodizedTrim,strip+normal*.17f+V3{0,float(louver)*.225f,0},
                        {span*.89f,.058f,.245f},metal,yaw);
                if (first!=podium && (side+seed)%3u==0u)
                    a.cube(CoolWindow,strip+normal*.12f+V3{0,-.565f,0},
                        {span*.83f,.067f,.028f},{.46f,.68f,.78f,1},yaw);
            }
            // The slab follows the outline around each angled or curved wall.
            a.bucket[frame].quad(corner(side,top),corner(side+1u,top),
                corner(side+1u,top,.18f),corner(side,top,.18f),colored(metal,.82f),{0,-1,0});
            a.bucket[frame].quad(corner(side,top,.18f),corner(side+1u,top,.18f),
                corner(side+1u,top+.38f,.18f),corner(side,top+.38f,.18f),metal,normal);
            a.bucket[Roof].triangle(position+V3{0,top+.38f,0},corner(side,top+.38f,.18f),
                corner(side+1u,top+.38f,.18f),{.65f,.68f,.70f,1},{0,1,0});
        }
    };
    const auto masses=towerSections(w,d,design,podium,seed);
    for (const auto& mass:masses) {
        if (mass.floors>0)
            section(mass.width,mass.depth,mass.start,mass.floors,mass.offset,
                stone || mass.start!=masses.back().start);
    }
    const auto& crown=masses.back();
    const V3 summit=crown.offset;
    const float width=crown.width/.75f,depth=crown.depth/.75f;
    const float h=design.height();
    a.cube(frame,summit+V3{0,h+1.35f,0},{width*.37f,2.10f,depth*.38f},metal);
    if (design.towerStyle!=TowerStyle::Standard) {
        const Color zinc{.70f,.77f,.79f,1},dark{.50f,.58f,.59f,1};
        a.cube(WeatheredMetal,summit+V3{0,h+2.445f,0},{width*.401f,.178f,depth*.411f},zinc);
        for (float face:{-1.f,1.f}) {
            const float z=face*(depth*.19f+.054f);
            const float yaw=face>0.f?0.f:rf::pi;
            for (float side:{-1.f,1.f}) {
                const V3 bay=summit+V3{side*width*.089f,h+1.365f,z};
                a.cube(Charcoal,bay,{width*.157f,1.33f,.160f},dark,yaw);
                for (float edge:{-1.f,1.f})
                    a.cube(TowerBand,bay+V3{edge*width*.0785f,0,face*.096f},{.062f,1.37f,.12f},zinc,yaw);
                for (int slat=-3;slat<=3;++slat) {
                    const V3 blade=bay+V3{0,float(slat)*.162f,face*.094f};
                    a.cube(WeatheredMetal,blade,{width*.152f,.081f,.136f},zinc,yaw);
                    a.cube(TowerBand,blade+V3{0,.032f,face*.075f},{width*.147f,.027f,.047f},metal,yaw);
                }
            }
            const V3 deck=summit+V3{0,h+.535f,face*(depth*.19f+.61f)};
            a.cube(WeatheredMetal,deck,{width*.383f,.149f,1.27f},zinc,yaw);
            a.beam(Steel,deck+V3{-width*.186f,1.10f,face*.555f},deck+V3{width*.186f,1.10f,face*.555f},.071f,.073f);
            for (float x:{-.182f,-.092f,0.f,.092f,.182f}) {
                const V3 base=deck+V3{x*width,.071f,face*.555f};
                a.beam(Steel,base,base+V3{0,1.031f,0},.063f,.063f,zinc);
            }
        }
        const V3 duct=summit+V3{-width*.205f,h+.64f,0};
        a.pipe(WeatheredMetal,std::array{duct+V3{.16f,0,-depth*.15f},duct+V3{0,.03f,-depth*.12f},
            duct+V3{0,.03f,depth*.105f},duct+V3{.17f,.27f,depth*.15f}},.174f,zinc);
    }
    if (sweptRoof(massing)) {
        const auto at=[&](TowerCorner p,float y){return summit+V3{p.x*crown.width*.92f,h+y,p.z*crown.depth*.92f};};
        for (std::size_t k=0;k<outline.size();++k) {
            const auto start=outline[k],end=outline[(k+1u)%outline.size()];
            const auto l=at(start,.18f),r=at(end,.18f);
            const auto p=at(start,roofRise(massing,start)),q=at(end,roofRise(massing,end));
            const auto normal=rf::normalized(rf::cross(r-l,{0,1,0}));
            a.bucket[SilkSpandrel].quad(l,r,q,p,glaze,normal);
            a.bucket[OxidizedZinc].triangle(at({},roofRise(massing,{})),p,q,metal,{0,1,0});
            const auto strips=unsigned(std::ceil(rf::flatDistance(l,r)/2.1f));
            for (unsigned strip=0;strip<strips;++strip) {
                const float t=float(strip)/float(strips);
                a.beam(ChampagneAlloy,rf::mix(l,r,t),rf::mix(p,q,t),.14f,.17f,metal);
            }
            a.beam(AnodizedTrim,p,q,.23f,.24f,metal);
            const V3 offset=normal*.096f-V3{0,.31f,0};
            a.beam(stone?WarmDiffuser:CoolDiffuser,p+offset,q+offset,.098f,.12f,{.9f,.96f,1,1});
        }
    } else if (massing==TowerMassing::SplitCrown) {
        for (float side:{-1.f,1.f}) {
            const float rise=side<0.f?7.8f:10.1f;
            const V3 core=summit+V3{side*width*.204f,h+rise*.5f+.31f,0};
            a.cube(frame,core,{width*.213f,rise,depth*.53f},metal);
            a.cube(Roof,core+V3{0,rise*.5f+.20f,0},{width*.237f,.46f,depth*.56f},metal);
            for (float face:{-1.f,1.f}) {
                a.cube(CurtainGlass,core+V3{0,0,face*depth*.267f},
                    {width*.167f,rise*.77f,.052f},glaze);
                a.cube(AnodizedTrim,core+V3{0,.32f,face*depth*.270f},
                    {width*.183f,.151f,.143f},metal);
                a.cube(Glow,core+V3{0,rise*.435f,face*depth*.283f},
                    {width*.174f,.097f,.064f},side<0.f?Color{.34f,.78f,.98f,1}:Color{.96f,.46f,.32f,1});
            }
        }
        a.cube(TowerBand,summit+V3{0,h+5.02f,0},{width*.29f,.95f,depth*.24f},metal);
        a.cube(CurtainGlass,summit+V3{0,h+5.82f,depth*.119f},
            {width*.26f,1.31f,.061f},glaze);
    } else if (massing==TowerMassing::Blade) {
        const float span=crown.width*.88f;
        const auto tip=[&](float x,float z) {
            return summit+V3{x,h+rf::mix(3.21f,8.48f,x/span+.5f),z};
        };
        for (float z:{-crown.depth*.30f,crown.depth*.30f}) {
            const auto left=tip(-span*.5f,z),right=tip(span*.5f,z);
            a.bucket[WeatheredMetal].quad({left.x,h+.39f,left.z},{right.x,h+.39f,right.z},
                right,left,metal,{0,0,z>0.f?1.f:-1.f});
            a.beam(AnodizedTrim,left,right,.34f,.39f,glaze);
            const auto face=z>0.f?1.f:-1.f;
            const V3 line{0,-.196f,.180f*face};
            a.beam(Glow,left+line,right+line,.067f,.075f,{.40f,.69f,.97f,1});
            for (float x:{-.45f,-.21f,.09f,.39f}) {
                const auto top=tip(x*span,z);
                a.beam(TowerBand,{top.x,h+.37f,top.z},top,.224f,.24f,metal);
            }
        }
    } else if (massing==TowerMassing::Wedge) {
        const V3 peak=summit+V3{crown.width*.22f,h+11.8f,-crown.depth*.12f};
        const std::array corners{summit+V3{-crown.width*.27f,h+.38f,crown.depth*.27f},
            summit+V3{crown.width*.35f,h+.38f,crown.depth*.27f},
            summit+V3{crown.width*.32f,h+.38f,-crown.depth*.26f},
            summit+V3{-crown.width*.27f,h+.38f,-crown.depth*.26f}};
        for (unsigned i=0;i<corners.size();++i) {
            const auto l=corners[i],r=corners[(i+1u)%corners.size()];
            a.bucket[i%2u?PressedSteel:OxidizedZinc].triangle(l,r,peak,colored(metal,i%2u?.91f:.67f));
            a.beam(AnodizedTrim,l,peak,.21f,.24f,metal);
        }
        a.cube(AmberLamp,peak,{.27f,.24f,.27f});
    } else if (massing==TowerMassing::Lantern) {
        const auto edge=[&](std::size_t i,float y) {
            const auto point=outline[i%outline.size()];
            return summit+V3{point.x*crown.width*.80f,h+y,point.z*crown.depth*.80f};
        };
        for (std::size_t i=0;i<outline.size();++i) {
            const auto low=edge(i,2.52f),next=edge(i+1u,2.52f),high=edge(i,7.15f),nextHigh=edge(i+1u,7.15f);
            const auto outward=rf::normalized(rf::cross(next-low,{0,1,0}));
            a.bucket[CurtainGlass].quad(low,next,nextHigh,high,glaze,outward);
            a.bucket[Roof].triangle(summit+V3{0,h+7.15f,0},high,nextHigh,metal,{0,1,0});
            a.beam(TowerBand,low,high,.22f,.23f,metal);
            a.beam(TowerBand,high,nextHigh,.33f,.34f,metal);
            a.beam(AnodizedTrim,low,next,.39f,.39f,metal);
            const V3 inner=summit+V3{0,h+2.72f,0};
            a.beam(WarmWindow,rf::mix(low,inner,.15f),rf::mix(next,inner,.15f),.14f,.15f,{.88f,.72f,.42f,1});
        }
    } else if (massing==TowerMassing::RoundedShoulder) {
        const auto corner=[&](std::size_t index,float y) {
            const auto point=outline[index%outline.size()];
            return summit+V3{point.x*crown.width*roundedCrownWidth,h+y,point.z*crown.depth*roundedCrownDepth};
        };
        for (std::size_t i=0;i<outline.size();++i) {
            const auto left=corner(i,roundedCrownBottom),right=corner(i+1u,roundedCrownBottom);
            const auto capLeft=corner(i,roundedCrownTop),capRight=corner(i+1u,roundedCrownTop);
            const auto outward=rf::normalized(rf::cross(right-left,V3{0,1,0}));
            a.bucket[CurtainGlass].quad(left,right,capRight,capLeft,glaze,outward);
            a.bucket[Roof].triangle(summit+V3{0,h+roundedCrownTop,0},capLeft,capRight,metal,{0,1,0});
            a.beam(AnodizedTrim,left,left+V3{0,roundedCrownTop-roundedCrownBottom,0},.081f,.093f,metal);
            a.beam(CoolWindow,capLeft+outward*.026f-V3{0,.23f,0},capRight+outward*.026f-V3{0,.23f,0},
                .080f,.105f,{.59f,.87f,.95f,1});
        }
    } else if (design.towerStyle==TowerStyle::OpenCrown) {
        const Color trim{.82f,.78f,.62f,1};
        const float crownWidth=width*.315f,crownDepth=depth*.282f,cap=h+5.62f;
        for (float x:{-crownWidth,crownWidth}) for (float z:{-crownDepth,crownDepth}) {
            a.beam(TowerBand,summit+V3{x,h+.40f,z},summit+V3{x,cap,z},.44f,.47f,trim);
            a.cube(TowerBand,summit+V3{x,h+.54f,z},{.79f,.36f,.81f},trim);
        }
        for (float side:{-1.f,1.f}) {
            a.beam(TowerBand,summit+V3{-crownWidth,cap,side*crownDepth},
                summit+V3{crownWidth,cap,side*crownDepth},.53f,.52f,trim);
            a.beam(TowerBand,summit+V3{side*crownWidth,cap,-crownDepth},
                summit+V3{side*crownWidth,cap,crownDepth},.53f,.52f,trim);
            a.cube(WarmWindow,summit+V3{0,cap-.298f,side*(crownDepth-.058f)},
                {crownWidth*1.86f,.085f,.075f},{.71f,.65f,.51f,1});
            const auto edge=side*(crownWidth+.236f);
            a.beam(Glow,summit+V3{edge,cap-.19f,-crownDepth*.93f},
                summit+V3{edge,cap-.19f,crownDepth*.93f},.069f,.081f,{.91f,.64f,.35f,1});
        }
        for (float t:{-.75f,-.38f,0.f,.38f,.75f})
            a.beam(WeatheredMetal,summit+V3{crownWidth*t,cap+.18f,-crownDepth},
                summit+V3{crownWidth*t,cap+.18f,crownDepth},.211f,.233f,trim);
    } else if (seed%3u!=2u) {
        const float mast=rf::mix(5.2f,14.f,random01(seed+1967u));
        a.beam(Steel,summit+V3{0,h+2.1f,0},summit+V3{0,h+mast,0},.20f,.20f);
        if (seed%5u<=1u) {
            // Open stepped lantern. Distant geometry is repeated by towerCrown.
            for (int ring=0;ring<3;++ring) {
                const float f=float(ring),level=h+2.67f+f*.79f;
                const float w=width*(.385f-.068f*f),d=depth*(.41f-.068f*f);
                a.cube(FlutedZinc,summit+V3{0,level,0},{w,.71f,d},metal);
                a.cube(seed%2u?CoolDiffuser:WarmDiffuser,summit+V3{0,level+.35f,0},
                    {w+.14f,.142f,d+.14f},{.78f,.91f,.98f,1});
            }
        }
        a.cube(AmberLamp,summit+V3{0,h+mast,0},{.28f,.23f,.28f},{.91f,.185f,.081f,1});
    } else {
        for (float side:{-1.f,1.f})
            a.cube(frame,summit+V3{side*width*.251f,h+1.29f,0},{.56f,2.17f,depth*.66f},metal);
    }
}

void towerTerrace(Art& a,float width,float depth,float floor,TowerStyle style) {
    constexpr Color stone{.78f,.80f,.74f,1},metal{.76f,.82f,.84f,1},leaf{.80f,.92f,.65f,1};
    const float edge=depth*.5f-.36f,half=width*.439f;
    const float y=floor+.18f,z=edge-1.19f;
    const auto at=[&](float across,float height,float fromEdge) { return V3{across,y+height,edge+fromEdge}; };
    const float bay=half*2.f/8.f;
    a.cube(FoundryPaving,at(0,-.058f,-1.15f),{half*2.f+.18f,.116f,2.31f},stone);
    for (unsigned post=0;post<=8;++post) {
        const float x=-half+float(post)*bay;
        a.cube(Steel,at(x,.53f,.02f),{.071f,1.04f,.079f},metal);
        if (post==8u) continue;
        a.cube(CurtainGlass,at(x+bay*.5f,.54f,.033f),{bay-.078f,.78f,.045f},{.72f,.89f,.92f,1});
    }
    for (float sill:{.19f,1.04f})
        a.beam(TowerBand,at(-half,sill,.026f),at(half,sill,.026f),.089f,.082f,metal);
    for (float t:{-.77f,-.39f,.0f,.39f,.77f}) {
        const auto origin=V3{half*t,y,z};
        a.rounded(FoundryStone,origin+V3{0,.26f,0},{bay*.76f,.52f,.94f},stone);
        a.cube(Lawn,origin+V3{0,.507f,0},{bay*.68f,.037f,.852f},leaf);
        for (float x:{-.29f,0.f,.29f})
            a.bucket[FoliageDark].add(a.crown,rf::compose(origin+V3{x*bay,.69f,0},
                {},{bay*.38f,style==TowerStyle::OpenCrown?.69f:.56f,.78f}),leaf);
    }
    if (style==TowerStyle::OpenCrown) {
        for (float x:{-.56f,.56f}) for (float inset:{-.34f,-2.08f}) {
            a.cube(TowerBand,at(x*half,1.25f,inset),{.14f,2.50f,.14f},metal);
            a.cube(FoundryStone,at(x*half,.075f,inset),{.29f,.15f,.29f},stone);
        }
        const float span=half*.57f;
        for (float inset:{-.35f,-2.08f})
            a.beam(TowerBand,at(-span,2.53f,inset),at(span,2.53f,inset),.18f,.17f,metal);
        for (unsigned slat=0;slat<12;++slat) {
            const float x=rf::mix(-span,span,float(slat)/11.f);
            a.beam(Timber,at(x,2.646f,-2.23f),at(x,2.646f,-.21f),.137f,.112f,{.84f,.65f,.43f,1});
        }
    }
}

} // namespace relay::scenery
