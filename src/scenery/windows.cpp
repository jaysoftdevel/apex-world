#include "windows.hpp"
#include "props.hpp"

namespace relay::scenery {

unsigned windowLayoutIndex(BuildingKind kind,unsigned seed) {
    const bool residential=kind==BuildingKind::House || kind==BuildingKind::Rowhouse || kind==BuildingKind::Apartments;
    if (residential && random01(seed+13021u)<.67f)
        return originalWindowLayoutCount+unsigned(random01(seed+60259u)*residentialWindowLayoutCount);
    struct Range { unsigned first,count; };
    constexpr std::array ranges{Range{0,8},Range{0,9},Range{1,9},Range{3,8},Range{8,4},Range{12,8},Range{12,8}};
    const auto [first,count]=ranges[unsigned(kind)];
    return first+unsigned(random01(seed+60259u)*float(count))%count;
}

void windowDividers(const WindowBay& bay,float depth,const auto& panel) {
    constexpr auto entrance=windowLayout(.022f,mullion(.5f),transom(.72f));
    const auto& pattern=bay.layout<streetWindowLayouts.size()?streetWindowLayouts[bay.layout]:entrance;
    const auto across=[&](float t) { return bay.width*(t-.5f); };
    const auto y=[&](float t) { return bay.height*t; };
    const float half=std::clamp(std::min(bay.width,bay.height)*pattern.gauge*.5f,.016f,.038f);
    for (const auto& divider:pattern.lines()) {
        if (divider.vertical) {
            const float x=across(divider.position);
            panel(x-half,x+half,y(divider.begin),y(divider.end),depth);
        } else {
            const float center=y(divider.position);
            panel(across(divider.begin),across(divider.end),center-half,center+half,depth-.004f);
        }
    }
}

Finish windowStyle(BuildingKind kind,unsigned seed) {
    constexpr std::array homes{LoungeRoom,ReadingRoom,KitchenRoom,ConservatoryRoom,MusicRoom,LaundryRoom,StairRoom};
    constexpr std::array offices{StudioRoom,ConferenceRoom,ReadingRoom,ServerRoom,StudioRoom,StairRoom};
    constexpr std::array shops{WorkRoom,WorkRoom,CafeRoom,ConservatoryRoom,MusicRoom};
    const auto pick=[&](const auto& styles) { return styles[std::min(styles.size()-1u,
        std::size_t(random01(seed+95891u)*float(styles.size())))]; };
    const auto family=kind==BuildingKind::Office || kind==BuildingKind::Tower?pick(offices):
        kind==BuildingKind::Workshop || kind==BuildingKind::Shop?pick(shops):pick(homes);
    const auto variant=std::min(2u,unsigned(random01(seed+384727u)*3.f));
    return roomBackdrop(roomStyleIndex(family)+roomFamilyCount*variant);
}

bool windowOccupied(BuildingKind kind,unsigned seed) {
    const bool office=kind==BuildingKind::Office || kind==BuildingKind::Tower;
    const float probability=office?.42f:kind==BuildingKind::Workshop?.29f:kind==BuildingKind::Shop?.51f:.61f;
    return random01(seed+296483u)<probability;
}

void windowBackdrop(Art& a,const WindowBay& bay,BuildingKind kind,unsigned seed,float depth) {
    const auto finish=windowStyle(kind,seed);
    a.art.roomBackdropStyles|=uint64_t{1}<<roomStyleIndex(finish);
    const auto backdrop=windowOccupied(kind,seed)?finish:darkRoomFinish(finish);
    const float half=bay.width*.5f;
    const bool work=kind==BuildingKind::Office || kind==BuildingKind::Tower;
    const auto tone=work?Color{.79f,.91f,1.f,1}:Color{1.f,.90f,.77f,1};
    const auto light=colored(tone,rf::mix(.56f,1.05f,random01(seed+71u)));
    const float falloff=backdrop==finish?.68f:.46f;
    const auto foot=colored(light,falloff);
    a.bucket[backdrop].smoothQuad(
        {bay.at(-half,0,depth),bay.outward,foot,0,0},{bay.at(half,0,depth),bay.outward,foot,1,0},
        {bay.at(half,bay.height,depth),bay.outward,light,1,1},
        {bay.at(-half,bay.height,depth),bay.outward,light,0,1});
}

void upperWindow(Art& a,const WindowBay& bay,BuildingKind kind,Color stone,unsigned seed,bool balcony,bool furnished) {
    const bool office=kind==BuildingKind::Office || kind==BuildingKind::Tower;
    const bool flush=office || bay.modern;
    const float x=bay.width*.5f,y=bay.height;
    const float reveal=flush?.138f:.233f;
    const float roomDepth=reveal+(furnished?1.02f:rf::mix(.32f,.62f,random01(seed+211u)));
    const auto at=[&](float u,float v,float d){return bay.at(u,v,d);};
    const auto face=[&](Finish slot,float l,float r,float b,float t,float d,Color tint){
        a.bucket[slot].quad(at(l,b,d),at(r,b,d),at(r,t,d),at(l,t,d),tint,bay.outward);
    };
    const auto surround=flush?AnodizedTrim:FoundryStone;
    const Color frame=flush?tint(stone,{.66f,.78f,.81f,1}):colored(stone,1.03f);
    const Color shadow{.38f,.43f,.48f,1};
    const float jamb=flush?.041f:.070f;
    // Close the recess continuously from the wall to the interior. This
    // removes the oblique gap around unfurnished upper windows and avoids
    // a second set of room walls in furnished bays. Bake the recess falloff
    // into the existing endpoints, including where SSAO is disabled.
    const auto lining=[&](float u,float v,float depth,V3 normal,Color coat) {
        const float fade=depth==roomDepth?.47f:1.f;
        const float top=rf::mix(1.f,.72f,v/y);
        return gfx::Vertex{at(u,v,depth),normal,colored(coat,fade*top),u+v,depth};
    };
    auto& shell=a.bucket[surround];
    for (float side:{-1.f,1.f}) {
        const float u=side*x;
        const V3 n=bay.right*(-side);
        shell.smoothQuad(lining(u,0,0,n,frame),lining(u,0,roomDepth,n,frame),
            lining(u,y,roomDepth,n,frame),lining(u,y,0,n,frame));
        face(surround,u-jamb,u+jamb,-.010f,y+.024f,flush?-.021f:-.050f,frame);
    }
    const float out=flush?.056f:.146f;
    constexpr V3 down{0,-1,0},up{0,1,0};
    shell.smoothQuad(lining(-x,y,0,down,frame),lining(x,y,0,down,frame),
        lining(x,y,roomDepth,down,frame),lining(-x,y,roomDepth,down,frame));
    shell.smoothQuad(lining(-x-jamb,-.017f,-out,up,frame),lining(x+jamb,-.017f,-out,up,frame),
        lining(x,0,roomDepth,up,frame),lining(-x,0,roomDepth,up,frame));
    face(surround,-x-jamb,x+jamb,-.115f,-.016f,-out,frame);
    face(surround,-x-jamb,x+jamb,y-.012f,y+(flush?.054f:.097f),-out*.56f,frame);
    const float occupied=random01(seed+19357u);
    const auto interior=occupied<.48f?InteriorPlaster:office?InteriorCool:InteriorWarm;
    if (occupied>.30f || furnished) windowBackdrop(a,bay,kind,seed,roomDepth);
    else face(interior,-x,x,0,y,roomDepth,colored(shadow,.87f+occupied*.63f));
    if (!furnished && occupied>.78f)
        face(InteriorBlind,-x*.95f,x*.95f,y*rf::mix(.26f,.84f,random01(seed+5197u)),y,
            reveal+.063f,{.65f,.64f,.58f,1});
    constexpr std::array<Color,3> coatings{{{.81f,.87f,.93f,1},{.81f,.89f,.86f,1},{.92f,.86f,.80f,1}}};
    // Recesses mask part of the reflected sky under the lintel. Retain the
    // original glass coverage and depth order for transparent sorting.
    const auto pane=colored(coatings[seed/163u%coatings.size()],rf::mix(.69f,1.f,random01(seed+877u)));
    const auto shaded=colored(pane,flush?.77f:.61f);
    a.bucket[flush?CurtainGlass:ArchitecturalGlass].smoothQuad(
        {at(-x,0,reveal),bay.outward,pane,0,0},{at(x,0,reveal),bay.outward,pane,1,0},
        {at(x,y,reveal),bay.outward,shaded,1,1},{at(-x,y,reveal),bay.outward,shaded,0,1});
    const auto bars=flush?AnodizedTrim:TowerBand;
    windowDividers(bay,reveal-.025f,[&](float left,float right,float low,float high,float depth) {
        face(bars,left,right,low,high,depth,frame);
    });
    const bool deepSash=seed%4u==1u || balcony;
    if (deepSash) {
        for (float side:{-1.f,1.f}) {
            const float u=side*(x-.036f);
            face(bars,u-.034f,u+.034f,.013f,y-.014f,reveal-.040f,frame);
        }
        face(bars,-x,x,.010f,.059f,reveal-.042f,frame);
        face(bars,-x,x,y-.070f,y-.012f,reveal-.042f,frame);
        if (!flush)
            face(surround,-x-jamb,x+jamb,-.035f,-.014f,-out-.034f,colored(frame,.78f));
    }
    const float yaw=std::atan2(bay.outward.x,bay.outward.z);
    if (balcony) {
        const float rail=x+.185f;
        a.cube(FoundryStone,at(0,-.153f,-.284f),{rail*2.13f,.139f,.57f},stone,yaw);
        a.cube(WeatheredMetal,at(0,.657f,-.532f),{rail*2.f,.047f,.044f},shadow,yaw);
        a.cube(WeatheredMetal,at(0,.013f,-.532f),{rail*2.f,.039f,.036f},shadow,yaw);
        for (float side:{-1.f,1.f}) {
            a.beam(Steel,at(side*rail,.657f,-.525f),at(side*rail,.657f,-.056f),.037f,.038f,shadow);
            a.beam(FoundryStone,at(side*x*.70f,-.42f,-.045f),at(side*x*.70f,-.195f,-.411f),
                .118f,.112f,colored(stone,.89f));
        }
        for (int i=-3;i<=3;++i) {
            const float u=float(i)*rail/3.f;
            const V3 p=at(u,.332f,-.538f);
            a.bucket[WeatheredMetal].quad(p-bay.right*.018f+V3{0,-.326f,0},p+bay.right*.018f+V3{0,-.326f,0},
                p+bay.right*.018f+V3{0,.326f,0},p-bay.right*.018f+V3{0,.326f,0},shadow,bay.outward);
        }
    } else if (!flush && (kind==BuildingKind::Rowhouse || kind==BuildingKind::Shop) && seed%5u==0) {
        const float sign=seed%2u?1.f:-1.f;
        const auto painted=seed%3u==0?Color{.31f,.42f,.37f,1}:Color{.50f,.42f,.37f,1};
        const float u=sign*(x+.099f);
        face(Timber,u-.093f,u+.093f,.064f,y-.039f,-.074f,painted);
        for (unsigned i=0;i<7;++i) {
            const float level=y*(.12f+float(i)*.104f);
            face(Timber,u-.085f,u+.085f,level,level+.022f,-.090f,colored(painted,.67f));
        }
    }
}

void windowRoom(Art& a,const WindowBay& bay,BuildingKind use,unsigned seed,bool detail,bool furnished) {
    const float x=bay.width*.5f,y=bay.height;
    const bool office=use==BuildingKind::Office || use==BuildingKind::Tower;
    const bool workshop=use==BuildingKind::Workshop;
    const bool flush=office || bay.modern;
    const float back=office?1.34f:1.09f;
    const Color linen{.89f,.83f,.71f,1},shade{.65f,.70f,.72f,1},oak{.79f,.67f,.49f,1};
    const bool occupied=windowOccupied(use,seed);
    const auto roomFixture=[=](Finish slot) {
        return !occupied && (slot==InteriorWarm || slot==InteriorCool)?InteriorPlaster:slot;
    };
    const auto at=[&](float u,float v,float depth) { return bay.at(u,v,depth); };
    const auto rect=[&](Finish slot,float l,float r,float b,float t,float d,Color tint) {
        a.bucket[roomFixture(slot)].quad(at(l,b,d),at(r,b,d),at(r,t,d),at(l,t,d),tint,bay.outward);
    };
    const float light=random01(seed+1657u);
    const bool home=!office && !workshop;
    const auto room=light<.43f?(home && seed%3u==1u?InteriorWallpaper:InteriorPlaster):
        office?InteriorAcoustic:workshop?InteriorStock:InteriorWarm;
    if (!detail) {
        const Color wall=colored(room==InteriorPlaster?shade:linen,.62f+.19f*light);
        if (light>.27f || furnished) windowBackdrop(a,bay,use,seed,back);
        else rect(room,-x,x,0.f,y,back,wall);
        for (float side:{-1.f,1.f}) {
            const float s=side*x;
            const auto wallFinish=home?(seed%3u==1u?InteriorWallpaper:InteriorTile):InteriorPlaster;
            a.bucket[wallFinish].quad(at(s,0,0),at(s,0,back),at(s,y,back),at(s,y,0),
                                         colored(linen,.52f),bay.right*(-side));
        }
        a.bucket[office?InteriorPlaster:InteriorOak].quad(at(-x,0,0),at(x,0,0),
            at(x,0,back),at(-x,0,back),colored(oak,.69f),{0,1,0});
        a.bucket[InteriorPlaster].quad(at(-x,y,0),at(x,y,0),at(x,y,back),at(-x,y,back),colored(linen,.56f),{0,-1,0});

        // Glazing and the primary frame are part of the building shell. Furnishings stream separately.
        const float rebate=flush?.127f:.185f;
        const Color frame=flush?Color{.58f,.68f,.73f,1}:Color{.73f,.69f,.59f,1};
        const Color glazing=flush?std::array<Color,3>{{{.84f,.90f,.95f,1},{.84f,.91f,.88f,1},{.93f,.87f,.81f,1}}}[seed/719u%3u]:
            Color{.89f,.94f,.94f,1};
        const auto pane=flush?(office && seed%11u==0u?SpandrelGlass:CurtainGlass):
            seed%13u==0u?SatinGlass:ArchitecturalGlass;
        rect(pane,-x,x,0.f,y,rebate,glazing);
        if (office && x>.72f && y>1.45f && seed%4u==1u) {
            // Fixed sunshade with a separate dark reveal behind the folded lip.
            const float depth=.226f+random01(seed+3127u)*.127f;
            a.bucket[FlutedZinc].quad(at(-x,y-.08f,.0f),at(x,y-.08f,.0f),
                at(x,y-.12f,-depth),at(-x,y-.12f,-depth),shade,{0,1,0});
            rect(AnodizedTrim,-x,x,y-.19f,y-.12f,-depth,frame);
            rect(Charcoal,-x,x,y-.22f,y-.19f,-depth+.034f,shade);
        }
        for (float u:{-x,x})
            rect(flush?AnodizedTrim:TowerBand,u-.052f,u+.052f,-.019f,y+.020f,rebate-.055f,frame);
        windowDividers(bay,rebate-.056f,[&](float left,float right,float low,float high,float depth) {
            rect(flush?AnodizedTrim:TowerBand,left,right,low,high,depth,frame);
        });
        rect(TowerBand,-x-.049f,x+.049f,-.033f,.055f,rebate-.055f,frame);
        rect(TowerBand,-x-.049f,x+.049f,y-.051f,y+.029f,rebate-.055f,frame);
        if (!flush) {
            const float edge=x+.104f;
            const auto sill=colored(linen,.78f);
            rect(FoundryStone,-edge,edge,-.124f,-.015f,-.15f,sill);
            a.bucket[FoundryStone].quad(at(-edge,-.015f,-.15f),at(edge,-.015f,-.15f),
                at(edge,-.015f,0),at(-edge,-.015f,0),sill,{0,1,0});
        }
        return;
    }
    const float yaw=std::atan2(bay.outward.x,bay.outward.z);
    const auto box=[&](Finish slot,float u,float v,float depth,V3 size,Color color) {
        a.cube(roomFixture(slot),at(u,v,depth),size,color,yaw);
    };
    if (!furnished) {
        if (light>.56f) {
            const float blind=y*rf::mix(.22f,.58f,light);
            rect(InteriorBlind,-x*.94f,x*.94f,y-blind,y-.031f,.267f,colored(linen,.79f));
            rect(InteriorPlaster,-x*.93f,x*.93f,y-blind,y-blind+.022f,.258f,colored(linen,.56f));
        }
        return;
    }

    // Furniture sits behind the glass at multiple depths so it shifts naturally as the car passes.
    const auto furniture=InteriorPlaster;
    const Color warmWood{.92f,.67f,.35f,1},paper{.90f,.86f,.73f,1},screen{.35f,.49f,.59f,1};
    const float side=seed%2u?1.f:-1.f;
    const auto style=roomFamily(windowStyle(use,seed));
    if (style==ConferenceRoom) {
        const float table=y*.26f;
        box(InteriorOak,0,table,.72f,{bay.width*.86f,.055f,.46f},warmWood);
        for (float end:{-.56f,.56f}) {
            box(InteriorAcoustic,x*end,table-.082f,.42f,{bay.width*.19f,.32f,.11f},screen);
            box(OfficeFiles,x*end,table+.035f,.64f,{bay.width*.15f,.018f,.16f},paper);
        }
        rect(InteriorCool,-x*.60f,x*.56f,y*.48f,y*.78f,.94f,{.59f,.76f,.91f,1});
    } else if (style==ServerRoom) {
        constexpr Color indicator{.25f,.81f,.66f,1};
        for (int i=-1;i<=1;++i) {
            const float u=float(i)*x*.56f;
            box(Charcoal,u,y*.39f,.66f,{bay.width*.23f,y*.78f,.28f},screen);
            for (float level:{.14f,.30f,.46f,.62f,.72f})
                box(InteriorCool,u+x*.095f,y*level,.513f,{.022f,.027f,.009f},indicator);
        }
    } else if (style==ConservatoryRoom) {
        for (int i=-1;i<=1;++i) {
            const float u=float(i)*x*.57f,level=y*(i==0?.33f:.16f);
            box(TerracottaRoof,u,level,.50f,{bay.width*.19f,.16f,.18f},{.88f,.76f,.62f,1});
            for (float angle:{-.74f,0.f,.67f}) {
                const auto center=at(u+.1f*angle,level+.20f,.52f);
                a.bucket[HedgeLeaves].add(a.crown,rf::compose(center,{}, {.15f,.23f+std::abs(angle)*.06f,.15f}),
                    colored(Color{.72f,.91f,.64f,1},angle>.3f?.76f:1.f));
            }
        }
    } else if (style==MusicRoom) {
        box(InteriorOak,0,y*.24f,.63f,{bay.width*.82f,.052f,.34f},warmWood);
        for (const float end:{-.66f,.66f}) {
            box(Charcoal,end*x,y*.39f,.63f,{bay.width*.21f,y*.29f,.19f},{.56f,.49f,.65f,1});
            rect(InteriorAcoustic,end*x-.051f,end*x+.051f,y*.32f,y*.46f,.522f,screen);
        }
        box(Charcoal,0,y*.29f,.52f,{bay.width*.32f,.061f,.23f},shade);
        box(OfficeFiles,0,y*.36f,.56f,{bay.width*.31f,.084f,.033f},{.72f,.55f,.81f,1});
    } else if (style==LaundryRoom || style==KitchenRoom) {
        for (float end:{-.43f,.43f}) {
            box(InteriorTile,end*x,y*.18f,.59f,{bay.width*.39f,y*.36f,.32f},linen);
            box(InteriorOak,end*x,y*.37f,.59f,{bay.width*.40f,.044f,.37f},oak);
            const auto glass=style==LaundryRoom?V3{.19f,.19f,.016f}:V3{.23f,.074f,.016f};
            box(Charcoal,end*x,y*.21f,.421f,glass,shade);
        }
        box(InteriorCool,0,y*.73f,.78f,{bay.width*.83f,.033f,.072f},{.71f,.81f,.85f,1});
    } else if (style==CafeRoom) {
        box(InteriorOak,0,y*.29f,.57f,{bay.width*.84f,.070f,.41f},warmWood);
        for (float end:{-.52f,.52f}) {
            box(InteriorWarm,end*x,y*.40f,.54f,{.14f,.17f,.11f},linen);
            box(Charcoal,end*x,y*.40f+.102f,.54f,{.155f,.032f,.13f},paper);
        }
        rect(InteriorWarm,-x*.34f,x*.33f,y*.63f,y*.76f,.89f,linen);
    } else if (office) {
        const float u=side*x*.29f,table=y*.21f;
        box(InteriorOak,u,table,.76f,{bay.width*.70f,.071f,.49f},warmWood);
        box(furniture,u+x*.16f,table*.44f,.84f,{.18f,table*.89f,.35f},shade);
        box(Charcoal,u,table+.228f,.80f,{std::min(.54f,bay.width*.35f),.31f,.069f},{.61f,.66f,.69f,1});
        box(InteriorCool,u,table+.228f,.759f,{std::min(.46f,bay.width*.29f),.239f,.014f},screen);
        box(Charcoal,u,table+.075f,.801f,{.057f,.13f,.12f},shade);
        box(furniture,-u,table*.72f,.48f,{.34f,.32f,.20f},{.23f,.31f,.36f,1});
        box(furniture,-u,table+.19f,.50f,{.34f,.35f,.079f},{.32f,.43f,.50f,1});
        box(OfficeFiles,u-side*.23f,table+.056f,.645f,{.22f,.040f,.143f},paper);
        if (seed%3u==2u) {
            for (int binder=-1;binder<=1;++binder)
                box(OfficeFiles,-u+float(binder)*.081f,table+.119f,.886f,
                    {.066f,.23f,.14f},binder%2?Color{.31f,.51f,.63f,1}:shade);
        }
        box(InteriorCool,0,y*.93f,back*.59f,{bay.width*.57f,.032f,.13f},paper);
    } else if (workshop || seed%3u==0u) {
        for (int row=0;row<2;++row) {
            const float level=y*(.21f+.30f*float(row));
            box(furniture,0,level,.81f,{bay.width*.88f,.068f,.36f},warmWood);
            for (int item=-1;item<=1;++item) {
                const auto key=seed+unsigned(row*13+item+2)*257u;
                const float h=rf::mix(.12f,.31f,random01(key));
                const auto color=std::array<Color,4>{{warmWood,paper,{.42f,.61f,.53f,1},{.76f,.36f,.28f,1}}}[key%4u];
                box(RetailPrint,float(item)*x*.55f,level+.034f+h*.5f,.79f+random01(key+15u)*.08f,
                    {bay.width*.16f,h,.22f},color);
            }
        }
    } else {
        const float xCurtain=x*side*.78f;
        const float drop=y*rf::mix(.47f,.96f,light);
        rect(InteriorLinen,xCurtain-x*.20f,xCurtain+x*.20f,y-drop,y-.04f,.22f,
             colored(linen,light>.48f?.84f:.55f));
        box(furniture,-x*.19f,y*.16f,.81f,{bay.width*.63f,.059f,.39f},warmWood);
        const float lampX=-x*.47f*side,lampY=y*.43f;
        box(furniture,lampX,lampY-.13f,.65f,{.048f,.32f,.054f},oak);
        box(room,lampX,lampY+.04f,.65f,{.225f,.16f,.22f},linen);
        box(furniture,x*.37f,y*.24f,.49f,{.25f,.19f,.19f},{.55f,.41f,.32f,1});
        for (float leaf:{-.081f,0.f,.089f})
            a.bucket[HedgeLeaves].add(a.crown,rf::compose(at(x*.37f+leaf,y*.24f+.191f,.46f+leaf*.31f),{},
                {.128f,.20f+std::abs(leaf)*.65f,.11f}),{.83f,.94f,.69f,1});
        if (light>.45f) {
            box(furniture,x*.29f,y*.70f,.962f,{x*.72f,y*.25f,.056f},oak);
            rect(room,x*.02f,x*.56f,y*.61f,y*.79f,.923f,{.64f,.64f,.47f,1});
        }
    }
    if (light>.72f) {
        const float shadeHeight=y*(.22f+.32f*random01(seed+811u));
        rect(InteriorBlind,-x*.96f,x*.96f,y-shadeHeight,y-.035f,.18f,colored(linen,.81f));
        for (float t:{.32f,.61f,.88f}) {
            const float level=y-shadeHeight*t;
            rect(InteriorPlaster,-x*.94f,x*.94f,level-.015f,level,.176f,colored(linen,.53f));
        }
    }
}

} // namespace relay::scenery
