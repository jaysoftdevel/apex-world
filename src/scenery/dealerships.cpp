#include "facilities.hpp"
#include "roads.hpp"
#include "service_detail.hpp"
#include "props.hpp"
#include "storefronts.hpp"
#include "sign_atlas.hpp"
#include "workshop_exterior.hpp"

#include <cstdio>

namespace relay::scenery {
namespace {

void showroomBackdrop(Art& a,const GarageSite& site,float width,float depth,float ceiling,float offset,bool preview) {
    const auto at=[&](float x,float y,float z){return V3{x,y,z+offset};};
    const auto panel=[&](Finish finish,V3 center,V3 size,Color color) {
        a.cube(finish,center,size,color);
        if (!preview) a.obstacle(center,size);
    };
    const auto display=[&](std::string_view text,V3 center,float size,Color color) {
        a.cube(SignHousing,center,{float(text.size())*size*6.f+.53f,.56f,.080f},color);
        lettering(a,White,text,center+V3{0,0,.043f},{1,0,0},{0,1,0},size,{.90f,.92f,.92f,1});
    };
    switch (site.tier()) {
    case DealerTier::Budget: {
        const Color enamel{.43f,.58f,.64f,1};
        const float left=-width+2.01f;
        panel(BoardConcrete,at(left,.59f,-depth+1.04f),{2.8f,1.18f,1.25f},{.65f,.68f,.65f,1});
        a.cube(LimeRender,at(left,2.38f,-depth+.37f),{3.08f,1.72f,.24f},enamel);
        display("SALES OFFICE",at(left,2.66f,-depth+.535f),.040f,enamel);
        for (int i=0;i<5;++i) {
            const auto card=at(left-1.11f+float(i)*.54f,2.10f,-depth+.54f);
            a.cube(White,card,{.33f,.41f,.017f},{.86f,.86f,.77f,1});
            for (float dy:{-.084f,-.044f,.017f,.101f})
                a.cube(Charcoal,card+V3{0,dy,.012f},{.24f,.012f,.008f},{.74f,.79f,.76f,1});
        }
        for (float x:{-width+.50f,width-.50f})
            a.cube(PressedSteel,at(x,ceiling-.37f,-depth*.47f),{.13f,.29f,depth-.98f},enamel);
        break;
    }
    case DealerTier::Mainstream: {
        const Color porcelain{.82f,.86f,.86f,1}, steelBlue{.39f,.66f,.69f,1};
        const float right=width-2.78f,back=-depth+2.12f;
        panel(InteriorPlaster,at(right,.23f,back),{4.83f,.46f,.16f},steelBlue);
        panel(DisplayGlass,at(right,1.49f,back),{4.83f,2.12f,.062f},porcelain);
        for (float x:{-2.38f,-.81f,.81f,2.38f})
            a.cube(AnodizedTrim,at(right+x,1.47f,back),{.071f,2.87f,.11f},steelBlue);
        // A box samples the entire sheet on each side. Frame a single
        // landscape campaign on the customer-facing side of the glass.
        a.cube(SignHousing,at(right,1.60f,back+.049f),{1.46f,.77f,.021f},porcelain);
        atlasSignFace(a,printAtlas,2u,CitySignType::Storefront,at(right,1.60f,back+.072f),
            {0,0,1},1.40f,.70f);
        display("CUSTOMER LOUNGE",at(right,2.77f,back+.061f),.038f,steelBlue);
        for (float z:{-3.52f,-8.70f,-13.02f}) {
            a.rounded(InteriorAcoustic,at(-width+1.19f,ceiling-.61f,z),{2.06f,.19f,2.21f},porcelain);
            a.cube(CoolDiffuser,at(-width+1.19f,ceiling-.725f,z),{1.22f,.055f,.14f},porcelain);
        }
        break;
    }
    case DealerTier::Premium: {
        const Color timber{.69f,.57f,.44f,1}, limestone{.77f,.68f,.55f,1};
        const float x=width-2.69f;
        panel(InteriorOak,at(x,1.94f,-depth+.77f),{4.29f,3.88f,1.02f},timber);
        a.cube(Charcoal,at(x,1.94f,-depth+1.30f),{3.77f,1.85f,.081f},limestone);
        display("DESIGN ATELIER",at(x,2.84f,-depth+1.356f),.040f,limestone);
        for (int i=0;i<8;++i) {
            const auto swatch=at(x-1.45f+float(i)*.41f,1.93f,-depth+1.361f);
            const float shade=.48f+.31f*random01(unsigned(i)*319u+912u);
            a.rounded(InteriorLinen,swatch,{.34f,.78f,.029f},{shade,shade*(1.f-.06f*float(i%3)),shade*.90f,1});
        }
        for (float side:{-1.f,1.f}) {
            const float rib=side*(width-1.05f);
            a.beam(InteriorOak,at(rib,ceiling-.68f,-.53f),at(rib,ceiling-.68f,-depth+.56f),.71f,.67f,timber);
            a.cube(WarmDiffuser,at(rib,ceiling-1.03f,-depth*.50f),{.079f,.043f,depth-1.31f},limestone);
        }
        break;
    }
    case DealerTier::Exotic: {
        const Color brass{.73f,.57f,.36f,1}, stone{.47f,.49f,.52f,1};
        const float x=width-3.31f,back=-depth+2.08f;
        const auto podium=at(x,.13f,back);
        a.rounded(RusticatedStone,podium,{5.38f,.26f,3.52f},stone);
        if (!preview) a.obstacle(podium,{5.38f,.26f,3.52f});
        a.rounded(AnodizedTrim,podium+V3{0,.098f,1.74f},{4.32f,.043f,.057f},brass);
        for (float side:{-1.f,1.f}) {
            const auto pillar=at(x+side*2.35f,ceiling*.40f,back-1.43f);
            panel(AnodizedTrim,pillar,{.30f,ceiling*.80f,.37f},brass);
            a.cube(WarmDiffuser,pillar+V3{0,0,.202f},{.036f,ceiling*.71f,.030f},brass);
        }
        a.cube(SignHousing,at(x,5.94f,back-1.43f),{4.79f,.66f,.40f},stone);
        lettering(a,WarmDiffuser,"PRIVATE DELIVERY",at(x,5.94f,back-1.22f),{1,0,0},{0,1,0},.041f,brass);
        for (float level:{4.35f,4.96f}) {
            const auto lamp=at(x,level,back);
            a.cube(AnodizedTrim,lamp,{3.42f,.044f,.19f},brass);
            a.cube(WarmDiffuser,lamp-V3{0,.028f,0},{3.29f,.024f,.11f});
        }
        break;
    }
    }
}

void dealerEntrance(Art& a,const GarageSite& site,float ceiling,Color trim,Color wall) {
    constexpr float opening=GarageSite::doorHalfWidth;
    const unsigned tier=unsigned(site.tier());
    const bool luxury=tier>=2;
    const float w=site.buildingHalfWidth(),d=site.buildingDepth(),frontage=w-opening;
    const float header=ceiling-1.30f,edge=luxury?1.20f:.735f;
    const auto diffuser=luxury?WarmDiffuser:NeutralDiffuser;
    // A lit surround on fixed returns, entirely outside the test-drive lane.
    for (float side:{-1.f,1.f}) {
        const float x=side*(opening+.151f);
        a.cube(luxury?HonedConcrete:PressedSteel,{x,header*.50f,.042f},{.292f,header,.234f},wall);
        a.cube(AnodizedTrim,{x,.205f,.071f},{.299f,.395f,.26f},trim);
        a.cube(Charcoal,{x,header*.5f+.18f,.161f},{.223f,header-.50f,.046f});
        a.cube(diffuser,{x-side*.068f,header*.5f+.18f,.189f},{.021f,header-.63f,.017f},trim);
        a.cube(AnodizedTrim,{x,header-.166f,.16f},{.293f,.135f,.106f},trim);

        for (float y:{1.23f,1.33f}) {
            const float length=frontage-.43f;
            a.cube(SatinGlass,{side*(opening+.32f+length*.50f),y,-.104f},
                {length,y<1.30f?.05f:.018f,.012f},trim);
        }
        // Break up the long blind side walls with folded pilasters and a
        // recessed-looking plinth. The brass tiers get paired blades.
        a.cube(BuildingPlinth,{side*(w+.014f),.267f,-d*.50f},{.074f,.53f,d-.16f},wall);
        a.cube(AnodizedTrim,{side*(w+.038f),header,-d*.50f},{.115f,.135f,d-.1f},trim);
        const int bays=3+int(tier);
        for (int bay=0;bay<=bays;++bay) {
            const float z=-.37f-(d-.74f)*float(bay)/float(bays);
            a.cube(luxury?AnodizedTrim:PressedSteel,{side*(w+.08f),ceiling*.50f,z},
                {.173f,ceiling-.09f,.164f},trim);
            if (luxury)
                a.cube(AnodizedTrim,{side*(w+.063f),ceiling*.50f,z-.21f},{.14f,ceiling-.09f,.046f},trim);
        }
        if (luxury) {
            for (float t:{.34f,.67f,1.f}) {
                const float column=side*(opening+t*frontage);
                a.cube(AnodizedTrim,{column,header*.5f,.007f},{.086f,header,.238f},trim);
                a.cube(WarmDiffuser,{column,header*.5f,.132f},{.024f,header-.32f,.015f},trim);
            }
        } else {
            const float ventZ=-d+.37f+.5f*(d-.74f)/float(bays);
            service_detail::intake(a,side,{side*w,1.58f,ventZ},1.95f,trim);
        }
        a.cube(diffuser,{side*(opening+frontage*.5f),header-.097f,edge-.16f},
            {frontage-.46f,.036f,.065f},trim);
    }
    a.cube(AnodizedTrim,{0,header+.01f,edge+.014f},{2.f*w+.39f,.112f,.042f},trim);
    a.cube(diffuser,{0,header+.01f,edge+.039f},{5.f,.047f,.02f},trim);
    service_detail::entryPanel(a,{opening+.184f,1.26f,.18f},trim);
    service_detail::camera(a,{-opening-.15f,header-.51f,.18f},trim);
}
} // namespace

void dealerShowroom(Art& a,const GarageSite& site,bool detail,bool preview) {
    const unsigned tier=unsigned(site.tier());
    const bool luxury=tier>=2;
    const float w=preview?std::max(9.4f,site.buildingHalfWidth()):site.buildingHalfWidth();
    const float d=site.buildingDepth()+(preview?std::array{0.f,1.7f,3.2f,4.8f}[tier]:0.f);
    const float ceiling=std::array{3.9f,5.1f,6.6f,8.2f}.at(tier),opening=GarageSite::doorHalfWidth;
    const float shift=preview?7.6f:0.f;
    const Color trim=std::array{Color{.34f,.53f,.62f,1},Color{.64f,.76f,.81f,1},
        Color{.74f,.60f,.41f,1},Color{.87f,.68f,.36f,1}}[tier];
    const Color wall=std::array{Color{.51f,.54f,.53f,1},Color{.79f,.79f,.74f,1},
        Color{.29f,.33f,.34f,1},Color{.23f,.25f,.28f,1}}[tier];
    const Color floor=std::array{Color{.47f,.49f,.50f,1},Color{.74f,.75f,.71f,1},
        Color{.54f,.56f,.58f,1},Color{.43f,.45f,.48f,1}}[tier];
    const auto at=[&](float x,float y,float z){return V3{x,y,z+shift};};
    const auto solid=[&](Finish finish,V3 center,V3 size,Color color) {
        a.cube(finish,center,size,color);
        if (!preview) a.obstacle(center,size);
    };
    if (!detail) {
        solid(Cement,at(0.f,-.12f,-d*.5f),{2.f*w,.26f,d},floor);
        if (tier>=1) {
            const float spacing=luxury?1.83f:2.41f;
            for (float x=-w+spacing;x<w-.60f;x+=spacing)
                a.cube(Charcoal,at(x,.013f,-d*.5f),{luxury?.033f:.048f,.012f,d-.35f},trim);
            for (float z=-d+spacing;z<-.35f;z+=spacing)
                a.cube(Charcoal,at(0.f,.013f,z),{2.f*w-.34f,.012f,luxury?.033f:.048f},trim);
            if (luxury) {
                for (float side:{-1.f,1.f})
                    a.cube(AnodizedTrim,at(side*2.45f,.014f,-d*.5f),{.043f,.015f,d-.58f},trim);
            }
        }
        solid(InteriorPlaster,at(0.f,ceiling*.5f,-d+.17f),{2.f*w,ceiling,.34f},wall);
        for (float side:{-1.f,1.f}) {
            solid(InteriorPlaster,at(side*(w-.16f),ceiling*.5f,-d*.5f),{.32f,ceiling,d},wall);
            const float frontage=w-opening;
            const float sideX=side*(opening+frontage*.5f);
            const float lower=luxury?.35f:.79f;
            solid(WeatheredMetal,at(sideX,lower*.5f,-.21f),{frontage,lower,.42f},trim);
            const float glassHeight=ceiling-lower-1.10f;
            solid(DisplayGlass,at(sideX,lower+glassHeight*.5f,-.15f),{frontage,glassHeight,.072f},{.79f,.87f,.90f,.24f});
            for (float f:{.03f,.34f,.67f,1.f})
                a.cube(AnodizedTrim,at(side*(opening+frontage*f),lower+glassHeight*.5f,-.077f),
                    {.092f,glassHeight+.2f,.115f},trim);
            if (luxury) {
                for (float z:{-3.05f,-7.6f,-11.9f})
                    solid(AnodizedTrim,at(side*(w-1.07f),ceiling*.5f,z),{.36f,ceiling,.40f},trim);
            }
        }
        const float header=ceiling-1.30f;
        solid(Charcoal,at(0.f,(ceiling+header)*.5f,-.12f),{2.f*w,1.30f,.39f},wall);
        solid(Roof,at(0.f,ceiling+.12f,-d*.5f),{2.f*w+.75f,.35f,d+.56f},trim);
        a.cube(WeatheredMetal,at(0.f,header+.01f,.43f),{2.f*w+.36f,.18f,luxury?1.54f:.61f},trim);
        a.cube(SignHousing,at(0.f,header+.57f,.102f),{std::min(w*1.72f,17.4f),.86f,.24f},wall);
        lettering(a,luxury?WarmDiffuser:NeutralDiffuser,site.label(),at(0.f,header+.58f,.246f),
            {1,0,0},{0,1,0},std::min(.122f,w*1.65f/(float(site.label().size())*6.f)),trim);
        if (!preview) {
            a.art.lights.push_back(stripLight(at(0.f,header-.1f,.19f),{0,-.96f,.27f},{2.5f,0,0},.09f,
                1750.f,15.f,.43f,1.04f,gfx::lightColorTemperature(3500.f)));
            const float start=-3.55f,end=-10.64f;
            for (float side:{-1.f,1.f})
                a.bucket[RoadPaint].quad(at(side*2.15f-.045f,.017f,start),at(side*2.15f+.045f,.017f,start),
                    at(side*2.15f+.045f,.017f,end),at(side*2.15f-.045f,.017f,end),trim,{0,1,0});
        }
        return;
    }

    if (!preview) dealerEntrance(a,site,ceiling,trim,wall);
    const V3 counter=at(w-1.46f,.53f,-d+2.35f);
    solid(luxury?Timber:WeatheredMetal,counter,{1.27f,1.06f,tier==0?1.96f:3.34f},trim);
    a.rounded(luxury?AnodizedTrim:Paving,counter+V3{0,.56f,0},{1.37f,.14f,tier==0?2.08f:3.46f},wall);
    a.cube(Charcoal,counter+V3{-.19f,.86f,.53f},{.47f,.35f,.078f});
    a.cube(CoolWindow,counter+V3{-.19f,.86f,.577f},{.40f,.281f,.019f},{.32f,.58f,.71f,1});
    const auto sofa=[&](V3 p,float yaw,float length,Color shade) {
        const auto part=[&](V3 q,V3 size){a.rounded(InteriorPlaster,p+rf::rotate(q,yaw),size,shade,yaw);};
        part({0,.20f,0},{length,.40f,.79f});
        part({0,.50f,-.32f},{length,.61f,.22f});
        for (float side:{-1.f,1.f}) part({side*(length*.5f-.09f),.40f,.02f},{.18f,.45f,.70f});
        if (!preview) a.obstacle(p+V3{0,.42f,0},{length,.84f,.81f},yaw);
    };
    if (tier==0) {
        for (float z:{-4.1f,-5.27f,-6.44f})
            sofa(at(-w+1.02f,0.f,z),rf::pi*.5f,.84f,{.59f,.61f,.62f,1});
        a.cube(WeatheredMetal,at(w-1.05f,1.16f,-d+4.9f),{.53f,2.25f,1.94f},trim);
        for (unsigned shelf=0;shelf<5;++shelf)
            a.cube(Steel,at(w-1.37f,.33f+float(shelf)*.38f,-d+4.9f),{.23f,.055f,1.83f},wall);
    } else {
        sofa(at(-w+1.24f,0.f,-d+3.32f),rf::pi*.5f,luxury?3.f:2.31f,
            luxury?Color{.73f,.57f,.39f,1}:Color{.54f,.62f,.60f,1});
        a.rounded(luxury?AnodizedTrim:Timber,at(-w+2.54f,.31f,-d+3.22f),{.91f,.62f,1.34f},trim);
        for (float side:{-1.f,1.f}) {
            const V3 planter=at(side*(w-1.31f),.26f,-2.0f);
            a.cyl(Paving,planter,{.61f,.52f,.61f},wall);
            for (float x:{-.13f,.12f,.29f})
                a.bucket[Foliage].add(a.crown,rf::compose(planter+V3{x,.66f,-x*.45f},{},{.35f,.91f,.29f}),
                    {.42f,.57f,.30f,1});
        }
    }
    for (float z:{-2.8f,-7.6f,-12.1f,-16.3f}) {
        if (-z>d-1.05f) continue;
        const auto lamp=at(0.f,ceiling-.31f,z);
        const float length=luxury?2.f*w*.70f:w*1.25f;
        a.cube(luxury?Charcoal:WeatheredMetal,lamp,{length,.17f,luxury?.48f:.28f},trim);
        a.cube(luxury?WarmDiffuser:NeutralDiffuser,lamp-V3{0,.104f,0},{length-.38f,.04f,.19f});
        const float power=preview?(luxury?545.f:415.f):(luxury?1600.f:1250.f);
        a.art.lights.push_back(stripLight(lamp-V3{0,.18f,0},{0,-1,0},{length*.42f,0,0},.15f,
            power,17.f,.58f,1.16f,gfx::lightColorTemperature(luxury?3310.f:4300.f)));
    }
    if (luxury) {
        const auto display=at(0.f,2.45f,-d+.78f);
        for (int i=-7;i<=7;++i) {
            const float x=float(i)*w*.097f;
            a.cube(i%2?Timber:AnodizedTrim,at(x,ceiling*.5f,-d+.44f),
                {i%2?.16f:.11f,ceiling-.43f,.075f},trim);
        }
        a.rounded(Charcoal,display,{w*1.30f,2.08f,.23f});
        lettering(a,WarmDiffuser,tier==3?"SIGNATURE COLLECTION":"GRAND TOURING",display+V3{0,.05f,.15f},
            {1,0,0},{0,1,0},.126f,trim);
        for (float side:{-1.f,1.f}) {
            const auto bed=at(side*(w-2.58f),.057f,-7.60f);
            a.rounded(Paving,bed,{3.12f,.114f,5.83f},floor);
            a.cube(AnodizedTrim,bed+V3{0,.068f,2.82f},{2.98f,.026f,.060f},trim);
        }
    }
    if (tier==3) {
        const auto chandelier=at(0.f,ceiling-1.16f,-7.6f);
        for (unsigned i=0;i<32;++i) {
            const float t=float(i)/32.f*2.f*rf::pi;
            const float next=float(i+1)/32.f*2.f*rf::pi;
            const auto point=[&](float angle){return chandelier+V3{2.32f*std::cos(angle),0,2.32f*std::sin(angle)};};
            a.beam(AnodizedTrim,point(t),point(next),.10f,.085f,trim);
            a.cyl(WarmDiffuser,point(t)-V3{0,.095f,0},{.071f,.17f,.071f});
            if (i%8u==0u) a.beam(Steel,point(t),point(t)+V3{0,.94f,0},.025f,.025f,trim);
        }
    }
    showroomBackdrop(a,site,w,d,ceiling,shift,preview);
}

void driveInGarage(Art& a,const CityLayout& city,const GarageSite& site,bool detail) {
    if (site.kind==Facility::Safehouse) {
        safehouseExterior(a,city,site,detail);
        return;
    }
    if (site.dealer()) {
        dealerShowroom(a,site,detail);
        return;
    }
    driveInWorkshop(a,city,site,detail);
}

} // namespace relay::scenery
