#include "complex_frontages.hpp"
#include "architecture.hpp"
#include "sign_atlas.hpp"

namespace relay::scenery {

void complexFrontage(Art& art,float width,float depth,const BuildingDesign& design,unsigned seed,unsigned complex) {
    constexpr std::array names{"PIER EXCHANGE","NORTHLIGHT HALL","GARDEN GALLERIA","PORTSIDE FORUM",
        "MERIDIAN HOUSE","GLASSWORKS CENTRE","MARKET PAVILION","QUAYSIDE ATRIUM",
        "SOUTHGATE ARCADE","TRAMWAY HOUSE","JUNCTION EXCHANGE","RIVERSIDE COURT"};
    constexpr std::array accents{Color{.55f,.81f,.88f,1},Color{.91f,.74f,.51f,1},
        Color{.66f,.84f,.74f,1},Color{.82f,.66f,.78f,1}};
    const auto accent=accents[complex%accents.size()];
    const auto grid=facadeGrid(width,design.kind,seed);
    const float entry=grid.bay(grid.door).center();
    const float half=std::min({11.8f,width*.225f,width*.5f-std::abs(entry)-1.4f});
    const float y=design.floorHeight+.87f,wall=depth*.50f;
    const bool braces=complex%2u!=0u;
    const auto point=[&](float x,float offset,float z) { return V3{entry+x,y+offset,wall+z}; };
    const auto edge=[&](float x,float t) { return point(x,.24f-.26f*t,rf::mix(.07f,2.50f,t)); };
    art.beam(WeatheredMetal,edge(-half,0.f),edge(half,0.f),.24f,.27f,accent);
    art.beam(TowerBand,edge(-half,1.f),edge(half,1.f),.32f,.31f,accent);
    const unsigned spans=unsigned(std::ceil(half*2.f/2.95f));
    const float pitch=half*2.f/float(spans);
    for (unsigned bay=0;bay<=spans;++bay) {
        const float x=-half+float(bay)*pitch;
        art.beam(WeatheredMetal,edge(x,0.f),edge(x,1.f),.081f,.143f,accent);
        if (bay==spans) break;
        art.bucket[DisplayGlass].quad(edge(x+.049f,.028f),edge(x+.049f,.972f),
            edge(x+pitch-.049f,.972f),edge(x+pitch-.049f,.028f),
            {.68f,.83f,.87f,.80f},{0,1,.1f});
    }
    for (const float side:{-1.f,1.f}) {
        const float x=side*half*.91f;
        art.rounded(FoundryStone,point(x,.43f-y,.32f),{.82f,.66f,.64f},colored(design.color,.82f));
        art.beam(PressedSteel,point(x,.76f-y,.30f),point(x,braces?.67f:1.04f,.31f),
            braces?.22f:.31f,.30f,accent);
        art.beam(TowerBand,point(x,.67f,braces?.36f:.25f),edge(x,.95f),.105f,.134f,accent);
        art.rounded(Charcoal,point(x,-.25f,2.34f),{1.94f,.105f,.166f},{.70f,.75f,.77f,1});
        art.cube(complex%2u?WarmDiffuser:CoolDiffuser,point(x,-.311f,2.34f),{1.76f,.021f,.112f},accent);
        art.art.lights.push_back(stripLight(point(x,-.394f,2.31f),{0,-.87f,.49f},{.81f,0,0},
            .115f,565.f,15.f,.43f,.99f,complex%2u?gfx::lightColorTemperature(3200.f):gfx::lightColorTemperature(4650.f)));
    }
    const auto name=std::string_view(names[complex%names.size()]);
    const float letter=std::min(.116f,half*.13f/float(name.size()));
    art.rounded(TowerBand,point(0,.41f,2.55f),{float(name.size())*letter*6.f+.90f,.83f,.21f},
        {.17f,.20f,.23f,1});
    lettering(art,NeutralDiffuser,name,point(0,.41f,2.675f),{1,0,0},{0,1,0},letter,accent);
}

} // namespace relay::scenery
