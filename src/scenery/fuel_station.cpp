#include "facilities.hpp"
#include "props.hpp"
#include "service_detail.hpp"

#include <cstdio>

namespace relay::scenery {
namespace {

void marketEntrance(Art& a,float front,float halfShop,float roof,Color brand,Color alloy) {
    // Match the fixed glass leaves to their jambs without adding new collision.
    const auto at=[&](float x,float y,float inset){return V3{x,y,front+inset};};
    a.cube(PressedSteel,at(0,2.724f,.112f),{4.08f,.29f,.19f},brand);
    a.cube(AnodizedTrim,at(0,2.594f,.187f),{4.10f,.057f,.132f},alloy);
    a.cube(Charcoal,at(0,2.734f,.223f),{.205f,.13f,.073f});
    a.cube(FuelDiffuser,at(0,2.734f,.262f),{.058f,.037f,.014f},{.42f,.79f,.66f,1});
    a.cube(Rubber,at(0,.248f,.642f),{3.66f,.023f,.86f});
    for (int rib=0;rib<6;++rib)
        a.cube(PressedSteel,at(0,.262f,.31f+.133f*float(rib)),{3.53f,.012f,.026f},alloy);
    for (float side:{-1.f,1.f}) {
        const float x=side*1.94f;
        a.cube(PressedSteel,at(x,1.42f,.095f),{.108f,2.34f,.117f},brand);
        a.cube(AnodizedTrim,at(x*.5f,.39f,.091f),{1.86f,.235f,.077f},alloy);
        a.cube(PressedSteel,at(x*.5f,1.263f,.103f),{1.65f,.036f,.021f},brand);
        for (float y:{1.06f,1.54f})
            a.cube(Charcoal,at(side*.14f,y,.116f),{.095f,.074f,.086f});
        a.beam(AnodizedTrim,at(side*8.15f,2.49f,.048f),at(side*8.15f,2.903f,1.02f),.074f,.081f,alloy);
        a.cube(FuelDiffuser,at(side*4.85f,2.862f,.79f),{3.23f,.042f,.146f});
        service_detail::intake(a,side,{side*halfShop,1.28f,FuelSite::shopZ-.96f},1.86f,alloy);
    }
    service_detail::camera(a,at(8.15f,2.18f,.077f),alloy);
    service_detail::serviceBox(a,-1.f,{-halfShop,1.32f,FuelSite::shopZ+1.55f},roof,alloy);
    // Safety cabinet at the end of the arcade with a recessed latch and hose window.
    constexpr Color enamel{.85f,.24f,.16f,1};
    a.cube(PaintedCladding,at(-8.20f,1.30f,.172f),{.593f,.93f,.22f},enamel);
    a.cube(Charcoal,at(-8.25f,1.32f,.288f),{.341f,.71f,.031f});
    a.cyl(PressedSteel,at(-8.25f,1.286f,.274f),{.188f,.49f,.102f},enamel);
    a.cube(AnodizedTrim,at(-8.25f,1.561f,.307f),{.205f,.057f,.069f},alloy);
    a.cube(AnodizedTrim,at(-7.984f,1.31f,.29f),{.039f,.186f,.043f},alloy);
    a.cube(SignHousing,at(2.91f,1.97f,.109f),{1.13f,.465f,.079f});
    lettering(a,FuelDiffuser,"OPEN",at(2.91f,1.97f,.157f),{1,0,0},{0,1,0},.038f,{.59f,.95f,.71f,1});
    for (float x:{2.50f,3.32f})
        a.cube(AnodizedTrim,at(x,2.51f,.124f),{.027f,.68f,.03f},alloy);
}
} // namespace

void fuelStation(Art& a,const CityLayout& city,const FuelSite& site) {
    constexpr Color whiteTrim{.86f,.90f,.86f,1}, alloy{.67f,.74f,.76f,1}, safety{.91f,.68f,.26f,1};
    constexpr Color paleTile{.91f,.85f,.71f,1}, pavement{.73f,.72f,.67f,1};
    constexpr std::array brands{Color{.22f,.69f,.62f,1},Color{.79f,.45f,.20f,1},
        Color{.25f,.53f,.74f,1},Color{.48f,.65f,.26f,1}};
    const auto brand=brands[site.name.starts_with("Westbank")?0:site.name.starts_with("Foundry")?1:
        site.name.starts_with("Eastbank")?2:3];
    const unsigned frontageSeed=site.approach.street*19241u+unsigned(site.approach.along*4.f)*829u;
    constexpr std::array shopWalls{HonedConcrete,SilkSpandrel,ChampagneAlloy,BoardConcrete,LimeRender,BattenCladding};
    const auto shopWall=shopWalls[unsigned(random01(frontageSeed)*float(shopWalls.size()))%shopWalls.size()];
    const Color shopTint{rf::mix(paleTile.r,brand.r,.26f),rf::mix(paleTile.g,brand.g,.26f),
        rf::mix(paleTile.b,brand.b,.26f),1.f};
    const auto shopFacing=colored(shopTint,rf::mix(.86f,1.08f,random01(frontageSeed+131u)));
    constexpr float lane=-FuelSite::laneDepth, canopyHeight=4.74f;
    constexpr float pumpHalfGap=.91f,canopyHalfDepth=7.24f;
    const auto sign=[&](std::string_view name,V3 position,float size,Color color={.86f,.90f,.86f,1}) {
        lettering(a,FuelDiffuser,name,position,{1,0,0},{0,1,0},size,color);
    };
    const auto light=[&](V3 p,V3 direction,float halfSpan,float lumens,float range,Color tint) {
        a.art.fuelLights.push_back(unsigned(a.art.lights.size()));
        a.art.lights.push_back(stripLight(p,direction,{halfSpan,0,0},.093f,lumens,range,.39f,.99f,tint));
    };
    const auto ground=[&](Finish finish,float x,float z,float width,float length,Color tint,float y=.025f) {
        a.bucket[finish].quad({x-width*.5f,y,z+length*.5f},{x+width*.5f,y,z+length*.5f},
            {x+width*.5f,y,z-length*.5f},{x-width*.5f,y,z-length*.5f},tint,{0,1,0});
    };
    const auto bollard=[&](float x,float z) {
        a.cyl(Galvanized,{x,.041f,z},{.31f,.078f,.31f},alloy);
        a.cyl(PaintedCladding,{x,.481f,z},{.18f,.89f,.18f},safety);
        a.cyl(RoadPaint,{x,.715f,z},{.186f,.068f,.186f},whiteTrim);
        a.obstacle({x,.48f,z},{.22f,.96f,.22f});
    };

    a.art.rainCover.addRoof(site.at(0,lane)+V3{0,canopyHeight+.42f,0},site.right*9.225f,site.outward*canopyHalfDepth);
    a.cube(StandingSeamRoof,{0,canopyHeight+.31f,lane},{18.45f,.22f,2.f*canopyHalfDepth},alloy);
    a.cube(PressedSteel,{0,canopyHeight-.08f,lane},{18.27f,.18f,2.f*canopyHalfDepth-.23f},whiteTrim);
    for (const float side:{-1.f,1.f}) {
        const float edge=lane+side*canopyHalfDepth,x=side*9.15f;
        a.cube(PaintedCladding,{0,canopyHeight+.10f,edge},{18.58f,.59f,.18f},brand);
        a.cube(PaintedCladding,{x,canopyHeight+.10f,lane},{.19f,.59f,2.f*canopyHalfDepth},brand);
        a.cube(Galvanized,{0,canopyHeight+.44f,edge},{18.73f,.088f,.20f},alloy);
        a.cube(FuelDiffuser,{0,canopyHeight-.19f,edge},{18.46f,.052f,.173f},brand);
        a.cube(FuelDiffuser,{x,canopyHeight-.19f,lane},{.12f,.052f,2.f*canopyHalfDepth},brand);
        a.cube(BridgeSteel,{0,canopyHeight-.24f,lane+side*1.29f},{17.8f,.39f,.35f},alloy);
    }
    sign(site.name,{0,canopyHeight+.11f,lane+canopyHalfDepth+.104f},.062f);
    for (int panel=-6;panel<=6;++panel)
        a.cube(Galvanized,{float(panel)*1.34f,canopyHeight-.197f,lane},{.035f,.055f,2.f*canopyHalfDepth-.35f},alloy);

    a.rounded(BoardConcrete,{0,.095f,lane},{17.12f,.19f,3.17f},pavement);
    a.obstacle({0,.13f,lane},{16.94f,.26f,2.94f});
    for (float x:{-7.45f,7.45f}) {
        a.rounded(RibbedConcrete,{x,.48f,lane},{.64f,.71f,.67f},pavement);
        a.cube(Galvanized,{x,2.75f,lane},{.32f,3.92f,.35f},alloy);
        a.cube(AnodizedTrim,{x+.169f,2.28f,lane},{.035f,3.75f,.092f},alloy);
        for (float end:{-1.f,1.f}) {
            a.beam(BridgeSteel,{x,3.53f,lane},{x,canopyHeight-.27f,lane+end*1.29f},.123f,.127f,alloy);
            a.cube(PressedSteel,{x,3.52f,lane+end*.185f},{.37f,.29f,.038f},brand);
        }
        a.obstacle({x,2.09f,lane},{.59f,4.18f,.60f});
    }
    for (unsigned row=0;row<2;++row) {
        const float side=row==0?1.f:-1.f, z=lane+side*pumpHalfGap;
        const float aisle=FuelSite::laneZ(row*2);
        for (float x:{-4.4f,4.4f}) {
            a.cube(PressedSteel,{x,canopyHeight-.27f,aisle},{4.51f,.14f,1.04f},alloy);
            a.cube(FuelDiffuser,{x,canopyHeight-.356f,aisle},{4.30f,.044f,.18f});
        }
        light({0,canopyHeight-.39f,aisle},{0,-1,0},4.55f,1220.f,17.f,{.91f,.96f,1.f,1});
        for (unsigned slot=0;slot<2;++slot) {
            const unsigned pump=row*2+slot;
            const float x=FuelSite::pumpX(pump),face=z+side*.28f;
            a.rounded(PressedSteel,{x,.977f,z},{.97f,1.64f,.51f},alloy);
            a.cube(PaintedCladding,{x,1.74f,z},{1.00f,.31f,.55f},brand);
            a.cube(SignHousing,{x,1.37f,face},{.79f,.47f,.062f});
            a.cube(CoolDiffuser,{x-.13f,1.439f,face+side*.036f},{.46f,.18f,.034f},{.43f,.67f,.60f,1});
            a.cube(AnodizedTrim,{x+.243f,1.29f,face+side*.046f},{.133f,.19f,.058f},alloy);
            for (int column=0;column<3;++column)
                a.cube(PaintedCladding,{x-.22f+float(column)*.22f,1.135f,face+side*.052f},{.16f,.071f,.039f},
                    column==0?brand:column==1?safety:whiteTrim);
            a.cube(HonedConcrete,{x,.66f,face},{.73f,.43f,.045f},whiteTrim);
            a.cube(AnodizedTrim,{x+.447f,1.285f,face},{.11f,.29f,.096f},alloy);
            a.cube(PaintedCladding,{x+.488f,1.24f,face+side*.022f},{.087f,.25f,.097f},brand);
            const std::array<V3,6> hose{{{x+.46f,1.50f,z},{x+.57f,1.22f,z},{x+.62f,.68f,z},
                {x+.61f,.42f,face},{x+.53f,.59f,face},{x+.49f,1.16f,face}}};
            a.pipe(Rubber,hose,.028f);
            const auto number=std::to_string(pump+1);
            lettering(a,FuelDiffuser,number,{x,1.754f,z+side*.283f},{side,0,0},{0,1,0},.019f,whiteTrim);
            a.obstacle({x,.963f,z},{1.13f,1.91f,.63f});
            bollard(x-1.18f,z);
            bollard(x+1.18f,z);
        }
    }

    constexpr float halfShop=FuelSite::shopWidth*.5f,buildingDepth=FuelSite::shopDepth;
    constexpr float shop=FuelSite::shopZ, front=shop+buildingDepth*.5f, back=shop-buildingDepth*.5f;
    constexpr float roof=3.61f;
    a.cube(BoardConcrete,{0,.125f,shop},{2.f*halfShop+.15f,.25f,buildingDepth+.18f},pavement);
    a.cube(InteriorTile,{0,.253f,shop},{2.f*halfShop-.27f,.013f,buildingDepth-.27f},paleTile);
    a.cube(StandingSeamRoof,{0,roof+.12f,shop},{2.f*halfShop+.74f,.29f,buildingDepth+.70f},alloy);
    a.cube(InteriorAcoustic,{0,roof-.06f,shop},{2.f*halfShop-.27f,.14f,buildingDepth-.29f});
    a.cube(shopWall,{0,1.86f,back+.12f},{2.f*halfShop,3.45f,.25f},shopFacing);
    a.cube(InteriorStock,{0,1.80f,back+.26f},{2.f*halfShop-.30f,3.16f,.035f},paleTile);
    for (float side:{-1.f,1.f}) {
        a.cube(shopWall,{side*(halfShop-.13f),1.91f,shop},{.26f,3.36f,buildingDepth},shopFacing);
        a.cube(BattenCladding,{side*(halfShop+.005f),2.64f,shop},{.043f,1.38f,buildingDepth},alloy);
        a.cube(InteriorTile,{side*(halfShop-.277f),1.4f,shop},{.035f,2.25f,buildingDepth-.42f},paleTile);
        a.cube(RibbedConcrete,{side*(halfShop-.18f),1.755f,front},{.49f,3.03f,.23f},pavement);
    }
    a.cube(PressedSteel,{0,3.285f,front},{2.f*halfShop+.23f,.63f,.24f},brand);
    a.cube(FuelDiffuser,{0,2.982f,front+.25f},{2.f*halfShop-.10f,.058f,.065f},brand);
    sign("MARKET  AND  COFFEE",{0,3.31f,front+.13f},.039f);
    a.cube(BattenCladding,{0,2.95f,front+.49f},{2.f*halfShop+.52f,.15f,1.27f},alloy);
    a.cube(BoardConcrete,{0,.12f,front+.50f},{2.f*halfShop+.41f,.24f,1.34f},pavement);
    for (int i=-4;i<=4;++i)
        a.cube(Galvanized,{float(i)*1.94f,1.637f,front+.045f},{.059f,2.76f,.092f},alloy);
    for (int i=-4;i<=3;++i) {
        const float left=float(i)*1.94f+.04f,right=left+1.86f;
        const bool door=i==-1 || i==0;
        const float sill=door?.267f:.615f, top=2.95f, glazing=front+.062f;
        a.bucket[DisplayGlass].quad({left,sill,glazing},{right,sill,glazing},
            {right,top,glazing},{left,top,glazing},{.815f,.925f,.951f,1},{0,0,1});
        if (!door) {
            a.cube(shopWall,{(left+right)*.5f,.438f,front},{1.87f,.347f,.179f},shopFacing);
            a.cube(AnodizedTrim,{(left+right)*.5f,sill,glazing},{1.87f,.064f,.112f},alloy);
        } else {
            a.cube(AnodizedTrim,{i<0?-.14f:.14f,1.30f,glazing+.063f},{.039f,.52f,.11f},alloy);
            a.cube(SatinGlass,{(left+right)*.5f,1.261f,glazing+.015f},{1.74f,.061f,.018f});
        }
    }
    for (float side:{-1.f,1.f}) a.cube(BattenCladding,{side*8.40f,1.607f,front},{1.26f,2.72f,.15f},brand);
    marketEntrance(a,front,halfShop,roof,brand,alloy);
    a.obstacle({0,1.885f,shop},{2.f*halfShop,3.77f,buildingDepth});
    for (float x:{-5.9f,0.f,5.9f}) {
        a.cube(AnodizedTrim,{x,3.35f,shop},{3.85f,.145f,.297f},alloy);
        a.cube(FuelDiffuser,{x,3.266f,shop},{3.65f,.046f,.235f},{.95f,.81f,.64f,1});
    }
    light({0,3.20f,shop},{0,-.84f,-.55f},5.55f,1280.f,11.f,{1.f,.83f,.66f,1});
    light({0,2.81f,front+.96f},{0,-.88f,.48f},6.9f,540.f,10.f,{1.f,.89f,.76f,1});

    constexpr std::array wrappers{Color{.70f,.29f,.21f,1},Color{.29f,.59f,.74f,1},
        Color{.78f,.65f,.29f,1},Color{.36f,.67f,.42f,1},Color{.71f,.53f,.68f,1}};
    for (int bay=0;bay<5;++bay) {
        const float x=-7.18f+float(bay)*2.49f;
        const float z=back+1.09f;
        a.cube(InteriorStock,{x,1.40f,z},{2.14f,2.28f,.17f},alloy);
        for (const float side:{-1.f,1.f})
            a.cube(AnodizedTrim,{x+side*1.047f,1.39f,z+.25f},{.052f,2.27f,.68f},alloy);
        for (int row=0;row<4;++row) {
            const float y=.50f+float(row)*.49f;
            a.cube(InteriorTile,{x,y,z+.24f},{2.13f,.059f,.66f},whiteTrim);
            a.cube(FuelDiffuser,{x,y-.039f,z+.559f},{2.04f,.028f,.038f},{.36f,.39f,.34f,1});
            for (int item=0;item<8;++item) {
                const auto key=unsigned(bay*41+row*29+item*7);
                const float high=.146f+.19f*random01(key+2);
                a.cube(RetailPrint,{x-.91f+float(item)*.263f,y+.031f+high*.5f,z+.307f},
                    {.134f+.074f*random01(key+7),high,.16f},wrappers[key%wrappers.size()]);
            }
        }
    }
    const float counter=front-2.28f;
    a.rounded(InteriorOak,{5.43f,.720f,counter},{3.67f,.92f,.90f});
    a.cube(InteriorTile,{5.43f,1.19f,counter},{3.77f,.095f,.98f},paleTile);
    a.cube(Charcoal,{6.34f,1.43f,counter-.095f},{.41f,.37f,.17f});
    a.cube(CoolDiffuser,{6.34f,1.445f,counter+.002f},{.34f,.23f,.028f},{.37f,.52f,.66f,1});
    a.rounded(AnodizedTrim,{4.29f,1.47f,counter-.12f},{.71f,.45f,.43f},alloy);
    for (float x:{4.09f,4.31f,4.53f}) a.cyl(InteriorPlaster,{x,1.313f,counter+.195f},{.11f,.16f,.11f},paleTile);
    for (float x:{7.28f,8.15f}) {
        const float z=back+.79f;
        a.rounded(PressedSteel,{x,1.39f,z},{.82f,2.28f,.81f},alloy);
        a.cube(FuelDiffuser,{x,2.255f,z+.423f},{.70f,.24f,.060f},{.66f,.82f,.82f,1});
        for (float y:{.66f,1.01f,1.37f,1.72f}) {
            a.cube(InteriorCool,{x,y,z+.411f},{.66f,.244f,.035f});
            for (float dx:{-.229f,-.076f,.076f,.229f})
                a.cube(RetailPrint,{x+dx,y,z+.445f},{.101f,.201f,.055f},wrappers[unsigned((dx+.23f)*18.f)%wrappers.size()]);
        }
        a.cube(DisplayGlass,{x,1.25f,z+.49f},{.69f,1.58f,.028f});
        a.cube(AnodizedTrim,{x+.284f,1.37f,z+.536f},{.049f,.41f,.055f},alloy);
    }
    for (float z:{front-1.60f,front-3.20f}) {
        a.cyl(Galvanized,{-6.12f,.683f,z},{.069f,.86f,.069f},alloy);
        a.rounded(InteriorOak,{-6.12f,1.11f,z},{.89f,.06f,.70f});
        a.rounded(InteriorLinen,{-7.18f,.70f,z},{.75f,.84f,1.10f},{.75f,.47f,.34f,1});
    }

    const auto surface=[&](V3 p) {
        const auto world=site.at(p.x,p.z);
        p.y=a.pavingGrid.elevation(city,world)-site.forecourt.y+.035f;
        return p;
    };
    const auto stripe=[&](V3 a0,V3 b0,float width,Color color) {
        const auto offset=rf::normalized(rf::cross({0,1,0},b0-a0))*(width*.5f);
        a.bucket[RoadPaint].quad(surface(a0-offset),surface(b0-offset),surface(b0+offset),surface(a0+offset),color,{0,1,0});
    };
    const auto arrow=[&](V3 center,V3 direction,float length,Color color) {
        const auto across=rf::cross({0,1,0},direction)*.61f;
        const auto root=center-direction*(length*.08f);
        a.bucket[RoadPaint].triangle(surface(center+direction*(length*.49f)),surface(root-across),surface(root+across),
            color,{0,1,0});
        stripe(center-direction*(length*.49f),root,.23f,color);
    };
    for (bool exit:{false,true}) {
        const float sign=exit?-1.f:1.f,x=sign*FuelSite::entranceOffset;
        for (float edge:{-1.f,1.f}) for (unsigned segment=0;segment<8;++segment) {
            const float z=rf::mix(-2.9f,site.apron-.28f,float(segment)/8.f);
            const float next=rf::mix(-2.9f,site.apron-.28f,float(segment+1)/8.f);
            stripe({x+edge*(site.throatHalfWidth(z)-.26f),0,z},
                   {x+edge*(site.throatHalfWidth(next)-.26f),0,next},.19f,whiteTrim);
        }
        arrow({x,0,1.35f},{0,0,-sign},3.23f,whiteTrim);
        for (unsigned pump:{0u,2u}) {
            const auto path=site.lanePath(exit,pump);
            const float outside=FuelSite::aisleSide(pump)*2.75f;
            const auto local=[&](V3 world) {
                const V3 d=world-site.forecourt;
                return V3{rf::dot(d,site.right),0,rf::dot(d,site.outward)};
            };
            const unsigned first=exit?1u:4u,last=exit?6u:9u;
            for (unsigned i=first;i<last;++i) {
                const auto p=local(path[i]),q=local(path[i+1]);
                const auto tangent=rf::normalized(q-p);
                const V3 offset=rf::cross({0,1,0},tangent)*outside;
                const auto p0=p+offset,q0=q+offset;
                if (rf::flatDistance(p0,q0)>.18f) stripe(p0,rf::mix(p0,q0,.80f),.12f,whiteTrim);
            }
            arrow({sign*10.78f,0,FuelSite::laneZ(pump)},{-1,0,0},1.86f,whiteTrim);
        }
        if (exit) {
            for (int i=-3;i<=3;++i) {
                const V3 p{x+float(i)*.84f,0,site.apron-1.20f};
                a.bucket[RoadPaint].triangle(surface(p+V3{0,0,-.39f}),surface(p+V3{.30f,0,.11f}),
                    surface(p+V3{-.30f,0,.11f}),whiteTrim,{0,1,0});
            }
        }
    }
    for (unsigned pump:{0u,2u}) {
        const float z=FuelSite::laneZ(pump)+FuelSite::aisleSide(pump)*2.75f;
        stripe({-9.6f,0,z},{9.6f,0,z},.15f,whiteTrim);
        for (float x:{-5.1f,0.f,5.1f})
            ground(CastIron,x,z+FuelSite::aisleSide(pump)*.27f,.34f,.29f,{.42f,.45f,.43f,1});
    }

    a.rounded(BoardConcrete,{0,.114f,-.65f},{6.55f,.23f,1.91f},pavement);
    a.cube(PressedSteel,{0,1.53f,-.66f},{2.68f,2.94f,.48f},brand);
    a.cube(SignHousing,{0,1.94f,-.401f},{2.40f,1.75f,.065f});
    sign("FUEL",{0,2.55f,-.355f},.049f);
    char rate[16];
    std::snprintf(rate,sizeof(rate),"%u %02u",site.centsPerLitre/100,site.centsPerLitre%100);
    sign(rate,{0,1.92f,-.355f},.064f,{.60f,.93f,.68f,1});
    a.cube(FuelDiffuser,{-.19f,1.739f,-.353f},{.066f,.067f,.013f},{.60f,.93f,.68f,1});
    sign("PER LITRE",{0,1.37f,-.355f},.032f);
    a.cube(AnodizedTrim,{0,3.04f,-.66f},{2.78f,.104f,.55f},alloy);
    a.cube(Charcoal,{0,.385f,-.66f},{2.69f,.31f,.507f});
    for (float side:{-1.f,1.f})
        a.cube(FuelDiffuser,{side*1.273f,1.846f,-.409f},{.041f,2.17f,.039f},whiteTrim);
    a.obstacle({0,1.45f,-.66f},{2.69f,2.90f,.50f});
    for (float x:{-10.06f,10.06f}) {
        a.cube(AnodizedTrim,{x,.74f,-.54f},{.07f,1.49f,.096f},alloy);
        a.cube(SignHousing,{x,1.435f,-.54f},{1.70f,.49f,.17f});
        sign(x>0.f?"ENTRY":"EXIT",{x,1.442f,-.448f},.038f);
        lettering(a,FuelDiffuser,x>0.f?"ENTRY":"EXIT",{x,1.442f,-.632f},{-1,0,0},{0,1,0},.038f,whiteTrim);
        a.cube(PressedSteel,{x,1.709f,-.54f},{1.77f,.069f,.233f},brand);
        a.cube(AnodizedTrim,{x,.129f,-.54f},{.188f,.21f,.197f},alloy);
        for (float y:{.44f,.67f,.90f})
            a.cube(RoadPaint,{x,y,-.54f},{.097f,.116f,.119f},safety);
        a.obstacle({x,.71f,-.54f},{.11f,1.44f,.12f});
    }
}

} // namespace relay::scenery
