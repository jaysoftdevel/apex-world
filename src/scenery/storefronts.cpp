#include "storefronts.hpp"
#include "facilities.hpp"
#include "sign_atlas.hpp"
#include "props.hpp"
#include "architecture.hpp"
#include "parcels.hpp"
#include "vegetation.hpp"
#include "furniture.hpp"

#include <cstdio>

namespace relay::scenery {

enum class StoreDisplay { Food, Plants, Books, Textiles, Cycles, Hardware, Cameras, Coffee, Audio };
constexpr std::array newStoreDisplays{
    StoreDisplay::Books,StoreDisplay::Food,StoreDisplay::Plants,StoreDisplay::Textiles,
    StoreDisplay::Cycles,StoreDisplay::Hardware,StoreDisplay::Cameras,StoreDisplay::Coffee,
    StoreDisplay::Books,StoreDisplay::Audio,StoreDisplay::Plants,StoreDisplay::Cameras,
    StoreDisplay::Textiles,StoreDisplay::Audio,StoreDisplay::Cycles,StoreDisplay::Coffee,
    StoreDisplay::Food,StoreDisplay::Plants,StoreDisplay::Books,StoreDisplay::Textiles,
    StoreDisplay::Food,StoreDisplay::Audio,StoreDisplay::Cameras,StoreDisplay::Cycles
};
constexpr unsigned originalShopCells=24;
static_assert(shopAtlas.size()==originalShopCells+newStoreDisplays.size());

void illuminatedPortico(Art& a,float x,float front,float width,float height,
                        District district,unsigned design) {
    constexpr std::array accents{Color{.96f,.23f,.47f,1},Color{.95f,.48f,.16f,1},
        Color{.42f,.60f,1.f,1},Color{.12f,.81f,1.f,1},Color{.91f,.64f,.35f,1}};
    constexpr std::array cladding{PaintedCladding,PressedSteel,FoundryStone,
        AnodizedTrim,Timber};
    const auto neighbourhood=unsigned(district);
    const auto color=accents[neighbourhood];
    const auto mixColor=[&](Color target,float weight) {
        return Color{rf::mix(color.r,target.r,weight),rf::mix(color.g,target.g,weight),
            rf::mix(color.b,target.b,weight),1.f};
    };
    const auto finish=cladding[neighbourhood];
    const float span=std::min(width,7.15f),half=span*.5f;
    const float edge=front+.75f;
    const Color trim=colored(mixColor({.67f,.69f,.70f,1},.72f),.88f);
    a.rounded(finish,{x,height,edge-.21f},{span+.24f,.18f,.61f},trim);
    a.cube(Charcoal,{x,height-.097f,edge-.039f},{span,.041f,.12f},{.79f,.75f,.72f,1});
    const Finish lamp=std::array{MagentaLamp,AmberLamp,BlueLamp,BlueLamp,AmberLamp}[neighbourhood];
    a.cube(lamp,{x,height-.124f,edge+.018f},{span*.93f,.059f,.046f},colored(color,.81f));
    for (float side:{-1.f,1.f}) {
        const float left=x+side*(half+.068f);
        a.rounded(finish,{left,height-.48f,front+.23f},{.19f,1.08f,.23f},trim);
        a.cube(lamp,{left,height-.55f,front+.356f},{.052f,.76f,.032f},colored(color,.65f));
        if (design%2u==0u)
            a.beam(AnodizedTrim,{left,height-.53f,front+.19f},{left,height-.078f,edge-.09f},.054f,.062f,trim);
    }
    auto wash=stripLight({x,height-.159f,edge+.008f},{0,-.79f,.61f},{span*.43f,0,0},.081f,
        span*163.f,17.f,.42f,1.01f,mixColor({.90f,.83f,.77f,1},.08f));
    wash.stableDirectLighting=true;
    wash.contactShadowReach=0.f;
    wash.fogScattering=.34f;
    a.art.lights.push_back(wash);
}

void shopDisplay(Art& a,float x,float front,float width,StoreDisplay display,unsigned seed) {
    const bool equipment=display==StoreDisplay::Hardware || display==StoreDisplay::Cameras || display==StoreDisplay::Audio;
    const Color trim=equipment?Color{.53f,.64f,.66f,1}:Color{.75f,.65f,.50f,1};
    a.cube(Charcoal,{x,1.42f,front+.087f},{width*.90f,2.14f,.062f},{.79f,.73f,.68f,1});
    a.cube(WeatheredMetal,{x,2.27f,front+.219f},{width*.93f,.131f,.229f},trim);
    a.cube(equipment?CoolWindow:WarmWindow,{x,2.198f,front+.212f},{width*.81f,.015f,.092f});
    const auto shelfAt=[&](float y) {
        a.cube(Timber,{x,y,front+.221f},{width*.83f,.043f,.197f},trim);
    };
    constexpr std::array<Color,5> goods{{{.82f,.45f,.27f,1},{.48f,.74f,.68f,1},{.89f,.75f,.49f,1},
        {.65f,.54f,.80f,1},{.50f,.68f,.85f,1}}};
    if (display==StoreDisplay::Cycles) {
        const float scale=std::min(width*.66f,1.25f);
        const auto point=[&](float u,float v) { return V3{x+u*scale,.94f+v*scale,front+.23f}; };
        for (float wheel:{-.30f,.30f}) {
            std::array<V3,19> ring{};
            for (unsigned i=0;i<ring.size();++i) {
                const float angle=2.f*rf::pi*float(i)/float(ring.size()-1u);
                ring[i]=point(wheel+std::cos(angle)*.174f,std::sin(angle)*.174f);
            }
            a.pipe(Rubber,ring,.016f);
            for (const float spoke:{-.88f,-.21f,.58f,1.34f})
                a.beam(Steel,point(wheel,0),point(wheel+std::cos(spoke)*.161f,std::sin(spoke)*.161f),.011f,.013f);
        }
        const std::array frame{point(-.30f,0),point(-.15f,.25f),point(.03f,0),point(-.30f,0)};
        a.pipe(AnodizedTrim,frame,.022f,goods[seed%goods.size()]);
        const std::array frontFork{point(.03f,0),point(.19f,.245f),point(.30f,0)};
        a.pipe(AnodizedTrim,frontFork,.021f,goods[seed%goods.size()]);
        a.beam(AnodizedTrim,frame[1],frontFork[1],.035f,.034f,goods[seed%goods.size()]);
        a.beam(Rubber,point(-.23f,.32f),point(-.075f,.32f),.036f,.026f);
        a.beam(Steel,frontFork[1],point(.16f,.38f),.026f,.027f,trim);
    } else {
        const int rows=display==StoreDisplay::Plants || display==StoreDisplay::Cameras || display==StoreDisplay::Audio?2:3;
        for (int shelf=0;shelf<rows;++shelf) {
            const float y=.721f+float(shelf)*(rows==3?.434f:.61f);
            shelfAt(y);
            const int items=rows==3?5:3;
            for (int item=0;item<items;++item) {
                const auto key=seed+unsigned(shelf*53+item)*373u;
                const Color color=goods[key%goods.size()];
                const float u=x+(float(item)-.5f*float(items-1))*width*.72f/float(items);
                const float h=.105f+random01(key)*.17f,w=std::min(width*.65f/float(items),.252f);
                const float z=front+.229f;
                const Quat face{.7071068f,0,0,.7071068f};
                switch (display) {
                case StoreDisplay::Food:
                    a.bucket[TerracottaRoof].add(a.crown,rf::compose({u,y+.093f,z},{},{w,.143f,.136f}),color);
                    for (int score=-1;score<=1;++score)
                        a.rounded(Timber,{u+w*float(score)*.21f,y+.149f,z+.038f},{.014f,.012f,.05f},{.94f,.81f,.58f,1},.44f);
                    break;
                case StoreDisplay::Coffee:
                    a.cyl(InteriorWarm,{u,y+.027f+h*.42f,z},{w*.70f,h*.77f,.094f},color);
                    a.cyl(White,{u,y+.032f+h*.83f,z},{w*.85f,.016f,.103f},trim);
                    break;
                case StoreDisplay::Plants:
                    a.cyl(TerracottaRoof,{u,y+.092f,z},{w*.70f,.133f,.139f},color);
                    for (float lean:{-.62f,0.f,.52f})
                        a.bucket[HedgeLeaves].add(a.crown,rf::compose({u+w*.66f*lean,y+.21f+std::abs(lean)*.068f,z},{},
                            {w*.63f,.172f,.114f}),colored({.68f,.91f,.55f,1},.83f+.17f*lean));
                    break;
                case StoreDisplay::Books:
                    a.rounded(RetailPrint,{u,y+.026f+h*.55f,z},{w*.77f,h*1.12f,.079f},color,(random01(key+271u)-.5f)*.38f);
                    a.cube(White,{u,y+.035f+h*.58f,z+.043f},{w*.53f,.019f,.006f},colored(color,1.23f));
                    break;
                case StoreDisplay::Textiles:
                    a.bucket[InteriorLinen].add(a.cylinder,rf::compose({u,y+.034f+h*.55f,z},face,{w*.75f,.133f,w*.75f}),color);
                    a.bucket[Timber].add(a.cylinder,rf::compose({u,y+.034f+h*.55f,z+.069f},face,{w*.21f,.010f,w*.21f}),trim);
                    break;
                case StoreDisplay::Cameras:
                    a.rounded(AnodizedTrim,{u,y+.093f,z},{w,.133f,.089f},trim);
                    a.bucket[Charcoal].add(a.cylinder,rf::compose({u,y+.092f,z+.049f},face,{w*.57f,.039f,w*.57f}));
                    a.bucket[InteriorCool].add(a.cylinder,rf::compose({u,y+.092f,z+.071f},face,{w*.38f,.008f,w*.38f}),color);
                    break;
                case StoreDisplay::Audio:
                    a.rounded(Charcoal,{u,y+.174f,z},{w,.283f,.118f},trim);
                    for (float port:{.105f,.215f})
                        a.bucket[WeatheredMetal].add(a.cylinder,rf::compose({u,y+port,z+.066f},face,{w*.74f,.021f,w*.74f}),color);
                    break;
                case StoreDisplay::Hardware:
                    a.rounded(Galvanized,{u,y+.026f+h*.44f,z},{w,h*.87f,.11f},color);
                    a.cube(InteriorCool,{u,y+.028f+h*.48f,z+.058f},{w*.67f,h*.32f,.01f},trim);
                    break;
                case StoreDisplay::Cycles: break;
                }
            }
        }
    }
    a.bucket[DisplayGlass].quad({x-width*.427f,.52f,front+.332f},{x+width*.427f,.52f,front+.332f},
        {x+width*.427f,2.21f,front+.332f},{x-width*.427f,2.21f,front+.332f},Color{.67f,.74f,.77f,1},{0,0,1});
    for (float side:{-1.f,1.f})
        a.cube(WeatheredMetal,{x+side*width*.44f,1.38f,front+.223f},{.048f,1.80f,.229f},trim);
}

void shopPane(Art& a,float x,float front,float width,bool door,District district) {
    const float w=width*(door?.422f:.444f);
    const Color frame{.59f,.65f,.67f,1};
    const Color glazing=district==District::Eastbank?Color{.76f,.90f,.94f,1}:Color{.82f,.82f,.77f,1};
    a.cube(door?InteriorCool:InteriorPlaster,{x,1.47f,front+.092f},{width*.90f,2.13f,.025f},
        door?Color{.38f,.50f,.52f,1}:Color{.44f,.37f,.31f,1});
    for (float y:{.48f,2.36f})
        a.cube(AnodizedTrim,{x,y,front+.158f},{w*2.f+.030f,.043f,.095f},frame);
    a.bucket[DisplayGlass].quad({x-w,.46f,front+.201f},{x+w,.46f,front+.201f},
        {x+w,2.41f,front+.201f},{x-w,2.41f,front+.201f},glazing,{0,0,1});
    if (door) a.cube(AnodizedTrim,{x,1.055f,front+.227f},{w*1.62f,.042f,.050f},frame);
}

void storefront(Art& a,float width,float depth,float height,uint32_t seed,District district) {
    const float front=depth*.50f+.18f;
    const float trim=height>38.f?4.65f:3.65f;
    const float shopWidth=width*.63f;
    const float shopX=(seed%2u==0u?1.f:-1.f)*width*.12f;
    const unsigned type=seed%7u;
    const float selection=random01(seed+78419u);
    const unsigned local=unsigned(district)*4u+seed%4u;
    unsigned design=local;
    if (selection>=.90f) {
        const unsigned first=20u+seed/89u%4u;
        design=first;
        for (unsigned i=0;i<newStoreDisplays.size();++i) {
            const unsigned option=(first+i)%unsigned(newStoreDisplays.size());
            if ((a.storefrontDesigns&(1u<<option))!=0) continue;
            design=option;
            break;
        }
    }
    const unsigned brand=selection<.22f?local:originalShopCells+design;
    if (brand>=originalShopCells) a.storefrontDesigns|=1u<<design;
    const auto displayType=brand<originalShopCells?(district==District::Foundry?StoreDisplay::Hardware:
        district==District::Civic?StoreDisplay::Audio:StoreDisplay::Food):newStoreDisplays[brand-originalShopCells];
    constexpr std::array<Color,5> paint{{
        {.74f,.31f,.17f,1},{.26f,.43f,.36f,1},{.77f,.65f,.42f,1},{.24f,.56f,.66f,1},{.56f,.59f,.31f,1}
    }};
    const auto localPaint=paint[unsigned(district)];
    const auto enamel=paint[brand%paint.size()];
    const float variation=rf::mix(.12f,.49f,random01(seed+671u));
    const Color shopColor=colored({rf::mix(localPaint.r,enamel.r,variation),rf::mix(localPaint.g,enamel.g,variation),
        rf::mix(localPaint.b,enamel.b,variation),1},.77f+.33f*random01(seed+53u));
    if (width>7.f && seed%4u!=0u) {
        const float end=shopX+(seed%2u?1.f:-1.f)*shopWidth*.39f;
        const auto base=V3{end,.23f,front+.51f};
        a.rounded(type<3?Timber:PaintedCladding,base,{.67f,.46f,.48f},colored(shopColor,.79f));
        a.cube(type<3?Timber:AnodizedTrim,base+V3{0,.235f,0},{.76f,.048f,.55f},colored(shopColor,1.13f));
        a.cube(Charcoal,base+V3{0,.079f,.247f},{.32f,.039f,.013f},{.42f,.43f,.40f,1});
    }
    const auto frame=district==District::Westbank || district==District::Orchard?Timber:WeatheredMetal;
    const auto skirting=district==District::Foundry?RibbedConcrete:StorefrontCeramic;
    const float paneWidth=shopWidth/5.f;
    const float entryRecess=type!=2u && paneWidth>1.16f?.108f:0.f;
    // Keep the backing behind a recessed entrance. A solid slab spanning
    // the shop used to hide the door insert and bleed through its panels.
    const float half=shopWidth*.50f,jamb=paneWidth*.42f;
    const auto backing=[&](float x,float z,float y){return V3{shopX+x,y,front+.07f-z};};
    auto& liner=a.bucket[Charcoal];
    const Color lining{.70f,.61f,.58f,1};
    const auto panel=[&](float l,float r,float z) {
        liner.quad(backing(l,z,.08f),backing(r,z,.08f),backing(r,z,2.66f),backing(l,z,2.66f),
            lining,{0,0,1});
    };
    if (entryRecess==0.f) panel(-half,half,0.f);
    else {
        panel(-half,-jamb,0.f);
        panel(jamb,half,0.f);
        panel(-jamb,jamb,entryRecess);
        for (const float side:{-1.f,1.f}) {
            const float edge=side*jamb;
            liner.quad(backing(edge,0,.08f),backing(edge,entryRecess,.08f),backing(edge,entryRecess,2.66f),
                backing(edge,0,2.66f),colored(lining,.58f),{-side,0,0});
        }
    }
    for (int i=-2;i<=2;++i) {
        const float x=shopX+paneWidth*float(i);
        const bool display=(i==1 || (i==-1 && type%2u==0u && displayType!=StoreDisplay::Cycles)) && paneWidth>.83f;
        if (display) shopDisplay(a,x,front,paneWidth,displayType,seed+unsigned(i+2)*911u);
        else shopPane(a,x,front-(i==0?entryRecess:0.f),paneWidth,i==0,district);
        a.cube(frame,{x+paneWidth*.46f,1.39f,front+.13f},{.074f,2.35f,.093f},shopColor);
        const float windowFront=front-(i==0?entryRecess:0.f);
        a.cube(frame,{x,2.12f,windowFront+.141f},{paneWidth*.90f,.052f,.058f},shopColor);
        a.cube(frame,{x,.47f,windowFront+.138f},{paneWidth*.90f,.23f,.092f},shopColor);
        const auto glazedHead=type%2u?WeatheredMetal:frame;
        a.cube(glazedHead,{x,2.486f,front+.156f},{paneWidth*.885f,.056f,.092f},shopColor);
        a.cube(WeatheredMetal,{x,2.454f,front+.192f},{paneWidth*.906f,.019f,.048f},colored(shopColor,.73f));
        if (i!=0) {
            a.cube(skirting,{x,.187f,front+.114f},{paneWidth*.905f,.247f,.214f},colored(shopColor,1.31f));
            a.cube(AnodizedTrim,{x,.305f,front+.226f},{paneWidth*.892f,.016f,.032f},
                {.62f,.70f,.68f,1});
            a.cube(frame,{x,.322f,front+.191f},{paneWidth*.938f,.043f,.096f},shopColor);
            if (display) {
                // A small valance and recessed lamp above the display glass.
                const Color trim=colored(shopColor,.79f);
                a.cube(AnodizedTrim,{x,2.38f,front+.274f},{paneWidth*.88f,.074f,.224f},trim);
                a.cube(type%2u?WarmDiffuser:NeutralDiffuser,{x,2.338f,front+.307f},
                    {paneWidth*.71f,.016f,.068f},{.84f,.83f,.72f,1});
                for (float edge:{-1.f,1.f})
                    a.cube(frame,{x+edge*paneWidth*.42f,2.329f,front+.28f},{.038f,.092f,.19f},trim);
                continue;
            }
            const float open=.28f+.45f*random01(seed+unsigned(i+2)*357u);
            const float shutter=1.02f-open*.62f;
            const float blind=paneWidth*.415f;
            const auto corner=[&](float u,float v,float z){return V3{x+u,v,front+z};};
            liner.quad(corner(-blind,2.08f,.122f),corner(blind,2.08f,.122f),
                corner(blind,2.08f-shutter,.122f),corner(-blind,2.08f-shutter,.122f),
                {.82f,.66f,.48f,1},{0,0,1});
            for (int row=0;row<3;++row) {
                const float y=2.04f-float(row)*shutter*.31f;
                a.bucket[frame].quad(corner(-blind,y,.123f),corner(blind,y,.123f),
                    corner(blind,y-.032f,.155f),corner(-blind,y-.032f,.155f),colored(shopColor,.76f),{0,0,1});
            }
            a.cube(FoundryStone,{x,.55f,front+.177f},{paneWidth*.90f,.10f,.15f},{.81f,.77f,.70f,1});
        } else {
            a.rounded(AnodizedTrim,{x+paneWidth*.27f,1.19f,front+.24f-entryRecess},
                {.057f,.28f,.067f},{.83f,.82f,.66f,1});
            a.cube(FoundryStone,{x,.25f,front+.38f},{paneWidth*.84f,.17f,.59f},{.78f,.75f,.66f,1});
            a.cube(frame,{x,.444f,windowFront+.179f},{paneWidth*.77f,.199f,.056f},shopColor);
            a.cube(Steel,{x,.378f,front+.248f},{paneWidth*.83f,.033f,.142f},{.82f,.79f,.71f,1});
            a.cube(Charcoal,{x,.344f,front+.398f},{paneWidth*.68f,.016f,.168f},{.64f,.63f,.57f,1});
            if (entryRecess>0.f) {
                for (float side:{-1.f,1.f})
                    a.cube(frame,{x+side*paneWidth*.410f,1.404f,front+.201f-entryRecess*.5f},
                        {.064f,1.87f,entryRecess},colored(shopColor,.79f));
                a.cube(NeutralDiffuser,{x,2.375f,front+.231f},{paneWidth*.65f,.024f,.039f},
                    {.88f,.95f,.97f,1});
            }
        }
    }
    for (float side:{-1.f,1.f}) {
        const float x=shopX+side*(shopWidth*.50f+.084f);
        a.cube(frame,{x,1.41f,front+.171f},{.151f,2.36f,.236f},shopColor);
        a.cube(FoundryStone,{x,.221f,front+.207f},{.239f,.371f,.283f},{.81f,.77f,.67f,1});
        a.cube(skirting,{x,.967f,front+.280f},{.198f,1.167f,.069f},colored(shopColor,1.15f));
        for (float height:{.403f,1.534f})
            a.cube(AnodizedTrim,{x,height,front+.329f},{.216f,.032f,.037f},{.55f,.63f,.63f,1});
        a.cube(frame,{x,2.601f,front+.191f},{.215f,.087f,.289f},shopColor);
    }
    const float signWidth=std::min(shopWidth+.33f,7.15f);
    const float signHeight=signWidth*float(shopAtlas.height)/float(shopAtlas.width);
    const float signY=std::max(trim*.82f,2.89f+signHeight*.50f);
    a.cube(frame,{shopX,signY,front+.17f},{signWidth+.32f,signHeight+.20f,.38f},shopColor);
    ledCabinet(a,shopAtlas,brand,CitySignType::Storefront,{shopX,signY,front+.405f},{0,0,1},
        signWidth,signHeight,.099f);
    const bool litPortico=type%3u!=0u && shopWidth>=4.5f && district!=District::Orchard;
    if (litPortico)
        illuminatedPortico(a,shopX,front,shopWidth*.87f,signY-signHeight*.50f-.18f,district,type);
    if (type%3u!=1u && width>=8.8f) {
        const float side=shopX>0.f?-1.f:1.f;
        const float x=side*width*.436f,y=3.01f;
        for (float offset:{-.232f,.232f}) {
            a.cube(WeatheredMetal,{x,y+offset,front-.152f},{.175f,.123f,.085f},shopColor);
            a.beam(AnodizedTrim,{x,y+offset,front-.112f},{x,y+offset,front+.71f},.044f,.049f,
                {.62f,.68f,.70f,1});
        }
        ledCabinet(a,shopAtlas,brand,CitySignType::Blade,{x,y,front+.686f},{side,0,0},.672f,.672f,.059f,true);
    }
    if (type%3u==0u) {
        const auto canopyAt=[&](float x,float t) {
            return V3{x,2.857f-.217f*t-.056f*t*t,front+.271f+.893f*t};
        };
        const auto clothNormal=[&](float t) { return rf::normalized(V3{0,.893f,.217f+.112f*t}); };
        for (int stripe=0;stripe<12;++stripe) {
            const float span=(shopWidth+.54f)/12.f;
            const auto seam=[&](int i) { return shopX+span*(float(i)-6.f); };
            const float left=seam(stripe),right=seam(stripe+1);
            const Color canvas=colored(shopColor,stripe%2?.93f:1.48f);
            const auto cloth=[&](float x,float t) {
                return gfx::Vertex{canopyAt(x,t),clothNormal(t),canvas,x,t*.893f};
            };
            for (int piece=0;piece<4;++piece) {
                const float start=float(piece)*.25f,end=float(piece+1)*.25f;
                a.bucket[InteriorLinen].smoothQuad(cloth(left,start),cloth(right,start),cloth(right,end),cloth(left,end));
            }
            const float x=(left+right)*.5f;
            a.cube(InteriorLinen,canopyAt(x,1.f)-V3{0,.076f,0},{span,.155f,.033f},canvas);
            if (stripe%3==0)
                a.beam(AnodizedTrim,canopyAt(left,.03f)-V3{0,.017f,0},canopyAt(left,1.f)-V3{0,.017f,0},
                    .028f,.028f,{.66f,.68f,.63f,1});
        }
        a.beam(AnodizedTrim,canopyAt(shopX-(shopWidth+.54f)*.5f,1.f),
            canopyAt(shopX+(shopWidth+.54f)*.5f,1.f),.032f,.036f,{.51f,.57f,.57f,1});
        for (float side:{-1.f,1.f}) {
            const float x=shopX+side*shopWidth*.49f;
            a.beam(Steel,{x,2.38f,front+.18f},{x,2.52f,front+1.09f},.038f,.047f);
        }
    }
    if (!litPortico && (type>=3 || district==District::Foundry)) {
        static const auto cool=gfx::lightColorTemperature(4320.f);
        static const auto warm=gfx::lightColorTemperature(2960.f);
        const bool coolTint=district==District::Eastbank || type==4;
        const bool canopy=type%3u==0u;
        const V3 mount{shopX,canopy?2.52f:2.72f,front+(canopy?.91f:.49f)};
        a.rounded(Charcoal,mount,{shopWidth*.75f,.081f,.118f},{.68f,.71f,.72f,1});
        a.cube(coolTint?CoolDiffuser:WarmDiffuser,mount-V3{0,.045f,0},
            {shopWidth*.69f,.024f,.088f},{.93f,.93f,.88f,1});
        a.art.lights.push_back(stripLight(mount-V3{0,.079f,0},{0,-.85f,.53f},
            {shopWidth*.33f,0,0},.065f,canopy?632.f:487.f,11.3f,.41f,1.05f,coolTint?cool:warm));
    }
    if (district==District::Foundry) {
        for (int i=0;i<3;++i)
            stockCrate(a,{shopX+shopWidth*.45f-float(i)*.43f,.104f,front+.83f},.042f*float(i),.37f);
        a.beam(WeatheredMetal,{shopX+shopWidth*.57f,.28f,front+.42f},{shopX+shopWidth*.57f,2.38f,front+.42f},
            .081f,.079f,{.65f,.66f,.56f,1});
    } else if (type%3u==1u) {
        const float x=shopX-shopWidth*.44f;
        a.beam(Timber,{x-.23f,.12f,front+.81f},{x-.23f,.91f,front+.99f},.043f,.043f);
        a.beam(Timber,{x+.23f,.12f,front+.81f},{x+.23f,.91f,front+.99f},.043f,.043f);
        a.rounded(Charcoal,{x,.575f,front+.95f},{.49f,.55f,.070f});
        lettering(a,White,"OPEN",{x,.602f,front+.991f},{1,0,0},{0,1,0},.013f,{.80f,.76f,.63f,1});
    }
    if (district!=District::Foundry && paneWidth>1.07f) {
        const float x=shopX+shopWidth*.44f;
        const float z=front+1.18f;
        a.rounded(Cement,{x,.207f,z},{.53f,.414f,.51f},{.89f,.81f,.69f,1});
        a.rounded(FoundryStone,{x,.403f,z},{.59f,.071f,.57f},{.74f,.72f,.66f,1});
        for (int stem=-1;stem<=1;++stem) {
            const V3 leaf{x+float(stem)*.134f,.56f+.13f*random01(seed+unsigned(stem+1)*79u),z+.051f*float(stem)};
            a.bucket[Foliage].add(a.crown,rf::compose(leaf,{}, {.27f,.37f,.25f}),{.77f,.89f,.57f,1});
            a.bucket[Vermilion].add(a.crown,rf::compose(leaf+V3{.022f,.157f,.018f}, {}, {.091f,.073f,.086f}),{1,.68f,.54f,1});
        }
        a.obstacle({x,.21f,z},{.59f,.42f,.57f});
        if (type%3u==0u && shopWidth>7.f) {
            const float table=shopX-shopWidth*.32f;
            a.cyl(Timber,{table,.752f,z+.075f},{.63f,.067f,.63f},{.93f,.82f,.67f,1});
            a.cyl(CastIron,{table,.36f,z+.075f},{.085f,.73f,.085f});
            a.cyl(CastIron,{table,.057f,z+.075f},{.38f,.10f,.38f});
            for (float chair:{table-.62f,table+.62f}) {
                const float facing=chair<table?1.f:-1.f;
                a.rounded(Timber,{chair,.456f,z+.075f},{.39f,.067f,.37f},shopColor);
                a.rounded(Timber,{chair-facing*.153f,.737f,z+.075f},{.067f,.27f,.34f},shopColor);
                for (float corner:{-.14f,.14f}) {
                    const float legX=chair+corner;
                    for (float leg:{-.135f,.135f})
                        a.beam(CastIron,{legX,.015f,z+.075f+leg},{legX,.44f,z+.075f+leg},.036f,.035f);
                }
            }
            a.cyl(White,{table-.075f,.821f,z+.112f},{.084f,.081f,.084f},{.93f,.91f,.86f,1});
            a.obstacle({table,.43f,z+.075f},{1.64f,.87f,.64f});
        }
    }
}

void streetFront(Art& a,float width,float depth,uint32_t seed,District district) {
    const float edge=depth*.5f+.12f,span=width*.5f;
    const auto trim=district==District::Foundry?WeatheredMetal:FoundryStone;
    for (const float side:{-1.f,1.f}) {
        const V3 base{side*(span-.37f),.43f,edge+.11f};
        a.beam(trim,base,base+V3{0,5.7f,0},.23f,.23f,{.76f,.72f,.64f,1});
        a.cube(FoundryStone,base+V3{0,.03f,0},{.41f,.23f,.38f},{.78f,.75f,.67f,1});
        if (district!=District::Eastbank) {
            for (int course=0;course<5;++course)
                a.rounded(trim,base+V3{0,.72f+float(course)*.72f,0},{course%2?.49f:.36f,.294f,.22f},
                    {.75f,.71f,.66f,1});
        }
        // Continue the district trim around the return, with a recessed
        // toe under each course to anchor the shop against its foundation.
        const bool dock=district==District::Westbank || district==District::Eastbank;
        const auto returnFinish=dock?FlutedZinc:district==District::Foundry?RibbedConcrete:RusticatedStone;
        const float run=std::min(depth*.33f,dock?2.16f:1.49f);
        const auto corner=V3{side*(span+.035f),0,edge-run*.5f};
        a.cube(Charcoal,corner+V3{0,.17f,0},{.108f,.32f,run+.048f},{.48f,.44f,.4f,1});
        a.cube(returnFinish,corner+V3{0,.53f,0},{.125f,.48f,run},{.61f,.65f,.67f,1});
        a.cube(dock?CopperPanel:FoundryStone,corner+V3{0,.82f,0},{.153f,.098f,run+.021f});
        if (dock) {
            for (float f:{-.43f,0.f,.43f})
                a.cube(AnodizedTrim,corner+V3{0,2.66f,run*f},{.158f,3.62f,.109f});
            a.cube(CoolDiffuser,corner+V3{0,4.52f,0},{.174f,.067f,run+.09f},{.32f,.74f,.85f,1});
        }
        const float x=side*(span-.16f);
        const std::array<V3,4> pipe{{{x,5.9f,edge+.31f},{x,5.5f,edge+.21f},{x,.47f,edge+.21f},{x,.34f,edge+.33f}}};
        a.bucket[WeatheredMetal].add(gfx::makeTube(pipe,.044f,8),Mat4::identity(),
            district==District::Foundry?Color{.69f,.64f,.47f,1}:Color{.51f,.57f,.56f,1});
    }
    a.cube(FoundryStone,{0,.11f,edge+.47f},{width+.16f,.17f,.82f},{.70f,.67f,.61f,1});
    if (seed%3u==0u) {
        const V3 base{span*.63f,.27f,edge+.65f};
        a.rounded(Timber,base,{.78f,.44f,.43f},{.69f,.56f,.37f,1});
        for (float side:{-1.f,1.f})
            foliageCluster(a,base+V3{side*.20f,.29f,0},.29f,seed+unsigned(side>0),{.83f,.94f,.68f,1});
    }
    const float bay=span*.74f*(seed%2u?1.f:-1.f);
    if (district==District::Foundry && seed%4u==0u) {
        serviceModule(a,{bay,0,edge+.48f},{.66f,.69f,.59f,1});
        if (seed%8u==0u) ventSteam(a,{bay-.48f,2.61f,edge+.55f},1.23f);
    } else {
        const V3 box{bay,3.46f,edge+.118f};
        a.rounded(WeatheredMetal,box,{.58f,.425f,.263f},{.66f,.66f,.61f,1});
        for (float x:{-.21f,.21f})
            a.beam(WeatheredMetal,box+V3{x,-.21f,0},box+V3{x,-.42f,-.09f},.052f,.074f);
        for (int slot=0;slot<5;++slot) a.cube(Charcoal,box+V3{-.18f+.09f*float(slot),.015f,.137f},
            {.028f,.211f,.014f},{.72f,.70f,.63f,1});
        a.pipe(WeatheredMetal,std::array{box+V3{.302f,0,0},box+V3{.48f,-.028f,-.052f},box+V3{.55f,-.11f,-.08f},
            box+V3{.55f,-.56f,-.083f}},.018f,{.79f,.77f,.67f,1});
    }
}

void neighborhoodStorefronts(Art& art,const CityLayout& city) {
    enum Business : unsigned { Cafe, Club, Grocery, Bakery, Pharmacy, Bookshop };
    struct Store {
        std::array<std::string_view,2> names;
        Color panel, ink;
    };
    constexpr std::array stores{
        Store{{"CORNER CAFE","PARKSIDE COFFEE"},{.39f,.17f,.11f,1},{1.f,.82f,.55f,1}},
        Store{{"AFTER HOURS","NIGHT SHIFT CLUB"},{.082f,.069f,.15f,1},{.74f,.51f,1.f,1}},
        Store{{"NEIGHBORHOOD GROCERY","FRESH MARKET"},{.12f,.29f,.22f,1},{.84f,1.f,.67f,1}},
        Store{{"EARLY RISE BAKERY","FRESH BREAD"},{.42f,.24f,.13f,1},{1.f,.84f,.62f,1}},
        Store{{"GLASSPORT PHARMACY","CORNER PHARMACY"},{.12f,.33f,.34f,1},{.66f,1.f,.86f,1}},
        Store{{"PAGE TURNER BOOKS","NEIGHBORHOOD BOOKSHOP"},{.21f,.19f,.34f,1},{.98f,.80f,.58f,1}},
    };
    constexpr std::array suburban{Grocery,Cafe,Bakery,Pharmacy,Bookshop};
    constexpr std::array central{Cafe,Grocery,Bookshop,Club,Bakery,Pharmacy,Club};
    std::array<unsigned,8> districts{};
    std::vector<V3> shops;
    shops.reserve(256);
    for (const auto& plot:art.art.mapBuildings) {
        if (!plot.commercial || plot.palisadeRow || !plot.sourceStreet || !plot.streetAccess || plot.halfWidth<2.8f)
            continue;
        const auto& road=city.streets()[*plot.sourceStreet];
        const auto& access=*plot.streetAccess;
        const V3 front=plot.front,right=rf::cross({0,1,0},front);
        const bool suburbanSite=road.outskirts || !city.insideBeltway(plot.center);
        const unsigned district=unsigned(plot.center.x>=0.f)+2u*unsigned(plot.center.z>=0.f)+4u*unsigned(suburbanSite);
        auto& districtCount=districts[district];
        if (districtCount>=(suburbanSite?22u:42u) || std::ranges::any_of(shops,[&](V3 p) {
            return rf::flatDistance(p,plot.center)<(suburbanSite?56.f:24.f);
        })) continue;
        const auto kind=suburbanSite?suburban[districtCount%suburban.size()]:central[districtCount%central.size()];
        const auto& style=stores[kind];
        const auto name=style.names[(district+districtCount/suburban.size())%2u];
        const float localDoor=rf::dot(access.door-plot.center,right);
        const float wall=plot.halfDepth;
        const float yaw=std::atan2(front.x,front.z);
        const float signWidth=std::clamp(plot.halfWidth*1.52f,4.2f,7.2f);
        const auto at=[&](float x,float y,float inset) {
            return plot.center+right*x+V3{0,y,0}+front*(wall+inset);
        };
        const bool nightVenue=kind==Club;
        // The narrow edge projects into the view down the block. The canopy
        // clears the pedestrian route and leaves the door and street accessible.
        const float side=localDoor<0.f?1.f:-1.f;
        const float edge=side*(plot.halfWidth-.55f);
        const auto emblem=nightVenue?MagentaLamp:(kind==Pharmacy || kind==Bookshop)?BlueLamp:AmberLamp;
        if (plot.halfWidth>3.41f && city.roadClearance(at(edge,0,1.56f))>1.17f) {
            for (float y:{2.77f,3.98f})
                art.beam(Galvanized,at(edge,y,.025f),at(edge,y,1.38f),.083f,.073f);
            art.cube(FlutedZinc,at(edge,3.37f,.94f),{.205f,1.16f,.812f},style.panel,yaw);
            for (float face:{-1.f,1.f}) {
                const auto outward=right*face;
                const auto center=at(edge,3.37f,.94f)+outward*.113f;
                art.cube(emblem,center,{.038f,.978f,.664f},style.ink,yaw);
                art.cube(Charcoal,center+outward*.029f,{.036f,.885f,.575f},style.panel,yaw);
                const auto c=center+outward*.059f;
                const auto x=front*(-face);
                for (int k=-1;k<=1;++k) {
                    const auto mid=c+V3{0,float(k)*.192f,0};
                    art.beam(emblem,mid-x*.176f-V3{0,.07f,0},mid+x*.176f+V3{0,.07f,0},.049f,.052f);
                }
            }
        }
        const auto sign=at(0.f,2.91f,.263f);
        art.cube(Charcoal,sign,{signWidth+.11f,.50f,.28f},style.panel,yaw);
        art.cube(PressedSteel,sign+front*.148f,{signWidth,.42f,.036f},style.panel,yaw);
        art.cube(nightVenue?MagentaLamp:AnodizedTrim,sign+V3{0,-.238f,0}+front*.14f,
            {signWidth,.041f,.063f},style.ink,yaw);
        const auto letteringScale=std::min(.043f,signWidth/(float(name.size())*6.4f));
        lettering(art,BacklitSign,name,sign+front*.177f,right,{0,1,0},letteringScale,style.ink);
        if (kind==Cafe || kind==Bakery || kind==Grocery) {
            constexpr int strips=8;
            const float span=signWidth/float(strips);
            for (int i=0;i<strips;++i) {
                const float left=-signWidth*.5f+float(i)*span,rightEdge=left+span;
                const Color fabric=colored(style.panel,i%2==0?1.26f:1.75f);
                art.bucket[PaintedCladding].quad(at(left,2.60f,.18f),at(rightEdge,2.60f,.18f),
                    at(rightEdge,2.37f,1.03f),at(left,2.37f,1.03f),fabric,{0,1,0});
                art.cube(PaintedCladding,at((left+rightEdge)*.5f,2.32f,1.025f),
                    {span,.105f,.034f},fabric,yaw);
            }
        } else {
            const auto trim=nightVenue?MagentaLamp:kind==Pharmacy?CoolDiffuser:WarmDiffuser;
            for (const float side:{-1.f,1.f})
                art.cube(trim,at(side*(signWidth*.50f-.12f),2.60f,.18f),{.085f,.37f,.14f},style.ink,yaw);
        }
        art.flush();
        const float opposite=localDoor>=0.f?-1.f:1.f;
        const float displayX=opposite*plot.halfWidth*.49f;
        const float paneWidth=std::min(plot.halfWidth*.63f,2.38f);
        art.cube(Charcoal,at(displayX,1.46f,.13f),{paneWidth,1.88f,.14f},style.panel,yaw);
        if (nightVenue) {
            for (unsigned i=0;i<3u;++i) {
                const float x=displayX+float(i)*.27f-.27f;
                art.cube(i==1?BlueLamp:MagentaLamp,at(x,1.37f+float(i)*.11f,.242f),
                    {.13f,.64f,.027f},style.ink,yaw);
            }
        } else {
            art.cube(InteriorWarm,at(displayX,1.56f,.201f),{paneWidth*.88f,1.53f,.026f},
                colored(style.ink,.57f),yaw);
            for (unsigned row=0;row<2u;++row) {
                const float y=.87f+.46f*float(row);
                art.cube(Timber,at(displayX,y,.268f),{paneWidth*.86f,.038f,.143f},style.panel,yaw);
                for (unsigned item=0;item<4u;++item) {
                    constexpr std::array<Color,4> packages{{{.82f,.46f,.30f,1},{.57f,.77f,.39f,1},
                        {.72f,.66f,.80f,1},{.89f,.80f,.56f,1}}};
                    const float x=displayX+(float(item)-1.5f)*paneWidth*.19f;
                    const auto coat=packages[(item+row+districtCount)%packages.size()];
                    art.cube(kind==Bookshop?RetailPrint:InteriorStock,at(x,y+.13f,.280f),
                        {paneWidth*.091f,.17f+.04f*float(item%2u),.083f},coat,yaw);
                }
            }
        }
        art.cube(AnodizedTrim,at(displayX,2.38f,.285f),{paneWidth+.11f,.058f,.18f},style.ink,yaw);
        for (const float side:{-1.f,1.f})
            art.cube(AnodizedTrim,at(displayX+paneWidth*.5f*side,1.46f,.283f),
                {.056f,1.90f,.18f},style.panel,yaw);
        art.bucket[DisplayGlass].quad(at(displayX-paneWidth*.49f,.55f,.357f),at(displayX+paneWidth*.49f,.55f,.357f),
            at(displayX+paneWidth*.49f,2.34f,.357f),at(displayX-paneWidth*.49f,2.34f,.357f),style.ink,front);
        if (kind==Cafe && rf::dot(access.sidewalk-access.door,front)>2.35f) {
            V3 table=at(displayX,0.f,.85f);
            table.y=art.pavingGrid.elevation(city,table)+.017f;
            if (streetFixtureFits(art,city,table,.82f) && std::abs(displayX-localDoor)>2.05f) {
                art.cyl(WeatheredMetal,table+V3{0,.36f,0},{.072f,.72f,.072f},style.panel);
                art.cyl(Timber,table+V3{0,.723f,0},{.68f,.053f,.68f},style.ink);
                for (const float side:{-1.f,1.f}) {
                    const auto stool=table+right*(side*.57f);
                    art.cyl(WeatheredMetal,stool+V3{0,.215f,0},{.061f,.43f,.061f},style.panel);
                    art.cyl(Timber,stool+V3{0,.43f,0},{.30f,.051f,.30f},style.ink);
                }
                art.obstacle(table+V3{0,.37f,0},{1.45f,.74f,.72f},yaw);
            }
        }
        art.flush(SceneryLayer::ArchitectureDetail);
        const auto light=nightVenue?Color{.97f,.055f,.42f,1}:kind==Pharmacy?Color{.05f,.79f,.96f,1}:
            kind==Bookshop?Color{.11f,.43f,.99f,1}:gfx::lightColorTemperature(3070.f);
        art.art.lights.push_back(stripLight(at(0.f,2.34f,.72f),front*.77f+V3{0,-1,0},
            right*(signWidth*.28f),.055f,nightVenue?985.f:686.f,14.7f,.42f,1.06f,light));
        shops.push_back(plot.center);
        ++districtCount;
        ++art.art.streetBusinessCounts[kind];
    }
}

} // namespace relay::scenery
