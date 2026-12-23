#include "architecture.hpp"
#include "building_infill.hpp"
#include "parcels.hpp"
#include "skyline_windows.hpp"
#include "tower_massing.hpp"

namespace relay::scenery {
namespace {

float windowShape(float x,float y,unsigned room) {
    const unsigned floor=room/skylineWindowCells;
    // Keep architectural proportions consistent across an office floor.
    // Variation comes from tenants and blinds rather than random bay widths.
    const unsigned column=room%skylineWindowCells;
    // The west half of the same atlas represents continuous curtain walls.
    // The east half has paired openings, inset piers and narrower punched bays.
    // Colour and illumination share this footprint through the mip chain.
    const bool curtain=column<skylineWindowCells/2;
    const bool ribbon=floor/4u%2u==0u;
    const bool pier=column%4u==3u;
    const float width=curtain?(pier?.81f:.98f):ribbon?(pier?.57f:.86f):.53f;
    const float height=curtain?(ribbon?.64f:.85f):ribbon?.49f:.72f;
    const float center=rf::mix(.46f,.55f,random01(floor+281u));
    const float horizontal=width*.50f-std::abs(x-.50f);
    const float vertical=height*.50f-std::abs(y-center);
    return smooth(std::min(horizontal,vertical)*13.f+.5f);
}

void wallWindows(std::span<gfx::Vertex> vertices,V3 origin,V3 wall,float floorHeight,float spacing,
                 unsigned seed,bool glazed) {
    const float span=rf::length(wall);
    const float bays=std::max(1.f,std::round(span/spacing));
    const float acrossScale=bays/(span*span);
    constexpr float half=skylineWindowCells*.5f;
    const float column=(glazed?0.f:half)+std::floor(random01(seed+157u)*std::max(1.f,half+1.f-bays));
    const float row=std::floor(random01(seed+1253u)*float(skylineWindowCells));
    for (auto& vertex:vertices) {
        vertex.u=(column+rf::dot(vertex.p-origin,wall)*acrossScale)/float(skylineWindowCells);
        vertex.v=(row+(vertex.p.y-BuildingDesign::base)/floorHeight)/float(skylineWindowCells);
    }
}

void boxWindows(std::span<gfx::Vertex> vertices,const BuildingDesign& design,float width,float depth,unsigned seed) {
    const bool glazed=design.family==FacadeFamily::Glass;
    const float spacing=(design.kind==BuildingKind::Workshop?4.65f:design.kind==BuildingKind::House?3.60f:
        glazed?3.14f:3.53f)*rf::mix(.86f,1.17f,random01(seed+1321u));
    for (std::size_t first=0;first<vertices.size();first+=3) {
        auto triangle=vertices.subspan(first,3);
        const auto normal=triangle.front().n;
        if (std::abs(normal.y)>.5f) {
            clearSkylineWindowUvs(triangle);
            continue;
        }
        // Occlusion from the street canyon and neighbouring buildings fades
        // towards the roof. Interpolate on the four original side faces.
        for (auto& vertex:triangle) {
            const float altitude=rf::clamp(vertex.p.y/design.height());
            vertex.c=colored(vertex.c,rf::mix(glazed?.57f:.67f,1.01f,altitude));
        }
        if (std::abs(normal.z)>.5f) {
            wallWindows(triangle,{-width*.5f,0,0},{width,0,0},design.floorHeight,
                spacing,seed+(normal.z>0.f?1u:223u),glazed);
        } else {
            wallWindows(triangle,{0,0,-depth*.5f},{0,0,depth},design.floorHeight,
                spacing,seed+(normal.x>0.f?631u:947u),glazed);
        }
    }
}

void towerSection(MeshBuilder& mesh,std::span<const TowerCorner> outline,V3 offset,float width,float depth,
                  float bottom,float top,Color color,float floorHeight=0.f,unsigned seed=0u,bool curved=false,
                  bool glazed=true) {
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
        const auto head=colored(color,curved?1.f:rf::mix(.80f,1.05f,random01(seed+unsigned(side)*193u)));
        const auto shade=colored(head,.72f);
        mesh.smoothQuad({left,nl,shade,0,0},{right,nr,shade,0,0},
            {at(next,top),nr,head,0,0},{at(side,top),nl,head,0,0});
        const auto wall=std::span(mesh.vertices).subspan(first);
        if (floorHeight>0.f && !wall.empty())
            wallWindows(wall,left,right-left,floorHeight,glazed?3.34f:4.12f,
                seed+unsigned(side)*193u,glazed);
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
    // Three ranges of luminaires. Each suite shares the same white point
    // and spill strength, with individual shadows and fittings behind glass.
    constexpr std::array<std::array<unsigned char,3>,12> colors{{
        {255,148,65},{254,213,147},{124,184,255},{217,240,255},
        {251,178,111},{255,224,172},{179,203,248},{211,237,235},
        {255,197,125},{255,230,200},{155,202,233},{193,217,248}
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
            const unsigned furnishing=unsigned(random01(seed+775u)*12.f)%12u;
            const float division=rf::mix(.27f,.72f,random01(seed+239u));
            const float height=rf::mix(.34f,.76f,random01(seed+149u));
            for (int y=0;y<cell;++y) for (int x=0;x<cell;++x) {
                const auto pixel=std::size_t((row*cell+y)*edge+column*cell+x)*4u;
                const float u=(float(x)+.5f)/float(cell),v=(float(y)+.5f)/float(cell);
                const float reveal=windowShape(u,v,unsigned(row*skylineWindowCells+column));
                if (reveal<=0.f) continue;
                // Shapes are integrated by the mip chain. Leave the borders
                // black even when a bright fixture is close to the glass.
                const float dx=std::abs(u-division);
                float shade=rf::mix(.61f,1.f,v);
                switch (furnishing) {
                case 0: if (u>division) shade*=.23f; break; // curtain
                case 1: if (v>height) shade*=.24f; break; // roller
                case 2: if (v>height) shade*=y%2?.28f:.63f; break;
                case 3: if (dx<.14f && v<.56f) shade*=.16f; break; // monitor
                case 4: if (dx<.057f || v<.30f) shade*=.28f; break;
                case 5: if (v>.64f && v<.77f && dx<.28f) shade=1.38f; break;
                case 6: if (v<.35f || (u<.36f && v<height)) shade*=.21f; break;
                case 7: if (dx<.078f && v>.42f) shade*=.28f; break;
                case 8: if (u<.22f || u>.78f) shade*=.36f; break;
                case 9: if (v<height && dx<.24f) shade*=.39f; break;
                case 10: if (dx<.11f && v>.58f && v<.72f) shade=1.52f; break;
                default: break;
                }
                for (std::size_t channel=0;channel<color.size();++channel)
                    pixels[pixel+channel]=static_cast<unsigned char>(std::min(255.f,float(color[channel])*light*reveal*shade));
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
        const unsigned level=room/skylineWindowCells;
        // Unwindowed silhouettes, including the port sheds, sample UV (0,0).
        // Leave the same four wrapped cells as the emission mask neutral
        // white so neither jamb shading nor glass obscures their vertex tint.
        const unsigned bay=room%skylineWindowCells;
        if ((level==0 || level==skylineWindowCells-1) && (bay==0 || bay==skylineWindowCells-1)) continue;
        const float relief=random01(room+617u);
        const float coating=random01(level*17u+(room%skylineWindowCells)/3u+1473u);
        const float glass=windowShape((float(u)+.5f)/float(cell),(float(v)+.5f)/float(cell),room);
        // Encode recessed heads and a narrow mullion directly in the
        // resident texture. Mip filtering integrates them at a distance.
        const bool curtain=room%skylineWindowCells<skylineWindowCells/2;
        const bool service=level%11u==5u;
        const float sill=v==0?.58f:v==cell-1?.84f:1.f;
        const float jamb=(u==0 && bay%4u==0u)?.69f:1.f;
        const float mullion=(u==cell/2 && level/4u%2u==0u)?.63f:1.f;
        // A shaded spandrel, overhanging transom and banks of part-closed
        // blinds survive minification without any extra layers or geometry.
        const float blind=relief>.66f && v>=(cell*3)/8+int(float(cell)*.375f*coating)?1.21f:1.f;
        const float pane=rf::mix(.43f,.79f,coating)*rf::mix(.80f,1.f,relief)*
            rf::mix(.74f,1.08f,float(v)/float(cell))*mullion*blind;
        const float cladding=curtain?(bay%4u==3u?.83f:.65f):.98f;
        const float shade=rf::mix(cladding*(service?.61f:1.f)*sill*jamb,
            std::min(pane,service?.39f:.94f),glass);
        const auto pixel=(std::size_t(y)*skylineColorEdge+x)*4u;
        pixels[pixel]=static_cast<unsigned char>(255.f*shade*(1.f-(curtain?.10f:.20f)*glass));
        pixels[pixel+1u]=static_cast<unsigned char>(255.f*shade*(1.f-.047f*glass));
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
    const bool midrise=!wing && infillMidrise(design);
    const InfillEnvelope block(design,infillStyle(design,appearance.seed),w,d);
    const float h=midrise?block.shoulder:wing?BuildingDesign::base+design.floorHeight*rf::mix(.71f,.91f,random01(seed+4723u)):
        tower?BuildingDesign::base+design.floorHeight*float(towerPodium(design,seed)):design.height();
    const bool glazed=!wing && design.family==FacadeFamily::Glass;
    const Color coat=colored(appearance.color,glazed?.88f:design.kind==BuildingKind::House?.81f:.70f);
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
            Color{.52f,.70f,.81f,1}:Color{.57f,.60f,.62f,1});
        for (const auto& section:sections) {
            if (section.floors<=0) continue;
            const float bottom=BuildingDesign::base+float(section.start)*design.floorHeight;
            towerSection(local,outline,section.offset,section.width,section.depth,bottom,
                bottom+float(section.floors)*design.floorHeight+.38f,glassTint,design.floorHeight,
                facadeSeed+unsigned(section.start)*2837u,curvedTower(massing),glazed);
        }
        const auto crown=local.vertices.size();
        const auto tip=towerCrown(local,a.box,design,sections.back(),massing,seed,colored(coat,.88f));
        clearSkylineWindowUvs(std::span(local.vertices).subspan(crown));
        // Anchor an obstruction light to each real mast or wedge peak.
        // Keep these positions outside both LODs so a swap cannot double them.
        if (tip) a.art.obstructionLights.push_back(rf::transformPoint(basis,*tip+V3{0,.14f,0}));
        // Trace selected cornices around the real footprint, including setbacks
        // and chamfers. One static mesh per cell and colour serves every range.
        if (design.height()>46.f && random01(seed+2287u)<.65f) {
            const auto& cap=sections.back();
            const auto top=cap.offset+V3{0,design.height(),0};
            const Finish hue=std::array{NeonMint,Glow,NeonHoney,NeonCobalt,NeonRose,BlueLamp}[seed%6u];
            auto& lighting=a.crownLights[{int(std::floor(plot.center.x/320.f)),int(std::floor(plot.center.z/320.f)),hue}];
            auto& trim=lighting.trim;
            // Keep the real endpoints and luminous area. The distant view can
            // integrate a strip even when its height is a fraction of a pixel.
            const auto band=[&](V3 left,V3 right,V3 height,Color color) {
                const auto strip=RoofLightStrip::make(left,right,height);
                lighting.strips.push_back(strip);
                trim.quad(left,right,right+height,left+height,color,strip.outward);
            };
            const auto corner=[&](TowerCorner p) {
                return rf::transformPoint(basis,top+V3{p.x*(cap.width+.52f),-.25f,p.z*(cap.depth+.52f)});
            };
            const V3 rise{0,seed%3u==1?.44f:.67f,0};
            for (std::size_t edge=0;edge<outline.size();++edge) {
                const V3 l=corner(outline[edge]),r=corner(outline[(edge+1u)%outline.size()]);
                band(l,r,rise,{.54f,.56f,.59f,1});
                // Return the cornice into the corners of tall penthouses.
                // Keep ribs on the same perimeter and LOD batch as the crown.
                if (cap.floors>=3 && seed%3u && rf::distance(l,r)>4.4f) {
                    const V3 drop{0,design.floorHeight*(seed%3u==1?1.57f:2.52f),0};
                    const auto rib=rf::normalized(r-l)*.31f;
                    const auto normal=rf::normalized(rf::cross(r-l,rise));
                    trim.quad(l-drop,l+rib-drop,l+rib,l,{.45f,.48f,.50f,1},normal);
                    trim.quad(r-rib-drop,r-drop,r,r-rib,{.45f,.48f,.50f,1},normal);
                }
                if (design.towerStyle==TowerStyle::OpenCrown && cap.floors>=4) {
                    // Twin light coves on the cap. They stay in the same
                    // spatial colour batch and survive the skyline LOD swap.
                    const V3 drop{0,design.floorHeight,0};
                    const auto h=rise*.42f;
                    band(l-drop,r-drop,h,{.41f,.49f,.56f,1});
                }
            }
        }
        if (massing==TowerMassing::RoundedShoulder) {
            const auto& section=sections.back();
            towerSection(local,outline,section.offset,section.width*roundedCrownWidth,section.depth*roundedCrownDepth,
                design.height()+roundedCrownBottom,design.height()+roundedCrownTop,glassTint,2.38f,
                facadeSeed+4193u,true);
        }
    } else if (midrise) {
        if (block.lower<design.floors) {
            const auto start=local.vertices.size();
            local.box(a.box,{0,(h+design.height())*.5f,0},
                {block.width,design.height()-h,block.depth},colored(coat,.85f));
            auto attic=std::span(local.vertices).subspan(start);
            boxWindows(attic,design,block.width,block.depth,facadeSeed+961u);
            for (auto& vertex:attic) vertex.p+=block.offset;
        }
        const auto roofStart=local.vertices.size();
        const bool screen=block.style==InfillEnvelope::BriseSoleil;
        const Color cap=screen?tint(coat,{1.14f,.63f,.39f,1}):colored(coat,.78f);
        local.box(a.box,block.head,block.size,cap);
        // A ribbon around each real shoulder keeps the horizontal profile
        // visible without resident geometry for each individual balcony.
        const auto fascia=[&](V3 origin,float width,float depth,float apron,float elevation) {
            const float ex=apron*w/infillWidth,ez=apron*d/infillDepth;
            const float y=elevation-.068f*block.scaleY;
            const V3 up{0,.30f*block.scaleY,0};
            for (const V3 normal:{V3{0,0,1},V3{0,0,-1},V3{1,0,0},V3{-1,0,0}}) {
                const auto across=rf::cross(V3{0,1,0},normal)*(normal.z!=0.f?width*.5f+ex:depth*.5f+ez);
                const auto foot=origin+normal*(normal.z!=0.f?depth*.5f+ez:width*.5f+ex)+V3{0,y,0};
                local.quad(foot-across,foot+across,foot+across+up,foot-across+up,cap,normal);
            }
        };
        fascia({},w,d,block.apron(false)+.075f,h);
        if (block.lower<design.floors)
            fascia(block.offset,block.width,block.depth,block.apron(true)+.075f,design.height());
        // Retain broad opaque service risers in front of the same bays.
        // Narrow rails, blades and joints use only the shared near model.
        if (block.style!=InfillEnvelope::Loggia) {
            const float start=(BuildingDesign::base+infillFloor)*block.scaleY;
            const V3 rise{0,h-start,0};
            const bool ribbon=block.style==InfillEnvelope::Ribbon;
            const auto ink=ribbon?tint(coat,{.38f,.46f,.49f,1}):tint(coat,{.92f,.59f,.38f,1});
            for (const V3 normal:{V3{0,0,1},V3{0,0,-1},V3{1,0,0},V3{-1,0,0}}) {
                const bool front=normal.z!=0.f;
                const auto across=rf::cross(V3{0,1,0},normal)*(front?w:d);
                const float dist=front?d:w;
                const float center=(front?1.f:-1.f)*(screen?.25f:ribbon?.31f:-.125f);
                const auto foot=normal*dist*(.5f+(ribbon?.20f:.46f)/(front?infillDepth:infillWidth))
                    +across*center+V3{0,start,0};
                const auto edge=across*(screen?.076f:.108f);
                local.quad(foot-edge,foot+edge,foot+edge+rise,foot-edge+rise,ink,normal);
            }
        }
        clearSkylineWindowUvs(std::span(local.vertices).subspan(roofStart));
    } else {
        const auto roofStart=local.vertices.size();
        const RoofPlan roof=wing?RoofPlan{design.kind==BuildingKind::Workshop?RoofForm::Gable:RoofForm::Shed,
            false,w*.23f,(random01(seed+4311u)-.5f)*.51f}:design.roof;
        if (slopedRoof(roof)) {
            buildSlopedRoof(a,w,d,h,Roof,coat,seed,roof,false,&local);
        } else {
            roofPavilion(local,nullptr,w,d,h,coat,{.67f,.72f,.73f,1},seed,roof);
        }
        clearSkylineWindowUvs(std::span(local.vertices).subspan(roofStart));
    }
    auto& batch=a.buildingSilhouette(tile,glazed);
    batch.add(local.vertices,basis);
}

} // namespace relay::scenery
