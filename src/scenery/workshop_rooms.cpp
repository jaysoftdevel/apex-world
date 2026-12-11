#include "facilities.hpp"

namespace relay::scenery {
namespace {

constexpr Color alloy{.66f,.74f,.79f,1}, graphite{.34f,.39f,.42f,1};
constexpr Color ivory{.87f,.90f,.91f,1}, coolWhite{.77f,.94f,1.f,1};
constexpr Color yellow{.97f,.78f,.36f,1}, red{.79f,.24f,.16f,1}, blue{.27f,.61f,.72f,1};

void cabinet(Art& a,V3 p,Color color) {
    a.rounded(WeatheredMetal,p+V3{0,.56f,0},{1.37f,1.10f,.63f},color);
    a.rounded(Steel,p+V3{0,1.12f,0},{1.43f,.095f,.71f},alloy);
    for (int i=0;i<5;++i) {
        const auto drawer=p+V3{0,.23f+float(i)*.178f,.327f};
        a.cube(PressedSteel,drawer,{1.27f,.155f,.032f},color);
        a.cube(Steel,drawer+V3{0,.041f,.029f},{.71f,.021f,.046f},alloy);
    }
}

void rollingRoad(Art& a,V3 p) {
    a.rounded(BoardConcrete,p+V3{0,.064f,0},{4.24f,.128f,5.25f},graphite);
    for (float x:{-1.10f,1.10f}) {
        a.rounded(CastIron,p+V3{x,.137f,.56f},{1.28f,.027f,2.24f},graphite);
        for (float z:{-.17f,.17f,.53f,.89f,1.25f}) {
            const Quat axis{0,0,.7071068f,.7071068f};
            a.bucket[Steel].add(a.cylinder,rf::compose(p+V3{x,.169f,z},axis,{.30f,1.17f,.30f}),alloy);
        }
        a.cube(Accent,p+V3{x,.138f,-1.69f},{1.14f,.014f,.12f},yellow);
    }
    a.rounded(Charcoal,p+V3{0,1.57f,-2.14f},{3.74f,.78f,.31f},graphite);
    for (float side:{-1.f,1.f}) {
        a.beam(Steel,p+V3{side*1.72f,.13f,-2.14f},p+V3{side*1.72f,1.33f,-2.14f},.12f,.15f,alloy);
        a.rounded(CoolWindow,p+V3{side*.91f,1.57f,-1.973f},{1.56f,.58f,.019f},{.35f,.63f,.73f,1});
        for (int i=0;i<9;++i) {
            const float height=.024f+.22f*std::sin(.149f*float(i));
            a.cube(NeutralDiffuser,p+V3{side*.91f-.52f+float(i)*.065f,1.35f+height*.5f,-1.955f},
                {.029f,height,.013f},side>0?yellow:coolWhite);
        }
    }
    lettering(a,White,"DYNO",p+V3{0,1.57f,-1.956f},{1,0,0},{0,1,0},.030f,ivory);
}

void alignmentBench(Art& a,V3 p) {
    a.rounded(BridgeSteel,p+V3{0,.21f,0},{3.93f,.42f,5.18f},blue);
    for (float side:{-1.f,1.f}) {
        a.rounded(CastIron,p+V3{side*1.16f,.434f,0},{1.02f,.026f,5.06f},graphite);
        a.cube(Accent,p+V3{side*1.81f,.443f,0},{.093f,.044f,4.92f},yellow);
        for (float z:{-1.72f,-.2f,1.47f}) {
            a.cube(Steel,p+V3{side*1.16f,.45f,z},{.79f,.035f,.09f},alloy);
            a.cube(Tar,p+V3{side*1.52f,.474f,z},{.083f,.043f,.38f});
        }
    }
    const V3 carriage=p+V3{1.83f,.18f,-1.8f};
    a.rounded(Accent,carriage,{.43f,.24f,1.36f},blue);
    a.beam(WeatheredMetal,carriage,carriage+V3{0,1.91f,0},.18f,.18f,blue);
    a.beam(Steel,carriage+V3{0,1.78f,0},carriage+V3{-.82f,.40f,.48f},.062f,.059f,alloy);
    a.beam(WeatheredMetal,carriage+V3{0,1.67f,0},carriage+V3{-.26f,1.77f,.5f},.086f,.093f,yellow);
    for (int i=0;i<6;++i) {
        const float z=-2.2f+.39f*float(i);
        a.cube(White,p+V3{-1.96f,.45f,z},{.067f,.016f,.12f},ivory);
    }
}

void paintGrates(Art& a,V3 p,float length) {
    const Color grid{.47f,.54f,.56f,1};
    for (float x:{-1.05f,1.05f}) {
        a.cube(Charcoal,p+V3{x,.014f,0},{.67f,.024f,length},graphite);
        for (float z=-length*.5f+.09f;z<length*.5f-.042f;z+=.112f) {
            a.cube(Galvanized,p+V3{x,.029f,z},{.64f,.009f,.057f},grid);
        }
        for (float side:{-1.f,1.f})
            a.cube(AnodizedTrim,p+V3{x+side*.327f,.028f,0},{.025f,.016f,length},alloy);
    }
}

void paintBooth(Art& a,V3 p) {
    a.cube(InteriorTile,p+V3{0,.031f,0},{4.25f,.052f,5.36f},ivory);
    paintGrates(a,p+V3{0,.050f,0},4.75f);
    a.cube(PressedSteel,p+V3{0,1.73f,-2.53f},{4.25f,3.46f,.19f},ivory);
    a.cube(PressedSteel,p+V3{0,3.50f,0},{4.30f,.19f,5.40f},ivory);
    for (const float side:{-1.f,1.f}) {
        const float x=side*2.045f;
        a.cube(PaintedCladding,p+V3{x,.62f,.042f},{.19f,1.24f,5.13f},ivory);
        a.cube(PaintedCladding,p+V3{x,2.91f,.042f},{.19f,1.10f,5.13f},ivory);
        a.cube(DisplayGlass,p+V3{x,1.847f,.04f},{.061f,1.23f,4.96f},coolWhite);
        for (float z:{-2.46f,0.f,2.52f})
            a.cube(AnodizedTrim,p+V3{x,1.74f,z},{.23f,3.46f,.102f},alloy);
        a.cube(BlueBrick,p+V3{x-side*.105f,.76f,.04f},{.022f,.096f,4.88f},blue);
        for (float z:{-1.71f,0.f,1.71f})
            a.cube(NeutralDiffuser,p+V3{x-side*.31f,2.82f,z},{.078f,.033f,1.44f},coolWhite);
    }
    a.cube(SignHousing,p+V3{0,3.23f,2.63f},{3.18f,.32f,.107f},graphite);
    lettering(a,White,"FINISH BOOTH",p+V3{0,3.23f,2.69f},{1,0,0},{0,1,0},.036f,ivory);
    a.cube(Glass,p+V3{0,1.89f,-2.421f},{2.86f,.69f,.019f},blue);
    for (float x:{-1.46f,0.f,1.46f}) {
        a.cube(AnodizedTrim,p+V3{x,1.9f,-2.402f},{.067f,.74f,.027f},alloy);
        a.cube(InteriorAcoustic,p+V3{x,.68f,-2.414f},{.83f,.82f,.032f},graphite);
    }
    a.art.lights.push_back(stripLight(p+V3{0,3.26f,.22f},{0,-1,0},{1.6f,0,0},.12f,
        720.f,8.f,.62f,1.17f,gfx::lightColorTemperature(5100.f)));
}

void partsDisplay(Art& a,V3 p) {
    a.cube(CorrugatedMetal,p+V3{0,1.74f,-.28f},{4.85f,3.42f,.16f},ivory);
    for (float x:{-2.39f,0.f,2.39f})
        a.beam(BridgeSteel,p+V3{x,.04f,-.098f},p+V3{x,3.40f,-.098f},.087f,.077f,blue);
    for (const float x:{-1.27f,1.27f}) {
        for (const float y:{1.23f,2.53f}) {
            const V3 center=p+V3{x,y,.18f};
            a.rounded(WeatheredMetal,center,{2.17f,.37f,.33f},x>0.f?blue:red,x*.11f);
            a.rounded(Charcoal,center+V3{0,-.045f,.168f},{1.63f,.102f,.035f},graphite,x*.11f);
            for (float side:{-1.f,1.f})
                a.rounded(Steel,center+V3{side*.66f,.019f,.191f},{.18f,.07f,.033f},alloy,x*.11f);
        }
    }
    a.cube(Charcoal,p+V3{0,3.48f,.039f},{4.84f,.39f,.21f},graphite);
    lettering(a,White,"PANEL FITTING",p+V3{0,3.48f,.150f},{1,0,0},{0,1,0},.042f,ivory);
}

void finishSamples(Art& a,V3 p) {
    cabinet(a,p+V3{-1.41f,0,0},ivory);
    cabinet(a,p+V3{0,0,0},ivory);
    cabinet(a,p+V3{1.41f,0,0},ivory);
    a.cube(InteriorPlaster,p+V3{0,2.30f,-.28f},{4.24f,2.34f,.10f},ivory);
    a.cube(NeutralDiffuser,p+V3{0,2.92f,-.18f},{3.97f,.068f,.093f},coolWhite);
    for (int i=0;i<18;++i) {
        const float x=(float(i%9)-4.f)*.397f,y=1.69f+float(i/9)*.54f;
        const Color color{
            .45f+.50f*std::sin(float(i+1)*1.11f)*std::sin(float(i+1)*1.11f),
            .24f+.67f*std::sin(float(i+6)*.74f)*std::sin(float(i+6)*.74f),
            .27f+.63f*std::sin(float(i+3)*1.42f)*std::sin(float(i+3)*1.42f),1};
        a.rounded(PaintedCladding,p+V3{x,y,-.197f},{.306f,.395f,.052f},color);
    }
    lettering(a,White,"COLOR MIXING",p+V3{0,3.16f,-.212f},{1,0,0},{0,1,0},.036f,graphite);
}

void prepWall(Art& a,V3 p) {
    a.cube(PaintedCladding,p+V3{0,2.48f,-.276f},{7.11f,4.96f,.32f},ivory);
    a.cube(BlueBrick,p+V3{0,.49f,-.104f},{7.11f,.99f,.040f},blue);
    a.cube(PressedSteel,p+V3{-.46f,3.91f,-.082f},{5.84f,.47f,.14f},ivory);
    a.cube(NeutralDiffuser,p+V3{-.46f,3.64f,-.026f},{5.51f,.067f,.165f},coolWhite);
    finishSamples(a,p+V3{-.51f,0,.33f});
    for (const float x:{-3.49f,3.49f})
        a.beam(AnodizedTrim,p+V3{x,.019f,-.09f},p+V3{x,4.94f,-.09f},.097f,.093f,alloy);
    const V3 extraction=p+V3{2.72f,1.57f,.033f};
    a.rounded(PressedSteel,extraction,{.92f,3.13f,.26f},ivory);
    for (int i=0;i<11;++i)
        a.cube(Galvanized,extraction+V3{0,.392f+float(i)*.090f,.144f},{.70f,.035f,.043f},graphite);
    a.pipe(Galvanized,std::array{extraction+V3{0,1.5f,0},extraction+V3{0,2.16f,0},
        extraction+V3{-.14f,2.36f,0},extraction+V3{-2.55f,2.36f,0}},.14f,alloy);
}
} // namespace

void workshopStation(Art& a,WorkshopRoom room,V3 origin,bool collision) {
    switch (room) {
    case WorkshopRoom::Performance:
        rollingRoad(a,origin);
        if (collision) a.obstacle(origin+V3{0,.27f,0},{4.23f,.54f,5.25f});
        break;
    case WorkshopRoom::Body:
        alignmentBench(a,origin);
        if (collision) a.obstacle(origin+V3{0,.27f,0},{3.94f,.54f,5.20f});
        break;
    case WorkshopRoom::Paint:
        paintBooth(a,origin);
        if (collision) {
            a.obstacle(origin+V3{0,1.74f,-2.53f},{4.20f,3.48f,.19f});
            for (float side:{-1.f,1.f})
                a.obstacle(origin+V3{side*2.045f,1.74f,0},{.19f,3.48f,5.18f});
        }
        break;
    case WorkshopRoom::Repair:
        for (float x:{-1.41f,0.f,1.41f}) cabinet(a,origin+V3{x,0,-.78f},red);
        serviceModule(a,origin+V3{-.13f,0,.83f},red);
        if (collision) a.obstacle(origin+V3{0,1.29f,-.1f},{4.19f,2.58f,2.82f});
        break;
    case WorkshopRoom::Count:
        break;
    }
}

void workshopRoomFixtures(Art& a,WorkshopRoom room) {
    if (room==WorkshopRoom::Performance) {
        workshopStation(a,room,{7.40f,-.05f,-12.05f},false);
        for (float x:{4.7f,11.02f}) cabinet(a,{x,-.05f,-14.25f},red);
        return;
    }
    if (room==WorkshopRoom::Paint) {
        workshopStation(a,room,{8.65f,-.05f,-11.61f},false);
        workshopStation(a,room,{-7.68f,-.05f,-11.61f},false);
        prepWall(a,{13.4f,-.05f,-10.07f});
        paintGrates(a,{0,-.044f,0},8.15f);
        for (float x:{-4.60f,4.60f}) for (float z:{-4.1f,0.f,4.1f}) {
            const V3 p{x,4.89f,z};
            a.cube(PaintedCladding,p,{.42f,.095f,3.72f},ivory);
            a.cube(NeutralDiffuser,p-V3{0,.058f,0},{.305f,.025f,3.51f},coolWhite);
            a.art.lights.push_back(stripLight(p-V3{0,.082f,0},{0,-1,0},{0,0,1.67f},.10f,
                510.f,9.f,.69f,1.19f,gfx::lightColorTemperature(5160.f)));
        }
        return;
    }
    workshopStation(a,room,{7.25f,-.05f,-10.65f},false);
    if (room==WorkshopRoom::Body) {
        partsDisplay(a,{.20f,-.05f,-13.68f});
        partsDisplay(a,{13.4f,-.05f,-13.68f});
        for (float x:{-7.5f,-5.7f,12.7f}) cabinet(a,{x,-.05f,-11.0f},blue);
    } else {
        workshopStation(a,room,{.3f,-.05f,-11.78f},false);
        for (float x:{-7.1f,13.3f}) serviceModule(a,{x,-.05f,-10.2f},red);
    }
}

WorkshopLayout workshopLayout(const GarageSite& site) {
    // The branch name persists when roads or lots are rebuilt. Each site keeps
    // the same facade, upper-floor layout, and finish palette throughout the game.
    unsigned identity=2166136261u;
    for (const unsigned char letter:site.label()) identity=(identity^letter)*16777619u;
    struct Facade {
        Finish wall,cladding,roof;
        Color masonry,trim;
    };
    constexpr std::array facades{
        Facade{RedBrick,StandingSeamRoof,OxidizedZinc,{.74f,.60f,.51f,1},{.51f,.64f,.66f,1}},
        Facade{BoardConcrete,PressedSteel,GravelRoof,{.73f,.75f,.73f,1},{.61f,.72f,.80f,1}},
        Facade{CreamBrick,CorrugatedMetal,StandingSeamRoof,{.92f,.77f,.60f,1},{.49f,.62f,.55f,1}},
        Facade{BlueBrick,OxidizedZinc,StandingSeamRoof,{.58f,.72f,.78f,1},{.67f,.77f,.82f,1}},
        Facade{SootBrick,Galvanized,PressedSteel,{.66f,.64f,.59f,1},{.74f,.71f,.64f,1}},
        Facade{RibbedConcrete,PaintedCladding,OxidizedZinc,{.71f,.78f,.78f,1},{.57f,.65f,.73f,1}},
    };
    const unsigned role=unsigned(site.kind);
    constexpr std::array defaultFacades{1u,3u,0u};
    constexpr std::array accents{Color{.75f,.89f,.40f,1},Color{.43f,.81f,.91f,1},
        Color{.96f,.63f,.39f,1}};
    constexpr std::array heights{5.63f,6.12f,5.08f};
    const unsigned facade=site.branch.empty()?defaultFacades[role]:identity%unsigned(facades.size());
    const auto& finish=facades[facade];
    const auto ratio=[&](unsigned shift) { return float((identity>>shift)&255u)/255.f; };
    const unsigned floors=site.branch.empty()?2u:2u+((identity>>11u)&1u);
    return {finish.wall,finish.cladding,finish.roof,finish.masonry,finish.trim,accents[role],floors,facade,
        heights[role]+.48f*(ratio(4)-.5f),9.35f+4.10f*ratio(16),4.90f+2.55f*ratio(24),
        .56f+1.70f*ratio(7),3.7f*(ratio(13)-.5f),2.52f+.22f*ratio(21)};
}

void workshopOfficeFloors(Art& a,const WorkshopLayout& plan,WorkshopRoom use,V3 origin,float width,float depth,
                          bool interior,bool details) {
    const float h=plan.floorHeight;
    const float half=width*.5f;
    const float face=depth*.5f;
    const bool ribbon=plan.facade==1u || plan.facade==5u;
    const bool louvers=plan.facade==3u || plan.facade==4u;
    const unsigned rooms=width>12.2f?4u:3u;
    const float module=width/float(rooms);
    const float pier=ribbon?.20f:louvers?.30f:.53f;
    const Color plaster{.78f,.79f,.75f,1}, oak{.72f,.57f,.40f,1};
    const auto cube=[&](Finish finish,V3 center,V3 size,Color tint) {
        a.cube(finish,origin+center,size,tint);
    };
    constexpr std::array<std::array<std::string_view,4>,unsigned(WorkshopRoom::Count)> roomNames{{
        {"DYNO CONTROL","ENGINEERING","PARTS OFFICE","CALIBRATION"},
        {"ESTIMATES","PANEL DESIGN","BODY PARTS","METROLOGY"},
        {"COLOR CONTROL","MATERIALS","PAINT QA","ESTIMATES"},
        {"SERVICE OFFICE","DIAGNOSTICS","PARTS DESK","DISPATCH"},
    }};
    if (!details) {
        const Finish wall=interior?InteriorPlaster:plan.wall;
        const Color wallTint=interior?plaster:plan.masonry;
        const float total=h*float(plan.floors);
        const float rear=-face+.11f;
        cube(wall,{0,total*.5f,rear},{width,total,.22f},wallTint);
        for (const float side:{-1.f,1.f})
            cube(wall,{side*(half-.11f),total*.5f,0},{.22f,total,depth},wallTint);
        for (unsigned floor=0;floor<plan.floors;++floor) {
            const float y=float(floor)*h;
            cube(PressedSteel,{0,y+.045f,0},{width,.19f,depth},plan.trim);
            cube(InteriorTile,{0,y+.158f,0},{width-.30f,.032f,depth-.30f},plaster);
            cube(wall,{0,y+.429f,face-.11f},{width,.61f,.22f},wallTint);
            cube(plan.cladding,{0,y+h-.254f,face-.092f},{width,.52f,.235f},plan.trim);
            for (unsigned cell=0;cell<=rooms;++cell) {
                const float x=-half+float(cell)*module;
                cube(ribbon?AnodizedTrim:wall,{x,y+1.47f,face-.115f},{pier,1.56f,.25f},ribbon?plan.trim:wallTint);
                if (cell==0u || cell==rooms) continue;
                // Partition ends before the full-depth rear corridor.
                cube(InteriorPlaster,{x,y+h*.515f,.42f},{.129f,h-.27f,depth-.98f},plaster);
            }
            for (unsigned cell=0;cell<rooms;++cell) {
                const float center=-half+(float(cell)+.5f)*module, opening=module-pier;
                cube(DisplayGlass,{center,y+1.47f,face-.122f},{opening,1.55f,.027f},{.70f,.80f,.85f,.93f});
                cube(AnodizedTrim,{center,y+.716f,face+.007f},{opening+.075f,.066f,.094f},plan.trim);
                cube(AnodizedTrim,{center,y+2.26f,face+.007f},{opening+.075f,.067f,.094f},plan.trim);
                for (const float edge:{-1.f,1.f})
                    cube(AnodizedTrim,{center+edge*(opening*.5f-.023f),y+1.49f,face+.008f},
                         {.041f,1.54f,.094f},plan.trim);
                if (ribbon) cube(AnodizedTrim,{center,y+1.477f,face-.052f},{.042f,1.55f,.076f},plan.trim);
                if (louvers) {
                    for (const float slat:{-.29f,-.19f,.19f,.29f})
                        cube(plan.cladding,{center+opening*slat,y+1.51f,face+.14f},{.035f,1.52f,.19f},plan.trim);
                }
            }
        }
        cube(interior?Roof:plan.roof,{0,total+.083f,0},{width+.46f,.28f,depth+.44f},plan.trim);
        if (!interior) {
            a.obstacle(origin+V3{0,total*.5f,0},{width,total,depth});
            if (plan.facade==0u || plan.facade==2u) {
                const float ridge=total+.90f;
                const auto point=[&](float x,float z,float y) { return origin+V3{x,y,z}; };
                const float end=face+.20f,lip=total+.16f;
                a.bucket[plan.roof].quad(point(-half,-end,lip),point(-half,end,lip),point(0,end,ridge),
                    point(0,-end,ridge),plan.trim,{-1,1,0});
                a.bucket[plan.roof].quad(point(0,-end,ridge),point(0,end,ridge),point(half,end,lip),
                    point(half,-end,lip),plan.trim,{1,1,0});
                for (const float z:{-end,end})
                    a.bucket[wall].triangle(point(-half,z,lip),point(0,z,ridge),point(half,z,lip),wallTint,{0,0,z});
                a.beam(Steel,point(0,-end,ridge),point(0,end,ridge),.13f,.073f,plan.trim);
            } else {
                for (const float side:{-1.f,1.f}) {
                    cube(plan.cladding,{side*(half-.064f),total+.28f,0},{.18f,.33f,depth+.11f},plan.trim);
                    cube(plan.cladding,{0,total+.28f,side*(face-.064f)},{width+.11f,.33f,.18f},plan.trim);
                }
                cube(Galvanized,{width*.227f,total+.41f,-depth*.23f},{1.78f,.51f,1.28f},plan.trim);
                if (louvers) cube(OxidizedZinc,{-width*.24f,total+.25f,depth*.13f},{1.28f,.24f,depth*.55f},plan.trim);
            }
        }
        return;
    }

    for (unsigned floor=0;floor<plan.floors;++floor) {
        const float y=float(floor)*h;
        for (unsigned cell=0;cell<rooms;++cell) {
            const float x=-half+(float(cell)+.5f)*module;
            const float deskWidth=std::min(1.47f,module*.62f);
            const float z=face-.89f;
            cube(InteriorOak,{x,y+.92f,z},{deskWidth,.086f,.63f},oak);
            for (const float side:{-1.f,1.f})
                cube(PressedSteel,{x+side*(deskWidth*.5f-.095f),y+.54f,z},{.087f,.75f,.54f},plan.trim);
            cube(Charcoal,{x-.18f,y+1.176f,z+.104f},{.40f,.275f,.06f},graphite);
            cube(CoolWindow,{x-.18f,y+1.176f,z+.137f},{.347f,.207f,.012f},{.33f,.58f,.68f,1});
            cube(OfficeFiles,{x+.43f,y+1.027f,z-.074f},{.24f,.105f,.28f},plaster);
            cube(InteriorLinen,{x,y+.59f,z-.66f},{.47f,.094f,.44f},plan.accent);
            cube(InteriorLinen,{x,y+.82f,z-.86f},{.44f,.42f,.085f},plan.accent);
            cube(PressedSteel,{x,y+.35f,z-.66f},{.102f,.45f,.106f},plan.trim);
            const V3 lamp{x,y+h-.22f,face-depth*.32f};
            cube(NeutralDiffuser,lamp,{module*.62f,.058f,.17f},plaster);
            if (interior) {
                const auto title=roomNames[unsigned(use)][(cell+floor)%rooms];
                lettering(a,White,title,origin+V3{x,y+h-.232f,face+.046f},{1,0,0},{0,1,0},
                    std::min(.033f,module/(float(title.size())*6.8f)),plaster);
            }
        }
    }
}

void workshopOfficeStairs(Art& a,const WorkshopLayout& plan,V3 base,bool collision) {
    constexpr unsigned steps=22u;
    constexpr float stepRun=.231f, width=1.09f;
    const float rise=base.y/float(steps);
    const float run=stepRun*float(steps);
    for (unsigned i=0;i<steps;++i) {
        const float y=rise*float(i+1u);
        a.cube(CastIron,{base.x,y-.052f,base.z+run-(float(i)+.5f)*stepRun},
               {width,.104f,stepRun+.027f},plan.trim);
    }
    for (const float side:{-1.f,1.f}) {
        const float x=base.x+width*.48f*side;
        const V3 floor{x,.41f,base.z+run},landing{x,base.y+.41f,base.z};
        a.beam(PressedSteel,floor-V3{0,.32f,0},landing-V3{0,.32f,0},.123f,.113f,plan.trim);
        a.beam(Steel,floor+V3{0,.55f,0},landing+V3{0,.55f,0},.045f,.058f,plan.accent);
        for (const float f:{0.f,.25f,.50f,.75f,1.f}) {
            const auto upper=rf::mix(floor,landing,f)+V3{0,.55f,0};
            a.beam(Steel,upper-V3{0,.86f,0},upper,.041f,.043f,plan.trim);
        }
    }
    if (collision) a.obstacle({base.x,base.y*.48f,base.z+run*.48f},{width,base.y*.95f,run});
}
} // namespace relay::scenery
