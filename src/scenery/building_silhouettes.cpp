#include "architecture.hpp"
#include "parcels.hpp"
#include "skyline_windows.hpp"
#include "tower_massing.hpp"

namespace relay::scenery {
namespace {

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
                  float bottom,float top,Color color,float floorHeight=0.f,unsigned seed=0u) {
    const auto at=[&](std::size_t i,float y) {
        return offset+V3{outline[i].x*width,y,outline[i].z*depth};
    };
    const V3 roof=offset+V3{0,top,0};
    for (std::size_t side=0;side<outline.size();++side) {
        const auto next=(side+1u)%outline.size();
        const auto left=at(side,bottom),right=at(next,bottom);
        const auto outward=rf::cross(right-left,V3{0,1,0});
        const auto first=mesh.vertices.size();
        mesh.quad(left,right,at(next,top),at(side,top),color,outward);
        const auto wall=std::span(mesh.vertices).subspan(first);
        if (floorHeight>0.f && !wall.empty())
            wallWindows(wall,left,right-left,floorHeight,3.0f,
                seed+unsigned(side)*193u);
        mesh.triangle(roof,at(side,top),at(next,top),colored(color,.81f),{0,1,0});
    }
}

void towerCrown(MeshBuilder& mesh,const Mesh& unit,const BuildingDesign& design,const TowerSection& crown,
                TowerMassing massing,unsigned seed,Color color) {
    const auto summit=crown.offset+V3{0,design.height(),0};
    const float w=crown.width/.75f,d=crown.depth/.75f;
    mesh.box(unit,summit+V3{0,1.35f,0},{w*.37f,2.10f,d*.38f},color);
    if (massing==TowerMassing::SplitCrown) {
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
        const float mast=rf::mix(5.2f,14.f,random01(seed+1967u));
        mesh.box(unit,summit+V3{0,(2.1f+mast)*.5f,0},{.20f,mast-2.1f,.20f},color);
    }
}

} // namespace

std::vector<unsigned char> makeSkylineWindowMask() {
    constexpr std::array<std::array<unsigned char,3>,4> colors{{
        {255,186,114},{242,219,171},{173,207,242},{250,232,207}
    }};
    constexpr int edge=skylineWindowMaskEdge;
    constexpr int cell=skylineWindowCellPixels;
    std::vector<unsigned char> pixels(std::size_t(edge)*edge*4u);
    for (std::size_t alpha=3;alpha<pixels.size();alpha+=4) pixels[alpha]=255;
    for (int row=0;row<skylineWindowCells;++row) {
        const float occupied=rf::mix(.27f,.73f,random01(unsigned(row)+2207u));
        for (int column=0;column<skylineWindowCells;++column) {
            const unsigned seed=unsigned(row*skylineWindowCells+column)+9767u;
            if (random01(seed)>occupied) continue;
            const auto& color=colors[unsigned(random01(seed+43u)*float(colors.size()))];
            const float light=rf::mix(.52f,1.f,random01(seed+8011u));
            for (int y=1;y<cell-1;++y) for (int x=1;x<cell-1;++x) {
                const auto pixel=std::size_t((row*cell+y)*edge+column*cell+x)*4u;
                for (std::size_t channel=0;channel<color.size();++channel)
                    pixels[pixel+channel]=static_cast<unsigned char>(float(color[channel])*light);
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
        const bool glass=u>=4 && u<12 && v>=4 && v<11;
        const bool frame=u>=3 && u<13 && v>=3 && v<12;
        const float shade=glass?rf::mix(.59f,.78f,relief)*rf::mix(.94f,1.08f,float(v-4)/6.f):
            frame?.85f:rf::mix(.92f,1.f,relief);
        const auto pixel=(std::size_t(y)*skylineColorEdge+x)*4u;
        pixels[pixel]=static_cast<unsigned char>(255.f*shade*(glass?.92f:1.f));
        pixels[pixel+1u]=static_cast<unsigned char>(255.f*shade*(glass?.97f:1.f));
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
    const Color coat=colored(appearance.color,design.kind==BuildingKind::House?.63f:.57f);
    local.box(a.box,{0,(h-design.foundation)*.5f,0},{w,h+design.foundation,d},coat);
    boxWindows(local.vertices,design,w,d,facadeSeed);

    if (tower) {
        const auto massing=towerMassing(seed);
        const auto outline=towerOutline(massing);
        const auto sections=towerSections(w,d,design,towerPodium(design,seed),seed);
        const Color glazed=tint(appearance.color,{.53f,.66f,.74f,1});
        for (const auto& section:sections) {
            if (section.floors<=0) continue;
            const float bottom=BuildingDesign::base+float(section.start)*design.floorHeight;
            towerSection(local,outline,section.offset,section.width,section.depth,bottom,
                bottom+float(section.floors)*design.floorHeight+.38f,glazed,design.floorHeight,
                facadeSeed+unsigned(section.start)*2837u);
        }
        const auto crown=local.vertices.size();
        towerCrown(local,a.box,design,sections.back(),massing,seed,colored(coat,.88f));
        clearSkylineWindowUvs(std::span(local.vertices).subspan(crown));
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
    auto& batch=a.buildingSilhouette(tile);
    batch.add(local.vertices,objectBasis(plot.center,std::atan2(plot.front.x,plot.front.z)));
}

} // namespace relay::scenery
