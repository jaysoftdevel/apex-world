#include "facilities.hpp"
#include "roads.hpp"
#include "props.hpp"
#include "storefronts.hpp"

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
        a.cube(PrintedAd,at(right,1.60f,back+.049f),{1.46f,1.08f,.021f},porcelain);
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
    constexpr float w=GarageSite::halfWidth,d=GarageSite::depth,opening=GarageSite::doorHalfWidth;
    const bool bodyShop=site.kind==Facility::BodyWorks, repair=site.kind==Facility::Repair;
    const auto plan=workshopLayout(site);
    const auto room=bodyShop?WorkshopRoom::Body:repair?WorkshopRoom::Repair:WorkshopRoom::Performance;
    constexpr float doorHeight=3.83f;
    const float ceiling=plan.hallHeight;
    const auto masonry=plan.wall;
    const auto roof=plan.roof;
    const Color brick=plan.masonry,steel=plan.trim;
    const V3 offices{plan.officeOffset,ceiling+.125f,-plan.officeDepth*.5f-plan.officeSetback-1.42f};
    const Color bayMark=repair?Color{1.f,.56f,.22f,1}:bodyShop?Color{.33f,.86f,.92f,1}:Color{.77f,.92f,.35f,1};
    const auto shaped=[&](float x,float z,float lift) {
        const auto p=site.at(x,z);
        return V3{x,city.elevation(p.x,p.z)-site.door.y+lift,z};
    };
    const auto slab=[&](Finish finish,float left,float right,float start,float end,float lift,Color color) {
        a.bucket[finish].quad(shaped(left,start,lift),shaped(right,start,lift),shaped(right,end,lift),
            shaped(left,end,lift),color,{0,1,0});
    };
    if (detail) {
        workshopOfficeFloors(a,plan,room,offices,plan.officeWidth,plan.officeDepth,false,true);
        const auto placeStation=[&](WorkshopRoom room,float x,float z) {
            workshopStation(a,room,shaped(x,z,.043f),true);
        };
        if (bodyShop) {
            placeStation(WorkshopRoom::Body,-6.36f,-12.63f);
            placeStation(WorkshopRoom::Paint,6.36f,-13.55f);
        } else if (repair) {
            placeStation(WorkshopRoom::Repair,-6.26f,-10.65f);
            placeStation(WorkshopRoom::Repair,6.26f,-13.50f);
        } else {
            placeStation(WorkshopRoom::Performance,-6.26f,-10.65f);
            placeStation(WorkshopRoom::Performance,6.26f,-13.50f);
        }
        for (float side:{-1.f,1.f}) {
            const float x=side*6.92f;
            for (float z:{-3.2f,-5.7f}) {
                a.cube(WeatheredMetal,{x,.47f,z},{1.95f,.89f,.86f},{.68f,.27f,.17f,1});
                a.cube(Steel,{x,.947f,z},{2.01f,.081f,1.01f},steel);
                for (int shelf=0;shelf<4;++shelf) {
                    const float y=.31f+float(shelf)*.143f;
                    a.cube(Charcoal,{x,y,z+.439f},{1.79f,.016f,.021f},{.65f,.66f,.59f,1});
                    a.cube(Steel,{x,y+.054f,z+.466f},{.48f,.032f,.035f});
                }
                a.obstacle({x,.45f,z},{1.95f,.9f,.86f});
                a.cyl(CastIron,{x+side*.47f,1.04f,z+.224f},{.21f,.15f,.21f},{.76f,.60f,.39f,1});
                a.cube(WeatheredMetal,{x+side*.22f,1.091f,z-.18f},{.43f,.21f,.28f},steel);
            }
            const float post=side*(opening+.19f);
            a.cyl(Steel,{post,.57f,.61f},{.22f,1.16f,.22f},{.76f,.61f,.35f,1});
            a.cyl(Accent,{post,.89f,.61f},{.23f,.21f,.23f},{.84f,.91f,.63f,1});
            a.obstacle({post,.57f,.61f},{.23f,1.14f,.23f});
            for (float z:{-2.25f,-6.8f,-11.35f}) {
                a.cube(WeatheredMetal,{side*4.13f,4.38f,z},{1.38f,.15f,.41f},steel);
                a.cube(WarmWindow,{side*4.13f,4.295f,z},{1.23f,.036f,.29f},{.92f,.90f,.81f,1});
            }
            const auto edge=side*6.65f;
            a.cube(Charcoal,{edge,2.81f,.216f},{2.90f,1.02f,.073f});
            const auto sign=repair?(side<0?"DIAGNOSTICS":"RECOVERY"):bodyShop?(side<0?"PANEL WORK":"PAINT BOOTH"):
                (side<0?"DYNO TEST":"UPGRADES");
            lettering(a,White,sign,{edge,2.81f,.257f},{1,0,0},{0,1,0},.044f);
            if (repair) {
                a.cube(BridgeSteel,{side*2.77f,1.47f,-7.60f},{.23f,2.94f,.28f},{.89f,.41f,.28f,1});
                a.cube(WeatheredMetal,{side*2.78f,.20f,-7.62f},{.47f,.16f,.68f},steel);
            }
            if (bodyShop) for (int sample=0;sample<5;++sample) {
                const float z=-10.8f+float(sample)*1.08f;
                const V3 panel{side*8.80f,2.1f,z};
                a.cube(Steel,panel,{.10f,.89f,.64f},steel);
                a.rounded(WeatheredMetal,panel-V3{side*.070f,0,0},{.058f,.67f,.49f},
                    { .26f+sample*.119f,.65f-sample*.081f,.86f-sample*.057f,1 });
            }
        }
        a.beam(Steel,{-w+.21f,4.55f,-11.35f},{w-.21f,4.55f,-11.35f},.23f,.27f,steel);
        for (const float x:{-6.47f,6.47f}) {
            const V3 duct{x,4.70f,-13.22f};
            a.pipe(WeatheredMetal,std::array{duct+V3{0,-.32f,1.9f},duct+V3{0,0,1.65f},
                duct+V3{0,0,-1.85f},duct+V3{0,.23f,-2.14f}},bodyShop?.27f:.15f,steel);
            a.cube(NeutralDiffuser,duct+V3{0,-.30f,-.21f},{.47f,.07f,2.22f});
        }
        return;
    }
    slab(Cement,-w,w,-d,.015f,.033f,{.67f,.70f,.69f,1});
    for (int i=0;i<8;++i) {
        const float distance=site.apron/8.f;
        slab(FoundryPaving,-opening-.34f,opening+.34f,float(i)*distance,float(i+1)*distance,.030f,{.77f,.77f,.71f,1});
    }
    const auto solid=[&](Finish finish,V3 center,V3 size,Color color) {
        a.cube(finish,center,size,color);
        a.obstacle(center,size);
    };
    solid(masonry,{0,(ceiling-.25f)*.5f,-d+.22f},{2.f*w,ceiling+.25f,.44f},brick);
    for (float side:{-1.f,1.f}) {
        solid(masonry,{side*(w-.19f),(ceiling-.25f)*.5f,-d*.5f},{.38f,ceiling+.25f,d},brick);
        solid(masonry,{side*(w+opening)*.5f,(doorHeight-.25f)*.5f,-.23f},
              {w-opening,doorHeight+.25f,.46f},brick);
        a.cube(Steel,{side*(opening+.052f),doorHeight*.50f,.014f},{.107f,doorHeight,.23f},steel);
        for (float z:{-10.27f,-8.56f,-6.85f,-5.14f}) {
            const float x=side*2.44f;
            slab(RoadPaint,x-.065f,x+.065f,z,std::min(z+1.36f,-4.55f),paintLift,bayMark);
        }
        const float windowX=side*6.65f;
        const auto frontWindow=bodyShop?.93f:repair?1.03f:1.47f;
        a.cube(Glass,{windowX,frontWindow+1.25f,.030f},{3.29f,frontWindow,.065f},steel);
        a.cube(FoundryStone,{windowX,frontWindow*.5f+1.21f,.074f},{3.37f,.09f,.25f},brick);
        for (float x:{-.98f,0.f,.98f})
            a.cube(AnodizedTrim,{windowX+x,frontWindow+1.25f,.071f},{.067f,frontWindow,.043f},steel);
        for (float z:{-3.80f,-8.64f,-13.45f}) {
            const float y=ceiling-(bodyShop?1.25f:1.1f);
            a.cube(Glass,{side*(w+.025f),y,z},{.076f,bodyShop?1.11f:.70f,3.8f},steel);
            a.cube(AnodizedTrim,{side*(w+.071f),y-.376f,z},{.105f,.088f,3.9f},steel);
            for (float frame:{-1.10f,0.f,1.10f})
                a.cube(AnodizedTrim,{side*(w+.082f),y,z+frame},{.077f,bodyShop?1.13f:.74f,.090f},steel);
        }
    }
    solid(masonry,{0,(ceiling+doorHeight)*.5f,-.23f},{2.f*w,ceiling-doorHeight,.46f},brick);
    solid(roof,{0,ceiling,-d*.5f},{2.f*w+.43f,.31f,d+.43f},steel);
    workshopOfficeFloors(a,plan,room,offices,plan.officeWidth,plan.officeDepth,false,false);
    a.cube(WeatheredMetal,{0,ceiling-.30f,.197f},{2.f*w+.29f,.257f,.31f},steel);
    if (bodyShop) {
        a.cube(PressedSteel,{w*.50f,ceiling+.34f,-12.28f},{3.65f,.66f,5.25f},steel);
        a.cube(OxidizedZinc,{w*.50f,ceiling+.73f,-12.28f},{4.06f,.19f,5.62f},steel);
        for (float x:{w*.35f,w*.61f}) a.cyl(Galvanized,{x,ceiling+1.16f,-12.82f},{.41f,.84f,.41f},steel);
    } else if (repair) {
        a.cube(CorrugatedMetal,{0,doorHeight-.19f,.86f},{2.f*w-.53f,.18f,1.44f},steel);
    } else {
        a.cube(PressedSteel,{0,ceiling+.37f,-.67f},{2.f*w-.30f,1.11f,1.24f},steel);
        a.cube(Glass,{0,ceiling+.36f,-.019f},{2.f*w-1.51f,.68f,.072f},{.44f,.56f,.62f,1});
        for (int i=-4;i<=4;++i)
            a.cube(Steel,{float(i)*1.63f,ceiling+.36f,.04f},{.12f,.75f,.084f},steel);
    }
    a.cube(Steel,{0,doorHeight+.10f,.093f},{2.f*opening+.28f,.22f,.31f},steel);
    a.cube(Charcoal,{0,4.49f,.203f},{9.4f,.80f,.298f},{.65f,.70f,.70f,1});
    const float fontSize=std::min(.108f,8.72f/(float(site.label().size())*6.f));
    lettering(a,bodyShop?BlueLamp:AmberLamp,site.label(),
        {0,4.49f,.365f},{1,0,0},{0,1,0},fontSize,bayMark);
    a.rounded(Charcoal,{0,4.023f,.35f},{6.78f,.094f,.27f},{.72f,.74f,.72f,1});
    a.cube(WarmDiffuser,{0,3.968f,.395f},{6.63f,.032f,.159f});
    a.art.lights.push_back(stripLight({0,3.924f,.39f},{0,-.91f,.42f},{3.19f,0,0},.079f,
        1180.f,13.f,.41f,1.06f,gfx::lightColorTemperature(3330.f)));
    slab(RoadPaint,-2.505f,2.505f,-10.76f,-10.63f,paintLift,bayMark);
    slab(RoadPaint,-2.505f,2.505f,-4.55f,-4.42f,paintLift,bayMark);
    for (float z:{-1.7f,-6.5f,-11.2f}) {
        a.beam(WeatheredMetal,{-w,4.67f,z},{w,4.67f,z},.18f,.26f,steel);
        a.cube(NeutralDiffuser,{0,4.578f,z},{5.4f,.034f,.25f},{.91f,.96f,.99f,1});
        a.art.lights.push_back(stripLight({0,4.50f,z},{0,-1,0},{2.55f,0,0},.118f,
            1840.f,13.f,.58f,1.17f,gfx::lightColorTemperature(4230.f)));
    }
}

} // namespace relay::scenery
