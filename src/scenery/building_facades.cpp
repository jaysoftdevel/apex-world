#include "architecture.hpp"
#include "building_infill.hpp"
#include "windows.hpp"
#include "sign_atlas.hpp"
#include "props.hpp"
#include "parcels.hpp"
#include "tower_massing.hpp"

namespace relay::scenery {

void facadePanels(MeshBuilder& mesh,V3 left,V3 right,V3 up,V3 n0,V3 n1,Finish atlas,
                  unsigned seed,int first,int levels,int bays,Color coat,const FacadeExposure& exposure,
                  float heightFraction0,float heightFraction1) {
    // Lease boundaries coincide with slab and mullion joints. Split the
    // broader façades into side-by-side tenants without growing the existing
    // limit of twelve quads per wall, including curved tower shafts.
    const int groups=bays>=8 && levels<=8?3:bays>=5 && levels<=22?2:1;
    const int slices=12/groups;
    const int stride=std::max(2+int(seed%2u),(levels+slices-1)/slices);
    const bool glazed=glazedFacade(atlas);
    for (int level=0;level<levels;level+=stride) {
        const int run=std::min(stride,levels-level);
        const unsigned storey=seed+unsigned(first+level)*32491u;
        for (int group=0;group<groups;++group) {
            const int begin=group*bays/groups,end=(group+1)*bays/groups;
            const unsigned lease=storey+unsigned(group)*9547u;
            const FacadeUV uv(atlas,lease,unsigned(first+level));
            const float density=rf::mix(glazed?.48f:.72f,1.02f,random01(lease+1423u));
            const float response=glazed?random01(lease+1141u):.5f;
            const auto finish=tint(coat,{.87f+.22f*response,.99f,1.08f-.18f*response,1});
            const auto corner=[&](int column,int row) {
                const float t=float(level+row)/float(levels);
                const float h=rf::mix(heightFraction0,heightFraction1,t);
                const float across=float(column)/float(bays);
                const float head=row==0?1.f:glazed?.79f:.89f;
                const auto ink=exposure(colored(finish,density*rf::mix(.69f,1.f,h)*head),across,h);
                return gfx::Vertex{rf::mix(left,right,across)+up*t,rf::normalized(rf::mix(n0,n1,across)),
                    ink,uv.u(float(column-begin)),uv.v(float(row))};
            };
            mesh.smoothQuad(corner(begin,0),corner(end,0),corner(end,run),corner(begin,run));
        }
    }
}

FacadeGrid facadeGrid(float width,BuildingKind kind,unsigned seed,unsigned side) {
    const float spacing=kind==BuildingKind::Workshop?4.48f:kind==BuildingKind::House?3.91f:3.28f;
    const auto key=seed+side*23117u;
    const int count=std::max(2,int(std::round(width/(spacing*rf::mix(.89f,1.14f,random01(key+1321u))))));
    const int offCenter=kind==BuildingKind::Tower || kind==BuildingKind::Office?
        (count>=5?int(key/591u%3u)-1:0):int(key/1411u%3u)-1;
    const int door=std::clamp(count/2+offCenter,count>2?1:0,count>2?count-2:1);
    return {width,width/float(count),(random01(key+3247u)-.5f)*.34f,count,door};
}

float openingWidth(float bay,BuildingKind kind,bool glazed,bool modern,bool retrofit,unsigned seed) {
    const float shape=kind==BuildingKind::Workshop?.56f:glazed?.87f:modern?.75f:retrofit?.70f:
        kind==BuildingKind::House?.61f:.58f;
    return bay*(shape+(random01(seed+9301u)-.5f)*.14f);
}

namespace {

bool businessHall(const BuildingDesign& design) {
    return design.largeWindows() && (design.kind==BuildingKind::Tower || design.kind==BuildingKind::Office);
}

int lobbyLevels(const BuildingDesign& design) {
    return !design.infill && (design.kind==BuildingKind::Tower || design.floors>=12)?2:1;
}

// Local coordinates are relative to the actual path and threshold. The
// wider wing gets reception so neither a chair nor the desk blocks the doors.
void lobby(Art& a,float width,float depth,float entry,float sill,float rise,
           const BuildingDesign& design,unsigned seed,bool detail) {
    const auto appearance=buildingFacadeAppearance(design,seed);
    const bool mineral=design.family==FacadeFamily::Concrete;
    const TowerFinish skin(appearance,mineral,seed);
    const bool atrium=lobbyLevels(design)>1;
    const bool brass=districtProfile(appearance.atlas)==FacadeAurum || appearance.seed%4u==0;
    const bool warm=brass || appearance.seed%3u==1;
    const auto trim=brass?ChampagneAlloy:AnodizedTrim;
    const auto frame=brass?Color{.99f,.79f,.53f,1}:skin.metal;
    const auto wall=warm?InteriorWarm:InteriorCool;
    const auto glow=warm?WarmDiffuser:NeutralDiffuser;
    constexpr Color bone{.93f,.90f,.83f,1},black{.22f,.28f,.31f,1},wood{.91f,.69f,.45f,1};
    const Color ink=colored(skin.coat,.39f);
    const float front=depth*.5f,half=width*.5f;
    const float gate=std::min(.68f,half-std::abs(entry)-.48f);
    const float side=entry>0.f?-1.f:1.f;
    const float reach=std::min(atrium?9.8f:6.65f,half+std::abs(entry)-1.44f);
    const float other=std::min(atrium?9.8f:6.65f,std::max(gate+.47f,half-std::abs(entry)-1.44f));
    const float left=side<0?-reach:-other,right=side>0?reach:other;
    const float span=right-left;
    const float top=rise-.27f,transom=std::min(2.42f,top-.40f);
    const auto point=[&](float x,float y,float z) { return V3{entry+x,sill+y,front+z}; };
    const auto box=[&](Finish f,float x,float y,float z,float w,float h,float d,Color c) {
        a.cube(f,point(x,y,z),{w,h,d},c);
    };
    const auto plane=[&](Finish f,float l,float r,float y,float h,float z,Color c) {
        a.bucket[f].quad(point(l,y,z),point(r,y,z),point(r,y+h,z),point(l,y+h,z),c,{0,0,1});
    };
    constexpr float recess=.53f,back=2.31f;
    const float deskWidth=std::min(atrium?3.24f:2.52f,reach-1.54f);
    const float desk=side*(1.29f+(reach-1.29f)*.49f);
    const auto accent=warm?wood:Color{.71f,.81f,.86f,1};
    if (!detail) {
        // Only the two corner returns and the lintel are opaque. The room
        // ends before the solid inner core, 2.4 m behind the façade.
        for (float end:{-1.f,1.f}) {
            const float edge=end<0?left:right;
            const float corner=end*half-entry;
            const float distance=std::abs(corner-edge);
            if (distance>skin.pitch*.87f) {
                const auto n=std::max(1,int(std::round(distance/skin.pitch)));
                const auto key=appearance.seed+(end>0?1699u:7127u);
                facadePanels(a.bucket[appearance.atlas],point(std::min(edge,corner),0,0),
                    point(std::max(edge,corner),0,0),{0,rise,0},{0,0,1},{0,0,1},appearance.atlas,key,0,
                    lobbyLevels(design),n,skin.coat,FacadeExposure(key,!mineral),0.f,float(lobbyLevels(design))/float(design.floors));
            } else plane(appearance.cladding,std::min(edge,corner),std::max(edge,corner),0,rise,0,skin.coat);
            a.bucket[InteriorOak].quad(point(edge,0,0),point(edge,0,-back),point(edge,top,-back),
                point(edge,top,0),accent,{-end,0,0});
            box(skin.frame,edge,top*.5f,.054f,.225f,top,.26f,skin.metal);
        }
        plane(skin.frame,left,right,top,rise-top,0,skin.metal);
        a.bucket[PlazaTerrazzo].quad(point(left,.009f,0),point(right,.009f,0),
            point(right,.009f,-back),point(left,.009f,-back),bone,{0,1,0});
        a.bucket[InteriorPlaster].quad(point(left,top,0),point(right,top,0),
            point(right,top,-back),point(left,top,-back),bone,{0,-1,0});
        plane(wall,left,right,0,top,-back,colored(bone,.58f));
        plane(InteriorOak,desk-deskWidth*.57f,desk+deskWidth*.57f,.06f,top-.12f,-back+.022f,accent);
        // Keep both the recess and counter when ornamental meshes are out of range.
        box(FoundryStone,desk,.53f,-1.30f,deskWidth,1.02f,.56f,skin.coat);
        box(trim,desk,1.06f,-1.30f,deskWidth+.12f,.067f,.66f,frame);
        plane(glow,desk-deskWidth*.45f,desk+deskWidth*.45f,.13f,.044f,-1.01f,accent);
        plane(ArchitecturalGlass,-gate,gate,.01f,transom-.01f,-recess,skin.glaze);
        plane(trim,-.021f,.021f,.021f,transom-.021f,-recess+.034f,frame);
        box(trim,0,transom+.015f,-.175f,2.f*gate,.105f,.76f,frame);
        // The right pier supports the existing address plate and entry light.
        for (float end:{-1.f,1.f}) {
            const float edge=end<0?left:right;
            const float outside=end*(gate+.42f);
            box(trim,end*(gate+.21f),transom*.5f,-.213f,.42f,transom,.68f,frame);
            if (std::abs(edge-outside)<.15f) {
                plane(trim,std::min(edge,outside),std::max(edge,outside),0,transom,-.08f,frame);
                continue;
            }
            const float l=std::min(edge,outside),r=std::max(edge,outside);
            plane(ArchitecturalGlass,l,r,.01f,transom-.01f,-.08f,skin.glaze);
            plane(trim,l,r,0,.117f,.018f,frame);
            const int count=std::max(1,int(std::round((r-l)/1.62f)));
            for (int i=1;i<count;++i) {
                const float x=rf::mix(l,r,float(i)/float(count));
                box(trim,x,top*.5f,-.009f,.072f,top,.178f,frame);
            }
        }
        plane(CurtainGlass,left,right,transom,top-transom,-.081f,skin.glaze);
        for (float end:{-1.f,1.f})
            box(trim,end*(gate+.21f),(top+transom)*.5f,-.008f,.112f,top-transom,.18f,frame);
        box(trim,(right+left)*.5f,transom,.032f,span,.107f,.176f,frame);
        if (atrium) {
            box(skin.frame,(right+left)*.5f,design.floorHeight,.007f,span,.175f,.20f,skin.metal);
            plane(wall,left+.04f,right-.04f,design.floorHeight+.32f,top-design.floorHeight-.53f,
                -back+.04f,colored(skin.coat,.73f));
        }
        return;
    }

    // The automatic door, wayfinding, furniture and pendant suspension
    // are batched only in the close architecture layer.
    const float labelWidth=std::min(3.84f,2.f*(other-.08f));
    constexpr std::array<std::string_view,12> names{"CANAL HOUSE","QUAY COURT","THE ATRIUM","MARKET HOUSE",
        "LARCH EXCHANGE","CROWN GALLERY","MARINERS COURT","KESTREL TOWER","THE VERGE","HARBOR POINT",
        "UNION CHAMBERS","GLASS COURT"};
    const auto name=names[appearance.seed%names.size()];
    box(Charcoal,0,transom+.012f,.167f,labelWidth,.348f,.085f,black);
    // Large retail complexes already carry destination lettering on their canopy.
    const bool named=width<45.f;
    const auto plaque=atrium || !named?std::string_view{"MAIN ENTRANCE"}:name;
    lettering(a,NeutralDiffuser,plaque,point(0,transom+.01f,.218f),{1,0,0},{0,1,0},
        std::min(.034f,(labelWidth-.14f)/(float(plaque.size())*6.5f)),bone);
    for (float end:{-1.f,1.f}) {
        const float u=gate*end;
        plane(trim,u-.03f,u+.03f,.025f,transom-.053f,-recess+.035f,frame);
        plane(trim,end<0?-gate:0,end<0?0:gate,.032f,.13f,-recess+.030f,frame);
        plane(InteriorLinen,end<0?-gate:0,end<0?0:gate,1.16f,.064f,-recess+.015f,bone);
    }
    box(Charcoal,0,.022f,-.28f,gate*1.94f,.018f,.48f,ink);
    box(trim,0,.025f,-.024f,gate*2.f,.017f,.032f,frame);
    box(Charcoal,0,transom-.079f,-.23f,.23f,.055f,.104f,ink);
    // Two recessed lift doors and a call strip on the wall behind the desk.
    plane(trim,-.80f,.80f,.035f,2.25f,-back+.055f,frame);
    plane(Charcoal,-.014f,.014f,.035f,2.25f,-back+.071f,black);
    plane(glow,-.17f,.17f,2.336f,.045f,-back+.06f,bone);
    const float screen=desk+side*.24f;
    box(Charcoal,screen,1.20f,-1.30f,.058f,.21f,.076f,ink);
    box(Charcoal,screen,1.39f,-1.32f,.48f,.284f,.057f,black);
    plane(InteriorCool,screen-.075f,screen+.075f,1.377f,.021f,-1.284f,accent);
    for (int i=-4;i<=4;++i) {
        const float u=desk+float(i)*deskWidth*.12f;
        plane(trim,u-.024f,u+.024f,.20f,.828f,-1.009f,frame);
    }
    lettering(a,glow,"RECEPTION",point(desk,1.921f,-back+.059f),{1,0,0},{0,1,0},
        std::min(.036f,deskWidth/64.f),bone);
    if (other>2.66f) {
        const float w=std::min(other-1.45f,2.45f),x=-side*(other+1.12f)*.5f;
        box(trim,x,.18f,-1.72f,w-.18f,.31f,.49f,ink);
        box(InteriorLinen,x,.415f,-1.62f,w,.18f,.72f,accent);
        box(InteriorLinen,x,.697f,-1.921f,w,.43f,.127f,accent);
        for (float dx:{-.24f,.24f}) {
            const float edge=x+dx*w;
            plane(Charcoal,edge-w*.19f,edge+w*.19f,1.36f,.81f,-back+.039f,ink);
            plane(wall,edge-w*.165f,edge+w*.165f,1.404f,.72f,-back+.052f,dx<0?skin.glaze:wood);
        }
    }
    if (atrium) {
        // Mount the tenant identity inside the clerestory. Keep the end
        // bays free for the pendant cluster and planting at each return.
        if (named) {
            const float size=std::min(.074f,(2.f*other-.55f)/(float(name.size())*6.5f));
            const float y=design.floorHeight+(top-design.floorHeight)*.51f;
            lettering(a,glow,name,point(0,y,-back+.071f),{1,0,0},{0,1,0},size,bone);
            for (float end:{-1.f,1.f}) {
                const float edge=std::min(other-.22f,4.1f);
                plane(trim,-edge,edge,y+end*.54f,.034f,-back+.067f,frame);
            }
        }
        for (float edge:{left,right}) {
            if (std::abs(edge)<(side*edge>0.f?7.2f:4.1f)) continue;
            const float u=edge-std::copysign(.64f,edge);
            box(FoundryStone,u,.316f,-.76f,.63f,.604f,.62f,bone);
            box(trim,u,.596f,-.76f,.64f,.055f,.63f,frame);
            box(Charcoal,u,.623f,-.76f,.54f,.012f,.51f,ink);
            const auto root=point(u,.629f,-.76f);
            for (unsigned leaf=0;leaf<12u;++leaf) {
                const float t=float(leaf)/12.f;
                const float angle=2.40f*float(leaf)+float(seed%21u);
                const V3 axis{std::cos(angle),0,std::sin(angle)};
                const V3 spread=rf::cross(V3{0,1,0},axis)*(.067f+.035f*t);
                const auto bend=root+axis*(.12f+.25f*t)+V3{0,1.04f-.57f*t,0};
                const auto tip=root+axis*(.16f+.38f*t)+V3{0,1.51f-1.11f*t,0};
                const Color green{.48f+.26f*t,.94f-.38f*t,.48f,1};
                a.bucket[FoliageDark].triangle(root,bend+spread,bend-spread,green,axis);
                a.bucket[FoliageDark].triangle(bend-spread,bend+spread,tip,colored(green,1.21f),axis);
            }
        }
        for (int i=-3;i<=3;++i) {
            const float u=desk+deskWidth*.136f*float(i);
            const float length=.92f+.88f*random01(seed+unsigned(i+3)*971u);
            box(trim,u,top-length*.50f,-1.24f,.019f,length,.019f,frame);
            box(glow,u,top-length-.29f,-1.24f,.064f,.58f,.064f,bone);
        }
    } else box(glow,desk,top-.04f,-1.24f,deskWidth,.062f,.175f,bone);
}

} // namespace

void streetElevationFront(Art& a,float w,float d,const BuildingDesign& design,unsigned seed) {
    const auto kind=design.kind;
    if (businessHall(design)) return; // mullions and door share the structural lobby grid
    const bool glazed=design.largeWindows();
    const bool industrial=kind==BuildingKind::Workshop;
    const bool house=kind==BuildingKind::House;
    const bool retail=kind==BuildingKind::Shop;
    const bool modern=modernFacade(design,seed);
    const float floor=design.floorHeight,front=d*.5f;
    constexpr float base=BuildingDesign::base;
    const auto facade=facadeGrid(w,kind,seed);
    const int bays=facade.count,doorBay=facade.door;
    const float doorX=facade.bay(doorBay).center();
    const float doorWidth=facade.bay(doorBay).width();
    const Color stone=glazed?Color{.77f,.79f,.77f,1}:colored(buildingFacadeAppearance(design,seed).color,1.08f);
    const Color aluminium=seed%3u?Color{.63f,.74f,.77f,1}:Color{.82f,.62f,.39f,1};
    const Color dark{.34f,.42f,.43f,1};
    const auto at=[&](float x,float y,float z) { return V3{x,y,front+z}; };
    const auto block=[&](Finish finish,float x,float y,float z,float width,float height,float depth,Color color) {
        a.cube(finish,at(x,y,z),{width,height,depth},color);
    };
    const auto wallPanel=[&](Finish finish,float x,float y,float width,float height,float extend,Color color) {
        const float low=y-height*.5f,high=y+height*.5f,left=x-width*.5f,right=x+width*.5f;
        auto& mesh=a.bucket[finish];
        mesh.quad(at(left,low,extend),at(right,low,extend),at(right,high,extend),at(left,high,extend),color,{0,0,1});
        mesh.quad(at(left,high,.004f),at(left,high,extend),at(right,high,extend),at(right,high,.004f),colored(color,1.04f),{0,1,0});
        for (float sign:{-1.f,1.f}) {
            const float edge=x+sign*width*.5f;
            mesh.quad(at(edge,low,.002f),at(edge,low,extend),at(edge,high,extend),at(edge,high,.002f),
                colored(color,.82f),{sign,0,0});
        }
    };
    if (glazed) {
        const float finishHeight=base+std::min(2,design.floors)*floor;
        for (int i=0;i<=bays;++i) {
            const float x=facade.boundary(i);
            const bool corner=i==0 || i==bays;
            if (!corner && (i==doorBay || i==doorBay+1)) continue;
            const float width=corner?.101f:std::clamp(facade.step*.069f,.14f,.282f);
            wallPanel(TowerBand,x,base+(finishHeight-base)*.50f,width,finishHeight-base,.147f,aluminium);
            if (corner) {
                wallPanel(FoundryStone,x,base+.386f,.224f,.722f,.168f,stone);
                wallPanel(AnodizedTrim,x,base+.75f,.126f,1.36f,.177f,colored(aluminium,.85f));
            }
            if (!corner && (i+int(seed%3u))%2==0) {
                const float mid=base+floor+.19f;
                block(AnodizedTrim,x,mid,.175f,width+.041f,.154f,.049f,aluminium);
                for (float offset:{-.044f,.044f})
                    block(CastIron,x,mid+offset,.203f,.029f,.023f,.013f,colored(dark,1.36f));
            }
        }
        for (int level=1;level<=std::min(2,design.floors);++level) {
            const float y=base+floor*float(level);
            block(TowerBand,0.f,y-.143f,.080f,w+.025f,.066f,.206f,aluminium);
            block(WeatheredMetal,0.f,y-.182f,.095f,w-.020f,.011f,.211f,dark);
            for (int i=0;i<bays;++i) {
                const auto bay=facade.bay(i);
                const float x=bay.center(),width=bay.width()*.87f;
                wallPanel(WeatheredMetal,x,y-.236f,width,.097f,.051f,colored(aluminium,.75f+.11f*float((i+int(seed%5u))%3)));
                if (level==1 && i!=doorBay)
                    block(FoundryStone,x,base+.097f,.063f,width,.176f,.147f,stone);
                if (level==1 && (i+int(seed%4u))%4==0 && i!=doorBay) {
                    const float vent=width*.39f;
                    block(SignHousing,x,y-.281f,.069f,vent+.092f,.167f,.125f,dark);
                    for (int fin=-1;fin<=1;++fin)
                        block(AnodizedTrim,x,y-.275f+float(fin)*.041f,.147f,vent,.019f,.041f,aluminium);
                }
            }
        }
        // Door rails and kick plates sit in front of the existing curtain pane, at vestibule depth.
        const float jamb=doorWidth*.44f;
        for (float sign:{-1.f,1.f}) {
            const float x=doorX+sign*jamb*.49f;
            block(AnodizedTrim,x,base+.145f,-.067f,jamb*.87f,.248f,.042f,aluminium);
            block(AnodizedTrim,x,base+1.084f,-.035f,jamb*.873f,.036f,.056f,aluminium);
            block(Charcoal,doorX+sign*jamb*.944f,base+.971f,-.044f,.033f,1.892f,.067f,dark);
            block(WeatheredMetal,doorX+sign*.034f,base+1.046f,-.064f,.032f,1.906f,.068f,dark);
            block(FoundryStone,doorX+sign*(jamb+.130f),base+.120f,.21f,.231f,.209f,.367f,stone);
        }
        block(WeatheredMetal,doorX,base+.011f,.246f,jamb*1.93f,.032f,.283f,aluminium);
        for (float slide:{-.074f,.0f,.074f})
            block(Charcoal,doorX,base+.028f,.245f+slide,jamb*1.88f,.006f,.014f,dark);
        block(SignHousing,doorX+jamb+.211f,base+1.21f,.13f,.163f,.286f,.16f,dark);
        block(AnodizedTrim,doorX+jamb+.211f,base+1.20f,.218f,.104f,.179f,.021f,aluminium);
        return;
    }
    if ((modern || brickRetrofit(kind,modern)) && !industrial) {
        const bool brick=brickRetrofit(kind,modern);
        const float span=w*(retail?.74f:.38f);
        const float head=retail?base+floor-.41f:base+2.55f;
        const float center=retail?0.f:doorX;
        if (brick) {
            const Color frame=seed%2u?Color{.34f,.40f,.43f,1}:Color{.47f,.36f,.30f,1};
            block(TowerBand,center,head,.79f,span,.078f,.105f,frame);
            block(TowerBand,center,head,.020f,span,.092f,.098f,frame);
            const int panes=std::max(2,int(std::ceil(span/1.35f)));
            for (int i=0;i<panes;++i) {
                const float width=span/float(panes);
                const float x=center-span*.5f+(float(i)+.5f)*width;
                block(Glass,x,head+.018f,.405f,width-.043f,.028f,.73f,{.59f,.69f,.72f,1});
                block(AnodizedTrim,x-width*.5f,head-.008f,.405f,.035f,.063f,.79f,frame);
            }
        } else block(AnodizedTrim,center,head,.38f,span,.096f,.86f,aluminium);
        block(NeutralDiffuser,center,head-.056f,.58f,span*.87f,.023f,.038f,{.83f,.89f,.90f,1});
        for (float sign:{-1.f,1.f}) {
            const float x=center+span*.49f*sign;
            block(TowerBand,x,head*.51f,.097f,.066f,head-.16f,.21f,aluminium);
        }
        if (!retail) {
            block(SignHousing,doorX+.77f,base+1.43f,.095f,.255f,.28f,.117f,dark);
            const auto number=std::to_string(10u+seed%180u);
            lettering(a,NeutralDiffuser,number,at(doorX+.77f,base+1.43f,.16f),{1,0,0},{0,1,0},.013f);
        }
        return;
    }

    const float sill=industrial?1.71f:.83f;
    const float top=std::min(floor-.49f,sill+(house?1.43f:1.69f));
    const auto ledge=industrial?WeatheredMetal:FoundryStone;
    for (int side:{-1,1}) {
        const float x=float(side)*(w*.50f-.22f);
        if (retail) continue;
        for (unsigned course=0;course<3;++course) {
            const float y=base+.15f+float(course)*.296f;
            block(ledge,x,y,.076f,.305f,.272f,.172f,colored(stone,course%2u?.82f:.97f));
        }
    }
    const int levels=std::min(design.floors,industrial?1:2);
    for (int row=0;row<levels;++row) {
        if (retail && row==0) continue;
        const float bottom=base+float(row)*floor;
        for (int i=0;i<bays;++i) {
            if (i==doorBay && row==0) continue;
            const auto bay=facade.bay(i);
            const float x=bay.center();
            const float opening=openingWidth(bay.width(),kind,false,false,false,
                seed+unsigned(row*9769+i*3593));
            const float edge=opening*.50f;
            const float cap=bottom+top+.041f;
            block(ledge,x,bottom+sill-.077f,.112f,opening+.234f,.116f,.228f,stone);
            block(ledge,x,bottom+sill-.009f,.130f,opening+.265f,.033f,.262f,colored(stone,1.06f));
            if (industrial || house || seed%3u==0u) {
                wallPanel(ledge,x,cap+.027f,opening+.260f,.114f,industrial?.104f:.138f,colored(stone,.92f));
                for (float sign:{-1.f,1.f}) {
                    const float u=x+sign*(edge+.093f);
                    wallPanel(ledge,u,bottom+(sill+top)*.50f,.081f,top-sill+.09f,.097f,stone);
                    if (house && seed%4u<2u && bay.width()-opening>.66f) {
                        const float shutter=std::min(.31f,(bay.width()-opening)*.37f);
                        const float y=bottom+(sill+top)*.50f;
                        wallPanel(Timber,u+sign*(shutter*.50f+.063f),y,shutter,top-sill-.036f,.060f,
                            colored(design.color,seed%4u==0u?.56f:.73f));
                    }
                }
            } else {
                // The shallow stone arch sits above the rectangular window head and bears on its jambs.
                const float span=edge+.121f;
                constexpr int count=7;
                const auto edgeAt=[&](float t,float lift) {
                    return at(x+span*t,cap+(1.f-t*t)*(.119f+.018f*float(seed%4u))+lift,.139f);
                };
                for (int key=0;key<count;++key) {
                    const float t=-1.f+2.f*float(key)/count,u=-1.f+2.f*float(key+1)/count;
                    const float crown=key==count/2?.147f:.091f;
                    const auto begin=edgeAt(t+.012f,0.f),end=edgeAt(u-.012f,0.f);
                    a.bucket[FoundryStone].quad(begin,end,edgeAt(u-.012f,crown),edgeAt(t+.012f,crown),
                        colored(stone,.88f+.041f*float((key+i)%4)),{0,0,1});
                    a.bucket[FoundryStone].quad(begin,begin-V3{0,0,.135f},end-V3{0,0,.135f},end,
                        colored(stone,.74f),{0,-1,0});
                }
            }
        }
    }
    if (retail) return;
    if (industrial) {
        const float width=std::min(3.4f,doorWidth*.86f),height=std::min(3.38f,floor-.43f);
        for (float sign:{-1.f,1.f}) {
            const float x=doorX+sign*(width*.50f+.105f);
            block(WeatheredMetal,x,base+.47f,.260f,.143f,.88f,.207f,aluminium);
            block(Charcoal,x,base+.61f,.374f,.069f,.060f,.016f,dark);
        }
        block(Steel,doorX,base+height+.224f,.260f,width+.431f,.080f,.412f,aluminium);
        block(CastIron,doorX,base-.008f,.299f,width+.17f,.032f,.361f,dark);
        const float x=-w*.50f+.52f;
        block(WeatheredMetal,x,base+1.24f,.126f,.34f,.465f,.237f,aluminium);
        block(AnodizedTrim,x,base+1.24f,.255f,.27f,.376f,.042f,colored(aluminium,.78f));
        block(Charcoal,x+.081f,base+1.22f,.288f,.036f,.120f,.019f,dark);
        a.beam(Steel,at(x,base+1.49f,.122f),at(x,base+floor-.57f,.122f),.038f,.047f,aluminium);
        a.beam(Steel,at(x,base+floor-.57f,.122f),at(x+.51f,base+floor-.57f,.122f),.038f,.046f,aluminium);
    } else {
        const float doorHeight=2.21f,doorWidth=1.09f;
        for (float sign:{-1.f,1.f}) {
            const float x=doorX+sign*(doorWidth*.50f+.068f);
            wallPanel(FoundryStone,x,base+doorHeight*.50f,.113f,doorHeight+.06f,.216f,stone);
            block(FoundryStone,x,base+.123f,.191f,.157f,.205f,.281f,colored(stone,.77f));
            block(Timber,doorX+sign*.222f,base+.434f,.213f,.351f,.443f,.024f,colored(design.color,.49f));
        }
        block(FoundryStone,doorX,base+doorHeight+.134f,.236f,1.49f,.062f,.399f,stone);
        block(WeatheredMetal,doorX,base+.064f,.316f,doorWidth*.94f,.054f,.211f,aluminium);
        if (!design.residential())
            block(FoundryStone,doorX,base-.049f,.471f,doorWidth+.392f,.092f,.381f,colored(stone,.83f));
        block(AnodizedTrim,doorX,base+.96f,.239f,.204f,.041f,.034f,aluminium);
        const float x=doorX-doorWidth*.50f-.269f;
        block(WeatheredMetal,x,base+1.49f,.074f,.204f,.141f,.097f,dark);
        lettering(a,White,std::to_string(10u+seed%180u),at(x,base+1.49f,.129f),
            {1,0,0},{0,1,0},.012f,{.75f,.76f,.68f,1});
        block(SignHousing,doorX+doorWidth*.5f+.267f,base+1.29f,.080f,.134f,.238f,.137f,dark);
        block(AnodizedTrim,doorX+doorWidth*.5f+.267f,base+1.259f,.162f,.083f,.079f,.033f,aluminium);
        if (house || seed%3u==1u) {
            const float drain=w*.50f-.308f;
            const float top=base+std::min(2,design.floors)*floor-.24f;
            a.pipe(WeatheredMetal,std::array{at(drain,base-.095f,.17f),at(drain,base+.19f,.097f),
                at(drain,top-.16f,.097f),at(drain+.14f,top,.075f)},.034f,dark);
        }
    }
}

void buildingFacadeFixtures(Art& a,float w,float d,const BuildingDesign& design,unsigned seed) {
    const auto kind=design.kind;
    const bool office=kind==BuildingKind::Office,tower=kind==BuildingKind::Tower;
    const bool apartments=kind==BuildingKind::Apartments,rowhouse=kind==BuildingKind::Rowhouse,shop=kind==BuildingKind::Shop;
    const auto frontGrid=facadeGrid(w,kind,seed);
    const float entry=frontGrid.bay(frontGrid.door).center();
    const float floor=design.floorHeight,grade=BuildingDesign::base+floor;
    const int podium=tower?towerPodium(design,seed):design.floors;
    if (office || tower) {
        const float span=std::min({w*rf::mix(.42f,tower?.72f:.62f,random01(seed+8011u)),14.f,
            (w*.5f-std::abs(entry))*1.90f});
        const bool bronze=seed%3u==0u;
        const Color frame=bronze?Color{.95f,.73f,.51f,1}:Color{.67f,.82f,.87f,1};
        const V3 canopy{entry,std::clamp(floor*rf::mix(.77f,.87f,random01(seed+7919u)),2.88f,4.15f),d*.5f+.80f};
        const unsigned panes=unsigned(std::ceil(span/1.58f));
        const auto edge=[&](float x,float t) { return canopy+V3{x,.110f-.154f*t,rf::mix(-.76f,.82f,t)}; };
        const auto glass=[&](float x,float t) {
            return gfx::Vertex{edge(x,t),rf::normalized({0,1.58f,.154f}),
                bronze?Color{.88f,.86f,.75f,1}:Color{.72f,.87f,.91f,1},x/span+.5f,t};
        };
        const float half=span*.5f,bay=span/panes;
        a.cube(TowerBand,canopy+V3{0,.069f,-.735f},{span+.12f,.185f,.185f},frame);
        a.cube(TowerBand,canopy+V3{0,-.117f,.824f},{span+.10f,.157f,.169f},frame);
        // A single strip fixture illuminates the pavement. Join the visible
        // diffuser and its returns to the existing front fascia, with no
        // extra light per side. Match the wash to the selected lamp.
        const unsigned style=unsigned(random01(seed+35179u)*8.f);
        const Finish lamp=style==0?MagentaLamp:style<=3?BlueLamp:
            bronze?AmberLamp:NeutralDiffuser;
        const Color glow=lamp==MagentaLamp?Color{1.f,.25f,.53f,1}:
            lamp==BlueLamp?Color{.27f,.67f,1.f,1}:
            gfx::lightColorTemperature(lamp==AmberLamp?2910.f:4120.f);
        auto& tube=a.bucket[lamp];
        const auto l=canopy+V3{-half-.034f,-.19f,.915f},r=canopy+V3{half+.034f,-.19f,.915f};
        const V3 rise{0,.081f,0},back{0,0,-.126f};
        tube.quad(l,r,r+rise,l+rise,glow,{0,0,1});
        tube.quad(l,r,r+back,l+back,glow,{0,-1,0});
        for (float sign:{-1.f,1.f}) {
            const auto corner=sign<0?l:r;
            const V3 stem=corner+V3{0,.181f,-1.47f};
            tube.quad(corner,corner+rise,stem+rise,stem,glow,{sign,0,0});
        }
        for (unsigned i=0;i<=panes;++i) {
            const float x=-half+float(i)*bay;
            a.beam(TowerBand,edge(x,0.f)-V3{0,.045f,0},edge(x,1.f)-V3{0,.045f,0},.064f,.102f,frame);
            if (i==panes) continue;
            a.bucket[DisplayGlass].smoothQuad(glass(x+.026f,0.f),glass(x+bay-.026f,0.f),
                glass(x+bay-.026f,1.f),glass(x+.026f,1.f));
        }
        for (float x:{-.42f,.42f}) {
            const auto mount=canopy+V3{x*span,floor*.28f,-.754f};
            a.cube(WeatheredMetal,mount,{.171f,.231f,.083f},frame);
            a.beam(WeatheredMetal,mount+V3{0,0,.038f},edge(x*span,.92f),.042f,.046f,frame);
        }
        auto wash=stripLight(canopy+V3{0,-.247f,.80f},{0,-.85f,.52f},
            {span*.46f,0,0},.074f,std::clamp(span*162.f,760.f,1860.f),16.f,.42f,1.06f,glow);
        wash.stableDirectLighting=true;
        wash.contactShadowReach=0.f;
        wash.fogScattering=.21f;
        a.art.lights.push_back(wash);
    }
    if (podium>=3 && (apartments || rowhouse || shop || office) && seed%5u==2u) {
        const float y=grade-.27f,z=d*.5f+.33f;
        constexpr Color limestone{1.f,.77f,.49f,1},white{.85f,.94f,1.f,1};
        for (float x:{-w*.31f,w*.31f}) {
            a.cube(WeatheredMetal,{x,y-.063f,z},{.26f,.137f,.22f},{.47f,.52f,.54f,1});
            a.cube(NeutralDiffuser,{x,y+.009f,z},{.202f,.018f,.154f});
            auto wash=gfx::spotLightLumens({x,y+.024f,z},{0,.98f,-.20f},office?530.f:405.f,13.f,.16f,.41f,
                office?white:limestone);
            wash.fogScattering=.065f;
            wash.contactShadowReach=0.f;
            a.art.lights.push_back(wash);
        }
    }
}

namespace {

void floorCourse(Art& art,Finish finish,float width,float depth,float height,float reach,Color color) {
    // Build the whole perimeter from shared mitres so adjacent walls meet at
    // exactly the same corner. UVs follow the length of the physical trim.
    const std::array<V3,4> corners{{{-1,0,1},{1,0,1},{1,0,-1},{-1,0,-1}}};
    const std::array<float,5> heightProfile{-.138f,-.109f,-.064f,.028f,.055f};
    const std::array<float,5> projection{0.f,.44f,1.f,1.f,0.f};
    const std::array<float,4> tints{.62f,.76f,.93f,1.05f};
    auto& mesh=art.bucket[finish];
    float along=0.f;
    for (unsigned side=0;side<corners.size();++side) {
        const auto from=corners[side],to=corners[(side+1u)%corners.size()];
        const float span=side%2u?depth:width;
        const auto at=[&](V3 corner,unsigned row) {
            const float edge=projection[row]*reach;
            return V3{corner.x*(width*.5f+edge),height+heightProfile[row],corner.z*(depth*.5f+edge)};
        };
        for (unsigned row=0;row<tints.size();++row) {
            const auto left=at(from,row),right=at(to,row),top=at(from,row+1u);
            const auto normal=rf::normalized(rf::cross(right-left,top-left));
            const auto tint=colored(color,tints[row]);
            const auto vertex=[&](V3 point,float u) { return gfx::Vertex{point,normal,tint,u,point.y}; };
            mesh.smoothQuad(vertex(left,along),vertex(right,along+span),
                vertex(at(to,row+1u),along+span),vertex(top,along));
        }
        along+=span;
    }
}

} // namespace

void building(Art& a,float w,float d,const BuildingDesign& design,unsigned seed,bool detailed,bool detail,
              bool includeFixtures) {
    const auto kind=design.kind;
    const bool house=kind==BuildingKind::House,rowhouse=kind==BuildingKind::Rowhouse;
    const bool apartments=kind==BuildingKind::Apartments,shop=kind==BuildingKind::Shop,workshop=kind==BuildingKind::Workshop;
    const bool office=kind==BuildingKind::Office,tower=kind==BuildingKind::Tower;
    const bool modern=modernFacade(design,seed);
    const bool retrofit=brickRetrofit(kind,modern);
    const bool modernWindows=modern || retrofit;
    const auto appearance=buildingFacadeAppearance(design,seed);
    const auto facade=appearance.cladding;
    const auto atlas=appearance.atlas;
    const auto trim=modernWindows?AnodizedTrim:workshop?Steel:FoundryStone;
    const unsigned roll=seed/223u%3u;
    const Color c=appearance.color,stone=colored(c,.94f),metal{.67f,.72f,.73f,1};
    constexpr float base=BuildingDesign::base;
    const float h=design.height(),floor=design.floorHeight,grade=base+floor;
    const int podium=tower?towerPodium(design,seed):design.floors;
    const float walls=base+floor*float(podium);
    const auto frontGrid=facadeGrid(w,kind,seed);
    const bool hall=businessHall(design);
    const TowerFinish skin(appearance,design.family==FacadeFamily::Concrete,seed);
    if (!detail) {
        a.cube(BuildingPlinth,{0,(base-design.foundation)*.5f,0},{w+.13f,base+design.foundation,d+.13f},
            colored(c,.74f));
        a.obstacle({0,(walls-design.foundation)*.5f,0},{w,walls+design.foundation,d});
        if (w>=10.f && d>=9.f && walls>=6.f) {
            // A solid interior partitions the window rooms and sits behind their deepest furnishings.
            constexpr float inset=2.4f;
            const float width=w-2.f*inset,depth=d-2.f*inset,height=walls-base-.24f;
            a.cube(InteriorPlaster,{0,base+height*.5f,0},{width,height,depth},{.45f,.46f,.44f,1});
            for (float sign:{-1.f,1.f}) {
                a.art.opaqueFacades.push_back({{-sign*width*.5f,base,sign*depth*.5f},
                    {sign*width,0,0},{0,height,0},{0,0,sign}});
                a.art.opaqueFacades.push_back({{sign*width*.5f,base,sign*depth*.5f},
                    {0,0,-sign*depth},{0,height,0},{sign,0,0}});
            }
        }
        // Each construction family has its own floor edge and material. Keep
        // the wider crown and podium breaks visible from the street.
        for (int level=1;level<=podium;++level) {
            const bool crown=level==podium,podiumEdge=level==1 && !house && !workshop;
            if (design.family==FacadeFamily::Glass && !crown && !podiumEdge && level%4) continue;
            const float reach=design.family==FacadeFamily::Concrete?.245f:modernWindows?.099f:workshop?.124f:.152f;
            const float accent=crown?1.56f:podiumEdge?1.38f:level%3==0?1.14f:1.f;
            const auto belt=hall?skin.frame:design.family==FacadeFamily::Concrete?HonedConcrete:
                modernWindows && roll==1u && podiumEdge?ChampagneAlloy:trim;
            const float projection=podiumEdge && (office || tower)?rf::mix(.42f,.78f,random01(seed+8551u)):reach*accent;
            floorCourse(a,belt,w,d,base+float(level)*floor-.048f,projection,
                colored(stone,.88f+.035f*float((level+roll)%4u)));
        }
        if (slopedRoof(design.roof)) {
            buildSlopedRoof(a,w,d,h,facade,c,seed,design.roof);
        } else {
            a.cube(seed%3u==1u?GravelRoof:Roof,{0,walls-.02f,0},{w+.18f,.19f,d+.18f},colored(c,.88f));
            for (float side:{-1.f,1.f}) {
                a.cube(trim,{side*(w*.5f-.20f),walls+.27f,0},{.24f,.48f,d},stone);
                a.cube(trim,{0,walls+.27f,side*(d*.5f-.19f)},{w,.48f,.24f},stone);
            }
            if (tower) {
                towerShaft(a,w,d,design,podium,seed);
                if (design.towerStyle!=TowerStyle::Standard)
                    towerTerrace(a,w,d,walls,design.towerStyle);
            } else buildFlatRoof(a,w,d,walls,facade,trim,c,metal,seed,design.roof);
        }
    }

    if (detail && includeFixtures) buildingFacadeFixtures(a,w,d,design,seed);
    if (hall) lobby(a,w,d,frontGrid.bay(frontGrid.door).center(),base,
        floor*float(lobbyLevels(design)),design,seed,detail);

    for (int side=0;side<4;++side) {
        const float sign=side%2==0?1.f:-1.f;
        const V3 normal=side<2?V3{0,0,sign}:V3{sign,0,0},right=rf::cross({0,1,0},normal);
        const float length=side<2?w:d,depth=side<2?d:w;
        const V3 plane=normal*(depth*.5f);
        const auto at=[&](float x,float y,float depthOffset=0.f) { return plane+right*x+V3{0,y,0}+normal*depthOffset; };
        const unsigned faceSeed=appearance.seed+unsigned(side)*43117u;
        const float splashDepth=.45f+1.00f*random01(faceSeed+217u);
        const float splashContrast=(office || tower?.09f:workshop?.14f:.18f)*rf::mix(.59f,1.28f,random01(faceSeed+913u));
        const bool glazed=design.largeWindows();
        const FacadeExposure exposure(faceSeed,glazed);
        const auto panel=[&](Finish slot,float l,float r,float b,float t,Color shade,float offset=0.f) {
            // Dirt and capillary staining collect in the wall's splash zone. Interpolating the
            // tint at existing joints keeps the treatment attached to the masonry across LODs.
            const auto corner=[&](float x,float y) {
                const auto color=slot==facade?exposure(
                    colored(shade,1.f-splashContrast*(1.f-smooth((y-base)/splashDepth))),
                    x/length+.5f,(y-base)/(walls-base)):shade;
                return gfx::Vertex{at(x,y,offset),normal,color,x,y};
            };
            a.bucket[slot].smoothQuad(corner(l,b),corner(r,b),corner(r,t),corner(l,t));
        };
        const float band=length*.5f;
        const Color tint=colored(c,.92f+.15f*random01(faceSeed+2213u));
        const bool front=side==0;
        const bool entrance=front && !shop;
        const int streetLevels=std::min(podium,front && !workshop?2:1);
        const int upperLevels=office || tower?(front?3:2):apartments || rowhouse || shop?(front?4:2):1;
        // Continue the upper façade atlas right down to the actual lobby
        // lintel. Retain the walk-by window rooms on all three side walls.
        const int levels=std::min(podium,hall?(front?lobbyLevels(design):1):streetLevels+upperLevels);
        const auto grid=front?frontGrid:facadeGrid(length,kind,seed,unsigned(side));
        const int bays=grid.count;
        const auto pattern=windowLayoutIndex(kind,faceSeed);
        const auto secondaryPattern=windowLayoutIndex(kind,faceSeed+18729u);
        const int accentBay=int(faceSeed%4u);
        const bool precast=design.family==FacadeFamily::Concrete;
        const float sill=workshop?1.71f:precast?.32f:glazed?.105f:modern?.46f:retrofit?.58f:.83f;
        const float top=precast?floor-.35f:glazed?floor-.135f:modernWindows?floor-.40f:std::min(floor-.49f,sill+(house?1.43f:1.69f));
        if (detail && front && detailed && !modernWindows && !workshop && podium>=3) {
            const float col=(seed%2u?-1.f:1.f)*(band-.20f);
            const auto point=[&](float y,float projection){return at(col,y,projection);};
            const auto material=rowhouse?CastIron:WeatheredMetal;
            const Color pipeTint=colored(metal,.73f+.16f*random01(seed+4417u));
            a.pipe(material,std::array{point(base+.15f,.39f),point(base+.39f,.116f),point(walls-.42f,.116f),
                point(walls-.14f,.31f)},.048f,pipeTint);
            const float yaw=std::atan2(normal.x,normal.z);
            for (int level=1;level<podium;++level)
                a.cube(Steel,point(base+float(level)*floor-.30f,.112f),{.147f,.065f,.143f},pipeTint,yaw);
        }
        if (!detail) {
            if (levels<podium) {
                const float bottom=base+float(levels)*floor;
                const float border=glazed?(precast?.365f:.117f):.58f;
                panel(facade,-band,-band+border,bottom,walls,tint);
                panel(facade,band-border,band,bottom,walls,tint);
                panel(facade,-band+border,band-border,walls-.15f,walls,tint);
                const V3 l=at(-band+border,bottom),r=at(band-border,bottom),up={0,walls-bottom-.15f,0};
                const Color coat=hall?skin.coat:colored(tint,glazed?1.02f:.91f);
                facadePanels(a.bucket[atlas],l,r,up,normal,normal,atlas,faceSeed,levels,podium-levels,
                    hall?std::max(1,int(std::round((length-2.f*border)/skin.pitch))):bays,
                    coat,exposure,float(levels)/float(design.floors),float(podium)/float(design.floors));
                if (a.finish[atlas].alphaMode==gfx::AlphaMode::Opaque)
                    a.art.opaqueFacades.push_back({l,r-l,up,normal});
            }
            if (modernWindows && podium>2) {
                const float height=walls-(front?(hall?base+float(levels)*floor:grade):base);
                const float yaw=std::atan2(normal.x,normal.z);
                constexpr std::array<Color,3> metals{{{.82f,.87f,.91f,1},{.56f,.69f,.76f,1},{.85f,.66f,.46f,1}}};
                constexpr std::array<Color,3> brickMetals{{{.29f,.33f,.36f,1},{.45f,.34f,.29f,1},{.33f,.40f,.43f,1}}};
                const Color frame=hall?skin.metal:retrofit?brickMetals[roll]:metals[roll];
                // At a junction the street camera often sees the flank, not
                // the lobby. Fold sun hoods around a group of real bays.
                // Use the shell's metal batch; open backs sit against the wall.
                if (!front && (office || tower) && bays>=3 && random01(faceSeed+511u)<.63f) {
                    const int count=std::min(bays-1,2+int(faceSeed%3u));
                    const int start=int((faceSeed>>4u)%unsigned(bays-count+1));
                    const float l=grid.boundary(start)+.14f,r=grid.boundary(start+count)-.14f;
                    const float lip=rf::mix(.48f,.94f,random01(faceSeed+914u));
                    auto& metalwork=a.bucket[TowerBand];
                    for (int level=1;level<std::min(3,podium);++level) {
                        const float y=grade+floor*float(level)-.47f;
                        const auto a0=at(l,y),a1=at(r,y);
                        const auto p0=at(l,y-.09f,lip),p1=at(r,y-.09f,lip);
                        const V3 rise{0,.107f,0};
                        metalwork.quad(a0,a1,p1,p0,colored(frame,.48f),{0,-1,0});
                        metalwork.quad(p0,p1,p1+rise,p0+rise,frame,normal);
                        metalwork.quad(p0+rise,p1+rise,a1+rise,a0+rise,frame,{0,1,0});
                        metalwork.quad(a0,p0,p0+rise,a0+rise,colored(frame,.72f),right*-1.f);
                        metalwork.quad(a1,p1,p1+rise,a1+rise,colored(frame,.72f),right);
                    }
                }
                for (float direction:{-1.f,1.f}) {
                    const float x=direction*(band-.19f);
                    a.cube(hall?skin.frame:TowerBand,at(x,walls-height*.5f,.139f),{.23f,height,.31f},frame,yaw);
                    panel(AnodizedTrim,x-.040f,x+.040f,walls-height,walls,frame,.298f);
                }
                if (front && (office || tower || apartments) && roll!=1u) {
                    for (int column=1;column<bays;column+=2) {
                        const float x=grid.boundary(column);
                        a.cube(roll==0?TowerBand:PressedSteel,at(x,walls-height*.5f,.244f),{.092f,height,.438f},frame,yaw);
                    }
                }
            }
        }

        if (hall && front) continue;
        if (detail) {
            const float yaw=std::atan2(normal.x,normal.z);
            const float edge=band-.36f;
            const float pipeX=(seed+unsigned(side))%2u?edge:-edge;
            const Color gutter=office || tower?metal:Color{.50f,.57f,.59f,1};
            const auto bottom=at(pipeX,base-.05f,.18f),top=at(pipeX,walls-.22f,.18f);
            a.beam(WeatheredMetal,bottom,top,.083f,.083f,gutter);
            for (int story=0;story<podium;story+=2) {
                const float y=base+float(story)*floor+.34f;
                a.cube(Steel,at(pipeX,y,.123f),{.155f,.044f,.22f},gutter,yaw);
            }
            if (!front && (workshop || shop || apartments || tower)) {
                const float x=band*.49f, y=base+1.8f;
                a.cube(WeatheredMetal,at(x,y,.14f),{.61f,.73f,.31f},colored(metal,.69f),yaw);
                for (int l=-2;l<=2;++l)
                    a.cube(Charcoal,at(x,y+float(l)*.098f,.307f),{.45f,.040f,.030f},metal,yaw);
            }
            if (front && (house || rowhouse || shop)) {
                a.cube(trim,at(-band+.35f,base+.26f,.12f),{.33f,.27f,.21f},stone,yaw);
                a.cube(WeatheredMetal,at(-band+.35f,base+.26f,.23f),{.19f,.14f,.046f},metal,yaw);
            }
        }
        for (int row=0;row<levels;++row) {
            if (detail && row>=streetLevels && (!front || !detailed || row>=streetLevels+2)) break;
            const float bottom=base+float(row)*floor;
            for (int column=0;column<bays;++column) {
                const auto bay=grid.bay(column);
                const float x=bay.center(),left=bay.left,rightEdge=bay.right;
                const auto key=seed+unsigned(row*9769+column*3593+side*4649);
                const auto roomSeed=faceSeed+unsigned(row)*9769u+unsigned(column)*3593u;
                const bool door=entrance && row==0 && column==grid.door;
                const bool groundShop=front && row==0 && shop;
                if (door && glazed) {
                    const float width=bay.width()*.88f,height=floor-.35f;
                    const float jamb=width*.5f,transom=std::min(2.39f,height*.78f);
                    const float heading=std::atan2(normal.x,normal.z);
                    if (!detail) {
                        panel(facade,left,x-jamb,bottom,bottom+height,tint);
                        panel(facade,x+jamb,rightEdge,bottom,bottom+height,tint);
                        panel(facade,left,rightEdge,bottom+height,bottom+floor,tint);
                        windowRoom(a,{plane,right,normal,x,bottom,width,height},kind,roomSeed,false,false);
                        if (!design.residential())
                            a.cube(FoundryStone,at(x,bottom-.085f,.21f),{width+.23f,.168f,.51f},stone,heading);
                    } else {
                        const Color anodised=seed%3u==0u?Color{.87f,.66f,.44f,1}:metal;
                        a.cube(TowerBand,at(x,bottom+transom,-.051f),{width-.046f,.086f,.102f},anodised,heading);
                        for (float leaf:{-1.f,1.f}) {
                            const float e=leaf*jamb;
                            a.cube(TowerBand,at(x+e,bottom+height*.52f,.062f),{.18f,height*1.04f,.213f},anodised,heading);
                            a.cube(TowerBand,at(x+leaf*.103f,bottom+1.16f,-.037f),{.035f,.38f,.055f},anodised,heading);
                            a.cube(Charcoal,at(x+leaf*jamb*.92f,bottom+.14f,-.035f),{.065f,.08f,.041f},metal,heading);
                        }
                        a.cube(Charcoal,at(x,bottom+transom+.016f,.026f),{width*.81f,.25f,.059f},
                            {.56f,.70f,.71f,1},heading);
                        constexpr std::array<std::string_view,12> names{"CANAL HOUSE","QUAY COURT","THE ATRIUM","MARKET HOUSE",
                            "LARCH EXCHANGE","CROWN GALLERY","MARINERS COURT","KESTREL TOWER","THE VERGE","HARBOR POINT",
                            "UNION CHAMBERS","GLASS COURT"};
                        const auto label=names[seed/17u%names.size()];
                        lettering(a,NeutralDiffuser,label,at(x,bottom+transom+.015f,.068f),right,{0,1,0},
                            std::min(.026f,width*.75f/(float(label.size())*6.f)),{.73f,.79f,.83f,1});
                        // Stone reception desk, a back-lit panel, and the doormat sit at different depths.
                        a.cube(FoundryStone,at(x+jamb*.37f,bottom+.41f,-.94f),{width*.43f,.82f,.31f},stone,heading);
                        a.cube(InteriorWarm,at(x+jamb*.37f,bottom+.843f,-.94f),{width*.46f,.065f,.35f},anodised,heading);
                        a.cube(InteriorCool,at(x,bottom+height*.82f,-1.27f),{width*.72f,.29f,.036f},metal,heading);
                        a.cube(Charcoal,at(x,bottom+.012f,-.36f),{width*.69f,.021f,.37f},
                            {.60f,.65f,.63f,1},heading);
                    }
                    continue;
                }
                if (groundShop || door) {
                    if (!detail) panel(facade,left,rightEdge,bottom,bottom+floor,tint);
                    if (!door) continue;
                    const float width=workshop?std::min(3.40f,bay.width()*.86f):1.09f;
                    const float height=workshop?std::min(3.38f,floor-.43f):2.21f;
                    const float yaw=std::atan2(normal.x,normal.z);
                    if (!detail) {
                        a.cube(trim,at(x,base+height*.5f,.047f),{width+.26f,height+.21f,.21f},stone,yaw);
                        a.cube(workshop?CorrugatedMetal:retrofit?AnodizedTrim:Timber,at(x,base+height*.5f,.165f),{width,height,.072f},
                            workshop?metal:colored(c,.66f),yaw);
                        if (!workshop)
                            a.cube(Glass,at(x,base+height*(retrofit?.54f:.71f),.210f),
                                {width*(retrofit?.78f:.64f),retrofit?1.69f:.58f,.053f},metal,yaw);
                    } else if (!workshop) {
                        a.cube(Steel,at(x+width*.385f,base+1.01f,.220f),{.041f,.17f,.065f},metal,yaw);
                        if (!design.residential())
                            a.cube(FoundryStone,at(x,base-.12f,.26f),{width+.49f,.24f,.69f},stone,yaw);
                        a.cube(trim,at(x,base+height+.19f,.30f),{width+.49f,.119f,.68f},stone,yaw);
                    } else if (detailed || seed%3u==0u) {
                        constexpr Color zinc{.72f,.77f,.79f,1},seal{.52f,.56f,.59f,1};
                        const auto hood=at(x,base+height+.043f,.251f);
                        a.rounded(WeatheredMetal,hood,{width+.18f,.238f,.35f},zinc,yaw);
                        for (float side:{-1.f,1.f}) {
                            const float edge=x+side*width*.502f;
                            a.cube(Steel,at(edge,base+height*.5f,.238f),{.087f,height,.114f},zinc,yaw);
                            a.cube(Charcoal,at(edge-side*.052f,base+height*.50f,.226f),{.031f,height-.10f,.048f},seal,yaw);
                            a.cube(WeatheredMetal,at(edge,base+.141f,.282f),{.120f,.267f,.043f},zinc,yaw);
                        }
                        for (unsigned slat=1;slat<=13;++slat) {
                            const float y=base+height*float(slat)/14.f;
                            a.cube(WeatheredMetal,at(x,y,.217f),{width-.105f,.050f,.035f},
                                colored(zinc,slat%3u==0u?.83f:.96f),yaw);
                        }
                        a.cube(Rubber,at(x,base+.074f,.225f),{width-.079f,.078f,.053f},seal,yaw);
                        a.rounded(Steel,at(x,base+.345f,.246f),{.177f,.041f,.060f},zinc,yaw);
                        a.cube(Charcoal,at(x,base+.407f,.244f),{.045f,.039f,.021f},seal,yaw);
                    }
                    continue;
                }
                const float opening=glazed?bay.width()*(precast?.821f:.927f):
                    openingWidth(bay.width(),kind,glazed,modern,retrofit,key);
                if (!detail) {
                    const float l=x-opening*.50f,r=x+opening*.50f;
                    panel(facade,left,rightEdge,bottom,bottom+sill,colored(tint,row==0?.87f:.98f));
                    panel(facade,left,rightEdge,bottom+top,bottom+floor,tint);
                    panel(facade,left,l,bottom+sill,bottom+top,tint);
                    panel(facade,r,rightEdge,bottom+sill,bottom+top,tint);
                }
                const auto layout=(column+row/3)%4==accentBay?secondaryPattern:pattern;
                const WindowBay window{plane,right,normal,x,bottom+sill,opening,top-sill,modernWindows,layout};
                if (row>=streetLevels) {
                    const bool balcony=front && (apartments || rowhouse || shop) && (column+int(seed%4u))%4==1 && row%3!=0;
                    const bool furnished=front && detailed && row<streetLevels+2 && key%3u==1u && !workshop;
                    if (!detail) upperWindow(a,window,kind,stone,roomSeed,balcony,furnished);
                    else if (furnished) windowRoom(a,window,kind,roomSeed,true,true);
                    continue;
                }
                const bool furnished=detailed && front && (row==0?(key%3u!=0u || office || tower):key%3u==1u);
                windowRoom(a,window,kind,roomSeed,detail,furnished);
                if (detail && front && row==1 && glazed && detailed && (column+int(seed%3u))%3!=1) {
                    const float heading=std::atan2(normal.x,normal.z);
                    const float height=(top-sill)*.88f,y=bottom+(top+sill)*.5f;
                    const float direction=seed%2u?1.f:-1.f;
                    const Color bronze{.76f,.54f,.34f,1}, steel{.56f,.68f,.72f,1};
                    const Color metalwork=seed%3u==0?bronze:steel;
                    const float span=opening*.20f;
                    for (float level:{y-height*.44f,y+height*.44f})
                        a.cube(Steel,at(x+direction*opening*.31f,level,.074f),{span*1.76f,.079f,.18f},metalwork,heading);
                    for (int slat=-1;slat<=1;++slat) {
                        const float u=x+direction*opening*.31f+float(slat)*span*.64f;
                        a.cube(TowerBand,at(u,y,.179f),{.056f,height,.329f},metalwork,heading);
                        a.cube(WeatheredMetal,at(u,y,.352f),{.075f,height,.029f},
                            colored(metalwork,.90f),heading);
                    }
                }
                if (detail && apartments && front && row==1 && column%3==1) {
                    a.cube(Cement,at(x,bottom+.11f,.41f),{opening+.52f,.198f,.87f},stone);
                    a.cube(Steel,at(x,bottom+.99f,.82f),{opening+.47f,.078f,.076f},metal);
                    for (float t:{-.58f,-.28f,0.f,.28f,.58f})
                        a.cube(Steel,at(x+opening*t,bottom+.566f,.81f),{.052f,.83f,.052f},metal);
                    const float heading=std::atan2(normal.x,normal.z);
                    const float edge=x-opening*.33f;
                    a.cube(WeatheredMetal,at(edge,bottom+.74f,.69f),{opening*.39f,.215f,.239f},
                        {.59f,.73f,.72f,1},heading);
                    for (int leaf=-1;leaf<=1;++leaf) {
                        const auto p=at(edge+float(leaf)*opening*.11f,bottom+.89f,.68f);
                        a.bucket[FoliageDark].add(a.crown,rf::compose(p,{},{opening*.144f,.26f,.285f}),
                            {.67f+.09f*float(leaf+1),.85f,.56f,1});
                    }
                }
            }
        }
    }
}

void infillLobby(Art& a,const Parcel& plot,const BuildingDesign& design,unsigned seed,bool detail) {
    // The shared neighbourhood prototype scales its base as well as its floors.
    const float scale=design.height()/(BuildingDesign::base+float(design.floors)*infillFloor);
    const float entry=plot.width*(seed%2u==0u?.18f:-.18f);
    lobby(a,plot.width,plot.depth,entry,BuildingDesign::base*scale,infillFloor*scale,design,seed,detail);
}

void frontageDetail(Art& a,const Parcel& plot,const BuildingDesign& design,unsigned seed) {
    const float width=plot.width,front=plot.depth*.50f,height=design.height();
    const bool retail=design.kind==BuildingKind::Shop;
    const bool glazed=design.kind==BuildingKind::Office;
    if (glazed && infillMidrise(design)) {
        infillLobby(a,plot,design,seed,true);
        return;
    }
    const auto trim=glazed?AnodizedTrim:PaintedCladding;
    const Color coat=colored(buildingFacadeAppearance(design,seed).color,1.08f);
    // The façade atlas supplies window and cladding detail. Only nearby blocks need
    // physical projections such as cornices, balcony railings and entrance awnings.
    const float doorWidth=design.kind==BuildingKind::Workshop?std::min(width*.35f,4.2f):retail?2.45f:1.55f;
    const float doorX=width*(seed%2u==0u?.18f:-.18f);
    const float doorHeight=std::min(design.floorHeight*.87f,design.kind==BuildingKind::Workshop?3.5f:2.55f);
    const float entrance=BuildingDesign::base+doorHeight*.50f;
    const auto entranceFinish=retail || glazed?Glass:PaintedCladding;
    a.cube(trim,{doorX,entrance,front+.040f},{doorWidth+.19f,doorHeight+.09f,.080f},coat);
    a.cube(entranceFinish,{doorX,entrance,front+.082f},{doorWidth,doorHeight,.045f},colored(coat,.63f));
    const float cornice=BuildingDesign::base+design.floorHeight+.07f;
    a.cube(trim,{0,cornice,front+.075f},{width,.18f,.18f},coat);
    if (retail && design.character==BuildingCharacter::HighStreet) {
        const float span=width*.65f,segment=span/7.f;
        const float head=std::max(cornice-.47f,2.95f);
        const Color fabric=seed%2u?Color{.55f,.26f,.19f,1}:Color{.29f,.48f,.44f,1};
        for (int stripe=0;stripe<7;++stripe) {
            const auto ink=stripe%2?Color{.89f,.85f,.74f,1}:fabric;
            const float edge=-span*.5f+segment*float(stripe);
            const V3 topLeft{edge,head,front+.10f},topRight{edge+segment,head,front+.10f};
            const V3 bottomLeft{edge,head-.32f,front+1.01f},bottomRight{edge+segment,head-.32f,front+1.01f};
            constexpr V3 normal{0,.944f,.332f},thickness{0,.016f,0};
            a.bucket[InteriorLinen].quad(topLeft,bottomLeft,bottomRight,topRight,ink,normal);
            a.bucket[InteriorLinen].quad(topRight-thickness,bottomRight-thickness,bottomLeft-thickness,topLeft-thickness,
                colored(ink,.86f),normal*-1.f);
            a.cube(InteriorLinen,{edge+segment*.50f,head-.42f,front+1.01f},{segment,.20f,.032f},ink);
        }
        a.beam(WeatheredMetal,{-span*.50f,head-.32f,front+1.02f},{span*.50f,head-.32f,front+1.02f},
            .034f,.037f,fabric);
    } else if (retail || glazed) {
        const float length=width*rf::mix(.42f,.73f,random01(seed+2311u));
        a.cube(trim,{width*.065f,cornice-.61f,front+.41f},{length,.17f,.86f},coat);
        for (float side:{-.42f,.42f})
            a.beam(AnodizedTrim,{width*.065f+length*side,cornice-.70f,front+.72f},
                {width*.065f+length*side,cornice-1.10f,front+.026f},.047f,.052f);
    } else if (design.kind==BuildingKind::Workshop && design.character==BuildingCharacter::Foundry) {
        const Color steel{.64f,.67f,.66f,1};
        const float sill=BuildingDesign::base;
        a.cube(CorrugatedMetal,{doorX,entrance,front+.102f},{doorWidth,doorHeight,.063f},steel);
        a.cube(WeatheredMetal,{doorX,sill+doorHeight+.09f,front+.172f},{doorWidth+.27f,.18f,.16f},steel);
        for (float side:{-1.f,1.f}) {
            const float x=doorX+side*(doorWidth*.50f+.13f);
            a.cube(WeatheredMetal,{x,sill+.43f,front+.18f},{.16f,.86f,.22f},{.77f,.58f,.32f,1});
        }
    } else if (design.kind==BuildingKind::Apartments && seed%3u!=0u) {
        const float x=width*(seed%2u==0u?.24f:-.24f),span=width*.27f;
        const float floor=BuildingDesign::base+design.floorHeight;
        a.cube(trim,{x,floor-.13f,front+.35f},{span,.22f,.76f},colored(coat,.85f));
        a.cube(AnodizedTrim,{x,floor+.91f,front+.71f},{span,.053f,.061f});
        for (float post:{-.44f,0.f,.44f})
            a.cube(AnodizedTrim,{x+span*post,floor+.43f,front+.71f},{.050f,.94f,.054f});
        if (design.character==BuildingCharacter::Waterfront) {
            const float y=floor+.48f;
            a.cube(SatinGlass,{x,y,front+.686f},{span*.94f,.68f,.019f},{.51f,.72f,.73f,1});
        }
    } else if (design.kind==BuildingKind::Rowhouse && design.character==BuildingCharacter::Terrace) {
        for (float side:{-1.f,1.f})
            a.cube(FoundryStone,{doorX+side*(doorWidth*.5f+.08f),entrance,front+.11f},
                {.139f,doorHeight,.127f},coat);
    }
    if (!slopedRoof(design.roof)) {
        const float x=width*(seed%2u==0u?.32f:-.32f);
        a.cube(AnodizedTrim,{x,height+.45f,plot.depth*.24f},{1.45f,.68f,.91f},colored(coat,.82f));
        a.cube(AnodizedTrim,{x,height+.83f,plot.depth*.24f},{1.51f,.11f,.99f});
    }
}

} // namespace relay::scenery
