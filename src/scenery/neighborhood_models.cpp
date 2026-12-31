#include "neighborhood_models.hpp"

namespace relay::scenery {

void ridgeFrontage(Art& a,const Parcel& house,const BuildingDesign& design,unsigned seed) {
    constexpr float base=BuildingDesign::base;
    constexpr Color bronze{.44f,.38f,.34f,1},timber{.83f,.65f,.46f,1},glass{.52f,.73f,.78f,1};
    const auto stone=colored(buildingFacadeAppearance(design,seed).color,1.08f);
    const float sign=seed%2u?-1.f:1.f;
    const float width=house.width,door=width*.18f*sign,z=house.depth*.5f;
    const float eave=base+design.floorHeight;
    // Keep the entry aligned to the actual path, even on a mirrored lot.
    a.cube(AnodizedTrim,{door,base+1.23f,z+.061f},{1.82f,2.46f,.13f},bronze);
    a.cube(Timber,{door+sign*.24f,base+1.19f,z+.147f},{1.17f,2.38f,.07f},timber);
    a.cube(SatinGlass,{door-sign*.61f,base+1.21f,z+.138f},{.34f,2.29f,.04f},glass);
    a.cube(AnodizedTrim,{door-sign*.22f,base+1.15f,z+.205f},{.043f,.79f,.06f});
    a.cube(WarmDiffuser,{door+sign*1.03f,base+1.85f,z+.06f},{.072f,.32f,.11f});
    // A projecting upper terrace doubles as the porch canopy. Split the
    // exposed foundation with a lighter stone sill and vertical cedar fins.
    const bool villa=width>=12.f && design.floors==2;
    const bool balcony=design.floors>1 && (villa || seed/13u%4u!=0u);
    const float span=balcony?width*.78f:width*.61f;
    const float overhang=villa?1.93f:balcony?1.32f:.95f;
    const float mid=sign*(width-span)*.31f;
    a.cube(HonedConcrete,{0,base-.102f,z+.012f},{width+.08f,.18f,.18f},stone);
    a.cube(HonedConcrete,{mid,eave-.08f,z+overhang*.49f},{span,.22f,overhang},stone);
    a.cube(AnodizedTrim,{mid,eave-.218f,z+overhang*.47f},{span-.13f,.069f,overhang*.94f},bronze);
    const float screen=mid-sign*(span*.5f-.25f);
    const auto screenFinish=seed/73u%2u?Timber:AnodizedTrim;
    for (int i=0;i<4;++i)
        a.cube(screenFinish,{screen+sign*.17f*i,base+design.floorHeight*.46f,z+.226f},
            {.081f,design.floorHeight-.19f,.43f},timber);
    if (!balcony) return;
    if (villa) {
        const float ceiling=eave+design.floorHeight;
        a.cube(HonedConcrete,{mid,ceiling-.08f,z+.91f},{span+.42f,.25f,2.13f},stone);
        a.cube(Timber,{mid,ceiling-.221f,z+.93f},{span+.13f,.069f,1.96f},timber);
        a.cube(WarmDiffuser,{mid,ceiling-.265f,z+1.79f},{span*.91f,.025f,.058f},{.88f,.73f,.52f,1});
        for (int i=0;i<5;++i) {
            const float bay=(span-.29f)/5.f;
            const float x=mid+float(i-2)*bay;
            a.cube(AnodizedTrim,{x,eave+1.48f,z+.17f},{bay,2.77f,.21f},bronze);
            a.cube(SatinGlass,{x,eave+1.49f,z+.293f},{bay-.076f,2.63f,.047f},glass);
        }
        // Cedar louvres shade the exposed return, leaving the view open.
        for (int i=0;i<8;++i)
            a.cube(Timber,{mid-sign*(span*.5f-.072f),eave+1.55f,z+.27f+.193f*i},
                {.14f,3.01f,.097f},timber);
        a.cube(HonedConcrete,{mid+sign*span*.26f,eave+.18f,z+.78f},{1.97f,.38f,.64f},stone);
    }
    const auto railZ=z+overhang-.121f;
    a.cube(SatinGlass,{mid,eave+.49f,railZ},{span-.31f,.90f,.037f},glass);
    a.cube(AnodizedTrim,{mid,eave+.99f,railZ},{span-.18f,.068f,.085f},bronze);
    for (float end:{-1.f,1.f}) {
        const float x=mid+end*(span*.5f-.12f);
        a.cube(AnodizedTrim,{x,eave+.49f,railZ},{.084f,1.f,.084f},bronze);
        a.cube(SatinGlass,{x,eave+.49f,z+overhang*.45f},{.041f,.90f,overhang-.13f},glass);
    }
}

void buildRearWing(Art& a,float w,float d,const BuildingDesign& design,unsigned seed,bool detailed) {
    const float h=BuildingDesign::base+design.floorHeight*rf::mix(.71f,.91f,random01(seed+4723u));
    const bool workshop=design.kind==BuildingKind::Workshop;
    const auto siding=workshop?CorrugatedMetal:detailed?
        std::array{Siding,BattenCladding,PaintedCladding}[seed/197u%3u]:PaintedCladding;
    const auto coat=detailed?buildingFacadeAppearance(design,seed).color:design.color;
    a.cube(siding,{0,(h-design.foundation)*.5f,0},{w,h+design.foundation,d},colored(coat,.88f));
    a.obstacle({0,(h-design.foundation)*.5f,0},{w,h+design.foundation,d});
    const RoofPlan roof{workshop?RoofForm::Gable:RoofForm::Shed,false,w*.23f,
        (random01(seed+4311u)-.5f)*.51f};
    buildSlopedRoof(a,w,d,h,siding,coat,seed,roof,detailed);
    for (float side:{-1.f,1.f}) {
        const float y=h*.53f,z=(random01(seed+unsigned(side>0.f)*12401u)-.5f)*d*.25f;
        const V3 opening{side*(w*.5f+.022f),y,z};
        if (detailed) {
            const auto frame=workshop?Galvanized:AnodizedTrim;
            a.cube(frame,opening,{.052f,h*.43f,d*.62f},{.70f,.76f,.72f,1});
            a.cube(Glass,opening+V3{side*.032f,0,0},{.013f,h*.34f,d*.54f},{.59f,.79f,.84f,1});
        } else {
            const V3 up{0,h*.17f,0},across{0,0,d*.27f};
            a.bucket[Glass].quad(opening-across-up,opening+across-up,opening+across+up,opening-across+up,
                {.62f,.80f,.86f,1},{side,0,0});
        }
    }
}

// The solid details below live in shared, indexed prototype meshes. Only
// suite colours and the atlas coordinates are expanded into the street tile.
// Keep the lower shell solid behind every reveal for conservative occlusion.
void infillElevation(MeshBuilder& windows,MeshBuilder& stone,MeshBuilder& metal,
                     const Mesh& unit,const BuildingDesign& design,const InfillEnvelope& form) {
    using Shape=InfillEnvelope;
    constexpr Color shadow{.18f,.22f,.24f,1},rail{.31f,.42f,.47f,1},rim{.83f,.89f,.91f,1};
    constexpr Color pale{1.18f,1.10f,.94f,1},clay{1.14f,.63f,.39f,1},brass{1.21f,.91f,.58f,1};
    const bool loggia=form.style==Shape::Loggia,screen=form.style==Shape::BriseSoleil;
    const bool ribbon=form.style==Shape::Ribbon;
    const auto trim=design.family==FacadeFamily::Glass?brass:rim;
    const auto tier=[&](V3 origin,float width,float depth,int floor,int levels) {
        const float foot=BuildingDesign::base+float(floor)*infillFloor;
        const float height=float(levels)*infillFloor;
        const float head=foot+height;
        const bool recessed=floor>0;
        const float apron=form.apron(recessed);
        const auto slab=[&](MeshBuilder& out,float y,float h,float extra,Color tone) {
            out.box(unit,origin+V3{0,y,0},{width+2.f*extra,h,depth+2.f*extra},tone);
        };
        // Offset fascia, shadow reveal, coping. Projecting courses extend
        // around the corner as one element rather than intersecting strips.
        slab(stone,head+.082f,.30f,apron+.075f,screen?clay:pale);
        slab(metal,head-.146f,.158f,apron+.008f,shadow);
        slab(metal,head+.25f,.065f,apron+.11f,rim);
        for (int level=1;level<levels;++level) {
            const float y=foot+infillFloor*float(level);
            if (ribbon || loggia || level==1) {
                slab(stone,y-.018f,ribbon?.37f:.225f,apron,pale);
                slab(metal,y-(ribbon?.24f:.17f),.104f,apron-.035f,shadow);
            } else if (screen || level%2==0) {
                slab(metal,y,.16f,apron*.82f,screen?rail:trim);
            }
        }
        for (unsigned side=0;side<4u;++side) {
            const float sign=side%2u==0u?1.f:-1.f;
            const bool front=side<2u;
            const V3 normal=front?V3{0,0,sign}:V3{sign,0,0};
            const auto across=rf::cross(V3{0,1,0},normal);
            const float span=front?width:depth;
            const auto face=origin+normal*((front?depth:width)*.5f);
            const auto at=[&](float x,float y,float z) { return face+across*x+V3{0,y,0}+normal*z; };
            const auto block=[&](MeshBuilder& out,float x,float y,float z,float w,float h,float d,Color tone) {
                out.box(unit,at(x,y,z),front?V3{w,h,d}:V3{d,h,w},tone);
            };
            // Align piers to the actual atlas boundaries. A fascia's
            // contact shadow is baked into the top of each window bay so
            // it remains visible beyond the last directional shadow cascade.
            const int bays=recessed?3:screen?6:4;
            const float step=span/float(bays);
            const int suiteWidth=screen?2:loggia?1:2;
            for (int level=0;level<levels;++level) {
                if (side==0u && !recessed && level==0 && design.kind==BuildingKind::Office) continue;
                const float y=foot+float(level)*infillFloor;
                const auto sill=colored(Color{},recessed?.85f:rf::mix(.63f,1.f,float(level)/float(levels)));
                const auto lintel=colored(sill,loggia?.48f:ribbon?.56f:screen?.74f:.69f);
                for (int bay=0;bay<bays;bay+=suiteWidth) {
                    const float u=float(bay),v=float(std::min(bay+suiteWidth,bays));
                    const float x=-span*.5f+step*u,right=-span*.5f+step*v;
                    windows.smoothQuad({at(x,y,0),normal,sill,u,0},{at(right,y,0),normal,sill,v,0},
                        {at(right,y+infillFloor,0),normal,lintel,v,1},{at(x,y+infillFloor,0),normal,lintel,u,1});
                }
                if (!recessed && level>0 && loggia) {
                    // Deep paired balconies with offset returns, dark inset
                    // balustrade glass, bright rails and dividing posts.
                    const float center=(side%2u==0u?-.5f:.5f)*step;
                    const float half=step*1.41f;
                    block(stone,center,y,.38f,half*2.f+.14f,.245f,.87f,pale);
                    block(metal,center,y+.506f,.737f,half*2.f,.76f,.057f,
                        level%3==0?rail:Color{.55f,.76f,.74f,1});
                    block(metal,center,y+1.016f,.74f,half*2.f+.09f,.074f,.095f,rim);
                    for (int k=0;k<4;++k) {
                        const float x=center+half*(float(k)*2.f/3.f-1.f);
                        block(metal,x,y+.55f,.78f,.069f,.94f,.066f,shadow);
                        if (k==0 || k==3) block(metal,x,y+.57f,.352f,.075f,.87f,.71f,rail);
                    }
                }
            }
            if (recessed) {
                for (int k=0;k<=bays;++k)
                    block(metal,step*float(k)-span*.5f,foot+height*.5f,.14f,.115f,height,.318f,trim);
                continue;
            }
            const float start=foot+infillFloor;
            const float rise=head-start;
            const float mid=start+.5f*rise;
            // Keep the ground-floor storefront and independently dressed
            // approach open. Vertical elements spring from the first slab.
            if (screen) {
                for (int k=0;k<=bays;++k) {
                    const float x=step*float(k)-span*.5f;
                    const bool deep=k%3==0;
                    block(metal,x,mid,.193f,deep?.235f:.097f,rise,deep?.518f:.425f,deep?trim:rim);
                }
                const float spine=step*(front?1.5f:-1.5f);
                block(stone,spine,mid,.219f,step-.16f,rise+.16f,.47f,clay);
                for (int k=-1;k<=1;++k)
                    block(metal,spine+float(k)*.35f,mid,.46f,.11f,rise-.11f,.144f,brass);
            } else if (ribbon) {
                const float x=(front?1.f:-1.f)*span*.31f;
                block(metal,x,mid,.084f,step*.91f,rise,.232f,rail);
                for (int level=1;level<levels;++level) {
                    const float y=foot+infillFloor*float(level)+infillFloor*.54f;
                    for (int l=-1;l<=1;++l)
                        block(metal,x,y+.23f*float(l),.276f,step*.79f,.103f,.21f,trim);
                }
            } else {
                for (int k=0;k<=bays;++k) {
                    const float x=step*float(k)-span*.5f;
                    if (loggia && k!=0 && k!=bays) continue;
                    const bool wide=k==1 || k==bays;
                    block(stone,x,mid,.187f,wide?.51f:.273f,rise+.17f,.481f,pale);
                    if (wide) block(metal,x,mid,.436f,.16f,rise,.07f,loggia?trim:rail);
                }
                if (!loggia) {
                    const float x=(front?-1.f:1.f)*step*.5f;
                    block(stone,x,mid,.229f,step-.34f,rise,.534f,clay);
                    block(metal,x,mid,.51f,step*.45f,rise,.069f,shadow);
                    for (int level=1;level<levels;++level)
                        block(metal,x,foot+float(level)*infillFloor+.08f,.557f,step*.55f,.186f,.123f,trim);
                }
            }
        }
    };
    tier({},infillWidth,infillDepth,0,form.lower);
    if (form.lower<design.floors)
        tier(form.offset,form.width,form.depth,form.lower,design.floors-form.lower);
    // Mechanical penthouse with weather cap and louvred intake. The longest
    // side faces vary by profile instead of being identical small roof boxes.
    const auto cap=form.head+V3{0,form.size.y*.5f,0};
    stone.box(unit,form.head,form.size,screen?clay:rim);
    metal.box(unit,cap,{form.size.x+.23f,.16f,form.size.z+.23f},rail);
    for (float sign:{-1.f,1.f}) {
        const V3 grille=form.head+V3{0,.10f,sign*(form.size.z*.5f+.027f)};
        const float w=form.size.x*.81f,h=form.size.y*.54f;
        metal.box(unit,grille,{w,h,.078f},shadow);
        for (int row=-1;row<=1;++row)
            metal.box(unit,grille+V3{0,h*.27f*float(row),sign*.064f},{w,.069f,.099f},rim);
    }
    if (screen || loggia) {
        const V3 mast=cap+V3{form.size.x*.28f,0,0};
        metal.box(unit,mast+V3{0,.18f,0},{.43f,.34f,.45f},shadow);
        metal.box(unit,mast+V3{0,1.16f,0},{.078f,2.24f,.078f},rim);
        metal.box(unit,mast+V3{-.19f,1.87f,0},{.52f,.075f,.069f},rail);
    }
}

void neighborhoodBuilding(Art& a,float width,float depth,const BuildingDesign& design,unsigned seed,bool compact,unsigned style) {
    const auto kind=design.kind;
    const bool home=kind==BuildingKind::House;
    const bool industrial=kind==BuildingKind::Workshop;
    const bool glazed=kind==BuildingKind::Office || kind==BuildingKind::Tower;
    const auto wall=home?PaintedCladding:industrial?CorrugatedMetal:
        design.family==FacadeFamily::Historic?RedBrick:design.family==FacadeFamily::Glass?SilkSpandrel:HonedConcrete;
    const auto trim=home?PaintedCladding:AnodizedTrim;
    const auto entryFinish=glazed || kind==BuildingKind::Shop?Glass:industrial?CorrugatedMetal:Timber;
    constexpr float base=BuildingDesign::base;
    const float height=design.height();
    const auto coat=design.color;
    a.cube(BuildingPlinth,{0,(base-design.foundation)*.5f,0},
        {width+.08f,base+design.foundation,depth+.08f},colored(coat,.75f));
    a.obstacle({0,(height-design.foundation)*.5f,0},{width,height+design.foundation,depth});
    if (infillMidrise(design)) {
        const InfillEnvelope form(design,style,width,depth);
        infillElevation(a.bucket[Facade],a.bucket[BuildingPlinth],a.bucket[TowerBand],a.box,design,form);
        a.obstacle(form.head,form.size);
        for (const V3 normal:{V3{0,0,1},V3{0,0,-1},V3{1,0,0},V3{-1,0,0}}) {
            const auto across=rf::cross(V3{0,1,0},normal)*(normal.z!=0.f?width:depth);
            const float foot=base+(normal.z>0.f && kind==BuildingKind::Office?infillFloor:0.f);
            const auto corner=normal*((normal.z!=0.f?depth:width)*.5f)+V3{0,foot,0}-across*.5f;
            a.art.opaqueFacades.push_back({corner,across,{0,form.shoulder-foot,0},normal});
        }
        return;
    }
    for (unsigned side=0;side<4u;++side) {
        const float sign=side%2u==0u?1.f:-1.f;
        const V3 normal=side<2u?V3{0,0,sign}:V3{sign,0,0};
        const auto across=rf::cross(V3{0,1,0},normal);
        const float span=side<2u?width:depth;
        const auto face=normal*((side<2u?depth:width)*.5f);
        const float opening=side==0u && !compact?
            (industrial?std::min(width*.48f,4.2f):kind==BuildingKind::Shop?2.45f:1.55f):0.f;
        const float entryHeight=base+std::min(design.floorHeight*.86f,industrial?3.5f:2.55f);
        const float entryX=(seed%2u==0u?.18f:-.18f)*span;
        const auto at=[&](float x,float y,float inset=0.f) { return face+across*x+V3{0,y,0}+normal*inset; };
        const auto cladding=[&](float left,float right,float bottom,float top) {
            const auto p=at(left,bottom),q=at(right,bottom),r=at(right,top),s=at(left,top);
            a.bucket[Facade].quad(p,q,r,s,coat,normal);
            if (top-bottom>=5.2f && right-left>=5.7f)
                a.art.opaqueFacades.push_back({p,q-p,s-p,normal});
        };
        if (opening==0.f) {
            cladding(-span*.5f,span*.5f,base,height);
            continue;
        }
        const float left=entryX-opening*.5f,right=entryX+opening*.5f;
        cladding(-span*.5f,left,base,height);
        cladding(right,span*.5f,base,height);
        cladding(left,right,entryHeight,height);
        a.bucket[entryFinish].quad(at(left,base,-.12f),at(right,base,-.12f),at(right,entryHeight,-.12f),
            at(left,entryHeight,-.12f),colored(coat,.71f),normal);
        for (const float x:{left,right}) {
            a.beam(trim,at(x,base,-.08f),at(x,entryHeight+.06f,-.08f),.13f,.24f,colored(coat,.89f));
            a.bucket[wall].quad(at(x,base),at(x,base,-.12f),at(x,entryHeight,-.12f),at(x,entryHeight),
                colored(coat,.86f),across*(x==left?1.f:-1.f));
        }
        if (!design.residential())
            a.cube(FoundryStone,at(entryX,base*.42f,.27f),{opening+.33f,base*.86f,.69f},colored(coat,.74f));
        a.cube(trim,at(entryX,entryHeight+.15f,.23f),{opening+.31f,.16f,.60f},colored(coat,.97f));
        if (kind==BuildingKind::Shop || glazed)
            a.cube(InteriorWarm,at(entryX,entryHeight-.13f,-.105f),{opening*.62f,.054f,.022f});
    }
    if (slopedRoof(design.roof)) {
        buildSlopedRoof(a,width,depth,height,wall,coat,seed,design.roof,false);
    } else {
        a.cube(Roof,{0,height+.05f,0},{width+.24f,.18f,depth+.24f},colored(coat,.86f));
        if (design.roof.form==RoofForm::Terrace || glazed) {
            const float capWidth=width*rf::mix(.48f,.70f,random01(seed+6683u)),capDepth=depth*.51f;
            const float raised=design.floorHeight*.69f;
            const V3 cap{(width-capWidth)*design.roof.offset,height+raised*.5f,-(depth-capDepth)*.29f};
            a.cube(compact?Roof:wall,cap,{capWidth,raised,capDepth},colored(coat,.87f));
            a.cube(Roof,cap+V3{0,raised*.5f,0},{capWidth+.18f,.18f,capDepth+.18f});
            a.obstacle(cap,{capWidth,raised,capDepth});
        }
    }
}

} // namespace relay::scenery
