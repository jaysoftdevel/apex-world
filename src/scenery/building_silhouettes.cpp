#include "architecture.hpp"
#include "parcels.hpp"
#include "skyline_windows.hpp"
#include "tower_massing.hpp"

namespace relay::scenery {
namespace {

float windowShape(float x,float y,unsigned room) {
    const unsigned floor=room/skylineWindowCells;
    const float width=rf::mix(.56f,.86f,random01(room+1273u));
    const float height=rf::mix(.43f,.73f,random01(floor+2777u));
    const float center=rf::mix(.46f,.55f,random01(floor+281u));
    const float horizontal=width*.50f-std::abs(x-.50f);
    const float vertical=height*.50f-std::abs(y-center);
    return smooth(std::min(horizontal,vertical)*13.f+.5f);
}

void wallWindows(std::span<gfx::Vertex> vertices,V3 origin,V3 wall,float floorHeight,float spacing,unsigned seed) {
    const float span=rf::length(wall);
    const float bays=std::max(1.f,std::round(span/spacing));
    const float acrossScale=bays/(span*span);
    const float column=std::floor(random01(seed+157u)*float(skylineWindowCells));
    const float row=std::floor(random01(seed+1253u)*float(skylineWindowCells));
    for (auto& vertex:vertices) {
        vertex.u=(column+rf::dot(vertex.p-origin,wall)*acrossScale)/float(skylineWindowCells);
        vertex.v=(row+(vertex.p.y-BuildingDesign::base)/floorHeight)/float(skylineWindowCells);
    }
}

void boxWindows(Mesh& vertices,const BuildingDesign& design,float width,float depth,unsigned seed) {
    const float spacing=design.kind==BuildingKind::Workshop?5.4f:3.4f;
    for (std::size_t first=0;first<vertices.size();first+=3) {
        auto triangle=std::span(vertices).subspan(first,3);
        const auto normal=triangle.front().n;
        if (std::abs(normal.y)>.5f) {
            clearSkylineWindowUvs(triangle);
        } else if (std::abs(normal.z)>.5f) {
            wallWindows(triangle,{-width*.5f,0,0},{width,0,0},design.floorHeight,
                spacing,seed+(normal.z>0.f?1u:223u));
        } else {
            wallWindows(triangle,{0,0,-depth*.5f},{0,0,depth},design.floorHeight,
                spacing,seed+(normal.x>0.f?631u:947u));
        }
    }
}

void towerSection(MeshBuilder& mesh,std::span<const TowerCorner> outline,V3 offset,float width,float depth,
                  float bottom,float top,Color color,float floorHeight=0.f,unsigned seed=0u,bool curved=false) {
    const auto at=[&](std::size_t i,float y) {
        return offset+V3{outline[i].x*width,y,outline[i].z*depth};
    };
    const V3 roof=offset+V3{0,top,0};
    for (std::size_t side=0;side<outline.size();++side) {
        const auto next=(side+1u)%outline.size();
        const auto left=at(side,bottom),right=at(next,bottom);
        const auto outward=rf::normalized(rf::cross(right-left,V3{0,1,0}));
        const auto cornerNormal=[&](std::size_t index) {
            if (!curved) return outward;
            const auto t=towerCornerTangent(outline,index);
            return rf::normalized(V3{-t.z*depth,0.f,t.x*width});
        };
        const auto nl=cornerNormal(side),nr=cornerNormal(next);
        const auto first=mesh.vertices.size();
        mesh.smoothQuad({left,nl,color,0,0},{right,nr,color,0,0},
            {at(next,top),nr,color,0,0},{at(side,top),nl,color,0,0});
        const auto wall=std::span(mesh.vertices).subspan(first);
        if (floorHeight>0.f && !wall.empty())
            wallWindows(wall,left,right-left,floorHeight,3.0f,
                seed+unsigned(side)*193u);
        mesh.triangle(roof,at(side,top),at(next,top),colored(color,.81f),{0,1,0});
    }
}

std::optional<V3> towerCrown(MeshBuilder& mesh,const Mesh& unit,const BuildingDesign& design,
                             const TowerSection& crown,TowerMassing massing,unsigned seed,Color color) {
    const auto summit=crown.offset+V3{0,design.height(),0};
    const float w=crown.width/.75f,d=crown.depth/.75f;
    mesh.box(unit,summit+V3{0,1.35f,0},{w*.37f,2.10f,d*.38f},color);
    if (massing==TowerMassing::RoundedShoulder) return std::nullopt;
    if (sweptRoof(massing)) {
        const auto points=towerOutline(massing);
        const auto at=[&](TowerCorner q,float y){return summit+V3{q.x*crown.width*.92f,y,q.z*crown.depth*.92f};};
        for (std::size_t k=0;k<points.size();++k) {
            const auto a=points[k],b=points[(k+1)%points.size()];
            const auto l=at(a,.18f),r=at(b,.18f),p=at(a,roofRise(massing,a)),q=at(b,roofRise(massing,b));
            mesh.quad(l,r,q,p,color,rf::normalized(rf::cross(r-l,V3{0,1,0})));
            mesh.triangle(at({},roofRise(massing,{})),p,q,color,{0,1,0});
        }
    } else if (massing==TowerMassing::SplitCrown) {
        for (const float side:{-1.f,1.f}) {
            const float rise=side<0.f?7.8f:10.1f;
            mesh.box(unit,summit+V3{side*w*.204f,rise*.5f+.31f,0},{w*.213f,rise,d*.53f},color);
        }
    } else if (massing==TowerMassing::Blade) {
        const float span=crown.width*.88f,depth=crown.depth*.30f;
        const V3 left=summit+V3{-span*.5f,.39f,0},right=summit+V3{span*.5f,.39f,0};
        for (const float z:{-depth,depth}) {
            const V3 edge{0,0,z};
            mesh.quad(left+edge,right+edge,right+edge+V3{0,8.09f,0},left+edge+V3{0,2.82f,0},
                color,{0,0,z});
        }
        mesh.quad(left+V3{0,2.82f,-depth},left+V3{0,2.82f,depth},right+V3{0,8.09f,depth},
            right+V3{0,8.09f,-depth},color,{0,1,0});
        mesh.quad(right+V3{0,0,-depth},right+V3{0,0,depth},right+V3{0,8.09f,depth},
            right+V3{0,8.09f,-depth},color,{1,0,0});
        mesh.quad(left+V3{0,0,-depth},left+V3{0,0,depth},left+V3{0,2.82f,depth},
            left+V3{0,2.82f,-depth},color,{-1,0,0});
    } else if (massing==TowerMassing::Wedge) {
        const V3 peak=summit+V3{crown.width*.22f,11.8f,-crown.depth*.12f};
        const std::array corners{summit+V3{-crown.width*.27f,.38f,crown.depth*.27f},
            summit+V3{crown.width*.35f,.38f,crown.depth*.27f},
            summit+V3{crown.width*.32f,.38f,-crown.depth*.26f},
            summit+V3{-crown.width*.27f,.38f,-crown.depth*.26f}};
        for (unsigned side=0;side<corners.size();++side) {
            const auto left=corners[side],right=corners[(side+1u)%corners.size()];
            mesh.triangle(left,right,peak,color,rf::cross(right-left,V3{0,1,0}));
        }
        return peak;
    } else if (massing==TowerMassing::Lantern) {
        towerSection(mesh,towerOutline(massing),summit,crown.width*.80f,crown.depth*.80f,2.40f,7.15f,color);
    } else if (design.towerStyle==TowerStyle::OpenCrown) {
        const float x=w*.315f,z=d*.282f;
        for (const float side:{-1.f,1.f}) {
            for (const float cross:{-1.f,1.f})
                mesh.box(unit,summit+V3{x*side,3.01f,z*cross},{.44f,5.22f,.47f},color);
            mesh.box(unit,summit+V3{0,5.62f,z*side},{2.f*x+.48f,.53f,.52f},color);
            mesh.box(unit,summit+V3{x*side,5.62f,0},{.53f,.52f,2.f*z},color);
        }
    } else if (seed%3u!=2u) {
        if (seed%5u<=1u) {
            for (int ring=0;ring<3;++ring) {
                const float f=float(ring);
                mesh.box(unit,summit+V3{0,2.67f+f*.79f,0},
                    {w*(.385f-.068f*f),.79f,d*(.41f-.068f*f)},color);
            }
        }
        const float mast=rf::mix(5.2f,14.f,random01(seed+1967u));
        mesh.box(unit,summit+V3{0,(2.1f+mast)*.5f,0},{.20f,mast-2.1f,.20f},color);
        return summit+V3{0,mast,0};
    }
    return std::nullopt;
}

} // namespace

std::vector<unsigned char> makeSkylineWindowMask() {
    constexpr std::array<std::array<unsigned char,3>,4> colors{{
        {255,148,65},{254,213,147},{124,184,255},{217,240,255}
    }};
    constexpr int edge=skylineWindowMaskEdge;
    constexpr int cell=skylineWindowCellPixels;
    std::vector<unsigned char> pixels(std::size_t(edge)*edge*4u);
    for (std::size_t alpha=3;alpha<pixels.size();alpha+=4) pixels[alpha]=255;
    for (int row=0;row<skylineWindowCells;++row) {
        // Light adjacent bays as suites. Dark service floors and occupied
        // offices remain legible as distinct groups even at coarse mips.
        const float occupied=row%11==5?.055f:rf::mix(.15f,.59f,random01(unsigned(row)+2207u));
        const int run=2+int(random01(unsigned(row)+1831u)*4.f);
        for (int column=0;column<skylineWindowCells;++column) {
            const unsigned seed=unsigned(row*skylineWindowCells+column)+9767u;
            if ((row==0 || row==skylineWindowCells-1) && (column==0 || column==skylineWindowCells-1)) continue;
            const unsigned suite=unsigned(row*83+(column+row%run)/run)+16543u;
            const bool lit=random01(suite)<occupied;
            if (random01(seed)>(lit?.91f:.055f)) continue;
            const auto& color=colors[(suite+unsigned(row)*17u)%colors.size()];
            const float light=rf::mix(.33f,1.f,random01(suite+8011u))*rf::mix(.74f,1.f,random01(seed+53u));
            for (int y=0;y<cell;++y) for (int x=0;x<cell;++x) {
                const auto pixel=std::size_t((row*cell+y)*edge+column*cell+x)*4u;
                const float u=(float(x)+.5f)/float(cell),v=(float(y)+.5f)/float(cell);
                const float reveal=windowShape(u,v,unsigned(row*skylineWindowCells+column));
                const bool curtain=(seed%5u==0u && u>.57f) || (seed%4u==1u && v>.52f);
                const float shade=curtain?.35f:rf::mix(.66f,1.f,v);
                for (std::size_t channel=0;channel<color.size();++channel)
                    pixels[pixel+channel]=static_cast<unsigned char>(float(color[channel])*light*reveal*shade);
            }
        }
    }
    return pixels;
}

std::vector<unsigned char> makeSkylineColorMap() {
    constexpr int cell=skylineColorEdge/skylineWindowCells;
    std::vector<unsigned char> pixels(std::size_t(skylineColorEdge)*skylineColorEdge*4u,255u);
    for (int y=0;y<skylineColorEdge;++y) for (int x=0;x<skylineColorEdge;++x) {
        const int u=x%cell,v=y%cell;
        const unsigned room=unsigned(y/cell*skylineWindowCells+x/cell);
        const float relief=random01(room+617u);
        const float glass=windowShape((float(u)+.5f)/float(cell),(float(v)+.5f)/float(cell),room);
        const float sill=v==0 || (v==cell-1 && room%3u!=0u)?.80f:1.f;
        const float shade=rf::mix(rf::mix(.92f,1.f,relief)*sill,rf::mix(.63f,.83f,relief)*
            rf::mix(.90f,1.06f,float(v)/float(cell)),glass);
        const auto pixel=(std::size_t(y)*skylineColorEdge+x)*4u;
        pixels[pixel]=static_cast<unsigned char>(255.f*shade*(1.f-.17f*glass));
        pixels[pixel+1u]=static_cast<unsigned char>(255.f*shade*(1.f-.063f*glass));
        pixels[pixel+2u]=static_cast<unsigned char>(255.f*shade);
    }
    return pixels;
}

void addBuildingSilhouette(Art& a,const Parcel& plot,const BuildingDesign& design,unsigned seed,unsigned tile,bool wing) {
    MeshBuilder local;
    const auto appearance=buildingFacadeAppearance(design,seed);
    const unsigned facadeSeed=appearance.seed+(wing?17461u:0u);
    const float w=plot.width,d=plot.depth;
    const bool tower=!wing && design.kind==BuildingKind::Tower;
    const float h=wing?BuildingDesign::base+design.floorHeight*rf::mix(.71f,.91f,random01(seed+4723u)):
        tower?BuildingDesign::base+design.floorHeight*float(towerPodium(design,seed)):design.height();
    const bool glazed=!wing && design.family==FacadeFamily::Glass;
    const Color coat=colored(appearance.color,glazed?.74f:design.kind==BuildingKind::House?.81f:.72f);
    local.box(a.box,{0,(h-design.foundation)*.5f,0},{w,h+design.foundation,d},coat);
    boxWindows(local.vertices,design,w,d,facadeSeed);

    // Every resident skyline starts with this exact opaque box. Only its
    // walls may occlude distant streets while the detailed tile is absent.
    // Leave setbacks, sloping roofs, crowns and tower wings out of the test.
    const auto basis=objectBasis(plot.center,std::atan2(plot.front.x,plot.front.z));
    const auto wall=[&](V3 normal,float depth,float width) {
        const auto outward=rf::transformVector(basis,normal);
        const auto across=rf::cross(V3{0,1,0},outward)*width;
        const auto foot=plot.center+outward*(depth*.5f)-V3{0,design.foundation,0};
        a.art.opaqueFacades.push_back({foot-across*.5f,across,{0,h+design.foundation,0},outward,tile,true});
    };
    for (float sign:{-1.f,1.f}) {
        wall({sign,0,0},w,d);
        wall({0,0,sign},d,w);
    }

    if (tower) {
        const auto massing=towerMassing(seed);
        const auto outline=towerOutline(massing);
        const auto sections=towerSections(w,d,design,towerPodium(design,seed),seed);
        const Color glassTint=tint(appearance.color,glazed?
            Color{.33f,.54f,.665f,1}:Color{.55f,.61f,.63f,1});
        for (const auto& section:sections) {
            if (section.floors<=0) continue;
            const float bottom=BuildingDesign::base+float(section.start)*design.floorHeight;
            towerSection(local,outline,section.offset,section.width,section.depth,bottom,
                bottom+float(section.floors)*design.floorHeight+.38f,glassTint,design.floorHeight,
                facadeSeed+unsigned(section.start)*2837u,curvedTower(massing));
        }
        const auto crown=local.vertices.size();
        const auto tip=towerCrown(local,a.box,design,sections.back(),massing,seed,colored(coat,.88f));
        clearSkylineWindowUvs(std::span(local.vertices).subspan(crown));
        // Anchor an obstruction light to each real mast or wedge peak.
        // Keep these positions outside both LODs so a swap cannot double them.
        if (tip) a.art.obstructionLights.push_back(rf::transformPoint(basis,*tip+V3{0,.14f,0}));
        // Trace selected cornices around the real footprint, including setbacks
        // and chamfers. One static mesh per cell and colour serves every range.
        if (design.height()>46.f && random01(seed+2287u)<.39f) {
            const auto& cap=sections.back();
            const auto top=cap.offset+V3{0,design.height(),0};
            const Finish hue=std::array{BlueLamp,Glow,AmberLamp,BlueLamp,MagentaLamp}[seed%5u];
            auto& trim=a.crownLights[{int(std::floor(plot.center.x/320.f)),int(std::floor(plot.center.z/320.f)),hue}];
            const auto corner=[&](TowerCorner p) {
                return rf::transformPoint(basis,top+V3{p.x*(cap.width+.34f),-.45f,p.z*(cap.depth+.34f)});
            };
            const V3 rise{0,.92f,0};
            for (std::size_t edge=0;edge<outline.size();++edge) {
                const V3 l=corner(outline[edge]),r=corner(outline[(edge+1u)%outline.size()]);
                trim.quad(l,r,r+rise,l+rise,{.54f,.56f,.59f,1},rf::normalized(rf::cross(r-l,rise)));
            }
        }
        if (massing==TowerMassing::RoundedShoulder) {
            const auto& section=sections.back();
            towerSection(local,outline,section.offset,section.width*roundedCrownWidth,section.depth*roundedCrownDepth,
                h+roundedCrownBottom,h+roundedCrownTop,glassTint,2.38f,facadeSeed+4193u,true);
        }
    } else {
        const auto roofStart=local.vertices.size();
        const RoofPlan roof=wing?RoofPlan{design.kind==BuildingKind::Workshop?RoofForm::Gable:RoofForm::Shed,
            false,w*.23f,(random01(seed+4311u)-.5f)*.51f}:design.roof;
        if (slopedRoof(roof)) {
            buildSlopedRoof(a,w,d,h,Roof,coat,seed,roof,false,&local);
        } else {
            const bool terrace=roof.form==RoofForm::Terrace;
            const float width=w*rf::mix(.29f,terrace?.60f:.43f,random01(seed+1271u));
            const float depth=d*rf::mix(.28f,terrace?.53f:.41f,random01(seed+1831u));
            const float rise=terrace?rf::mix(2.46f,3.52f,random01(seed+137u)):
                rf::mix(1.11f,1.96f,random01(seed+137u));
            local.box(a.box,{(w-width)*roof.offset,h+rise*.5f,
                (d-depth)*(terrace?-.34f:rf::mix(-.30f,.24f,random01(seed+2491u)))},
                {width,rise,depth},colored(coat,.83f));
        }
        clearSkylineWindowUvs(std::span(local.vertices).subspan(roofStart));
    }
    auto& batch=a.buildingSilhouette(tile,glazed);
    batch.add(local.vertices,basis);
}

} // namespace relay::scenery
