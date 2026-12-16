#include "metro.hpp"

#include <cmath>

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr Color steel{.93f,.96f,.99f,1},charcoal{.42f,.43f,.45f,1},window{.67f,.79f,.84f,1},
    stripe{.25f,.53f,.76f,1},warm{1.f,.91f,.76f,1};
constexpr float half=Railway::vehicleWidth*.5f,end=Railway::spacing*.5f-.24f;

void stainlessShell(MeshBuilder& steelMesh) {
    constexpr std::array profile{
        std::array{-1.32f,1.02f},std::array{-half,1.34f},std::array{-half,3.40f},
        std::array{-1.17f,3.76f},std::array{-.63f,3.94f},std::array{.63f,3.94f},
        std::array{1.17f,3.76f},std::array{half,3.40f},std::array{half,1.34f},std::array{1.32f,1.02f}
    };
    constexpr std::array sections{-end,-end+.34f,end-.34f,end};
    const auto position=[&](unsigned section,unsigned vertex) {
        const auto [x,y]=profile[vertex];
        return V3{x*((section==0u || section+1u==sections.size())?.935f:1.f),y,sections[section]};
    };
    for (unsigned section=0;section+1u<sections.size();++section) {
        for (unsigned part=0;part+1u<profile.size();++part) {
            const auto corner=[&](unsigned section,unsigned vertex) {
                const auto p=position(section,vertex);
                return gfx::Vertex{p,rf::normalized(V3{p.x,1.8f*(p.y-2.53f),0}),steel,p.z*.38f,p.y*.46f};
            };
            steelMesh.smoothQuad(corner(section,part),corner(section+1u,part),
                corner(section+1u,part+1u),corner(section,part+1u));
        }
    }
    for (unsigned section:{0u,unsigned(sections.size()-1u)}) {
        const float side=section?1.f:-1.f;
        const V3 center{0,2.38f,end*side},normal{0,0,side};
        for (unsigned i=0;i<profile.size();++i)
            steelMesh.triangle(center,position(section,i),position(section,(i+1u)%profile.size()),steel,normal,
                {.5f,.5f},{profile[i][0]*.25f+.5f,profile[i][1]*.23f},
                {profile[(i+1u)%profile.size()][0]*.25f+.5f,profile[(i+1u)%profile.size()][1]*.23f});
    }
}

void railCar(Art& art,bool cab,bool detail,std::vector<MetroMeshPart>& output) {
    MeshBuilder shell,glass,hardware,marker,routePanel;
    stainlessShell(shell);
    const auto box=[&](MeshBuilder& parts,V3 center,V3 size,Color color) {
        parts.box(art.box,center,size,color,0.f);
    };
    box(hardware,{0,.93f,0},{2.54f,.34f,17.89f},charcoal);
    for (float side:{-1.f,1.f}) {
        box(shell,{side*(half+.024f),1.85f,0},{.041f,.106f,17.6f},stripe);
        for (float door:{-5.50f,0.f,5.50f}) {
            box(shell,{side*(half+.024f),2.29f,door},{.051f,2.28f,1.24f},steel);
            box(hardware,{side*(half+.052f),2.36f,door},{.020f,2.27f,.028f},charcoal);
            for (float panel:{-1.f,1.f})
                box(glass,{side*(half+.061f),2.73f,door+panel*.293f},{.021f,.79f,.454f},window);
            box(hardware,{side*(half+.048f),1.18f,door},{.15f,.083f,1.4f},charcoal);
        }
        for (float z:{-7.40f,-3.68f,-1.91f,1.91f,3.68f,7.40f}) {
            const float wide=std::abs(z)>7.f?1.18f:1.55f;
            box(hardware,{side*(half+.017f),2.66f,z},{.045f,.91f,wide+.09f},charcoal);
            box(glass,{side*(half+.048f),2.66f,z},{.025f,.802f,wide},window);
            if (detail) {
                box(shell,{side*(half+.069f),2.66f,z},{.022f,.802f,.06f},steel);
                for (float offset:{-.45f,.45f})
                    box(glass,{side*(half+.057f),2.43f,z+offset},{.03f,.14f,.39f},warm);
            }
        }
        if (detail) for (float y:{1.41f,1.53f,1.66f,1.79f,3.27f}) {
            box(shell,{side*(half+.032f),y,0},{.056f,.048f,17.48f},steel);
        }
    }
    for (float axle:{-6.3f,6.3f}) {
        box(hardware,{0,.69f,axle},{1.88f,.30f,2.53f},charcoal);
        if (!detail) continue;
        for (float axleOffset:{-.85f,.85f}) for (float side:{-1.f,1.f}) {
            const Quat roll{0.f,0.f,.7071068f,.7071068f};
            hardware.add(art.cylinder,rf::compose({side*.798f,.635f,axle+axleOffset},roll,{.89f,.21f,.89f}),
                {.57f,.58f,.57f,1});
        }
    }
    if (detail) {
        for (float z:{-4.1f,4.1f}) {
            box(shell,{0,4.f,z},{1.10f,.16f,1.43f},steel);
            for (int rib=-4;rib<=4;++rib)
                box(hardware,{float(rib)*.105f,4.092f,z},{.034f,.036f,1.12f},charcoal);
        }
    }
    for (float face:{-1.f,1.f}) {
        const float z=face*end;
        box(hardware,{0,1.07f,z+face*.14f},{.78f,.36f,.59f},charcoal);
        const bool exterior=cab && face>0.f;
        if (exterior) {
            for (float side:{-1.f,1.f}) {
                box(hardware,{side*.729f,2.73f,z+.028f},{.96f,.98f,.078f},charcoal);
                box(glass,{side*.729f,2.73f,z+.082f},{.865f,.862f,.047f},window);
                box(hardware,{side*.985f,1.55f,z+.085f},{.39f,.277f,.16f},charcoal);
                box(marker,{side*.985f,1.55f,z+.19f},{.29f,.19f,.065f},warm);
                if (detail) hardware.beam(art.box,{side*.52f,2.43f,z+.111f},
                    {side*.84f,2.67f,z+.111f},.036f,.026f,charcoal);
            }
            box(shell,{0,2.24f,z+.028f},{.49f,2.42f,.065f},steel);
            box(glass,{0,3.32f,z+.042f},{1.02f,.266f,.082f},stripe);
            if (detail) {
                auto& glyphs=art.bucket[LetterNeutral].vertices;
                const auto first=glyphs.size();
                lettering(art,NeutralDiffuser,"G1",{0,3.32f,z+.1f},{1,0,0},up,.033f,warm);
                routePanel.vertices.insert(routePanel.vertices.end(),glyphs.begin()+first,glyphs.end());
                glyphs.resize(first);
            }
        } else {
            box(hardware,{0,2.34f,z+face*.078f},{1.14f,2.42f,.155f},charcoal);
            box(glass,{0,2.68f,z+face*.185f},{.53f,.72f,.058f},window);
        }
    }
    const auto upload=[&](const MeshBuilder& parts,Finish finish,bool light=false) {
        if (parts.vertices.empty()) return;
        const auto mesh=art.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(parts.vertices); });
        output.push_back({mesh,art.finish[finish],light});
        art.art.preparedMeshes.push_back(mesh);
    };
    upload(shell,MetroSteel);
    upload(hardware,Charcoal);
    upload(glass,MetroGlass);
    upload(routePanel,LetterNeutral);
    upload(marker,MetroLamp,true);
}
}

void metroVehicles(Art& art) {
    for (unsigned detail=0;detail<2u;++detail) for (unsigned cab=0;cab<2u;++cab)
        railCar(art,cab!=0u,detail!=0u,art.art.metroCars[detail][cab]);
}
}
