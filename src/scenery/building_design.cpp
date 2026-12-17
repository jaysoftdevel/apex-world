#include "building_design.hpp"
#include "tower_massing.hpp"

namespace relay::scenery {

bool modernFacade(BuildingKind kind,unsigned seed) {
    constexpr std::array variation{27u,42u,74u,72u,45u,100u,100u};
    return unsigned(random01(seed+18879u)*100.f)<variation[unsigned(kind)];
}

bool modernFacade(const BuildingDesign& design,unsigned seed) {
    switch (design.roof.form) {
    case RoofForm::Butterfly: return true;
    case RoofForm::Saltbox:
    case RoofForm::Gambrel:
    case RoofForm::Mansard: return false;
    default: return modernFacade(design.kind,seed);
    }
}

bool brickRetrofit(BuildingKind kind,bool modern) {
    return !modern && (kind==BuildingKind::Rowhouse || kind==BuildingKind::Apartments || kind==BuildingKind::Shop);
}

BuildingFacadeAppearance buildingFacadeAppearance(const BuildingDesign& design,unsigned layoutSeed) {
    // A bijective integer mix keeps the placement identity distinct even where
    // two procedural parcels happened to use the same geometric seed.
    uint32_t key=design.facadeOrdinal?design.facadeOrdinal:layoutSeed;
    key=(key^(key>>16u))*0x7feb352du;
    key=(key^(key>>15u))*0x846ca68bu;
    key^=key>>16u;
    const auto kind=design.kind;
    const auto group=kind==BuildingKind::House?FacadeGroup::Residential:
        kind==BuildingKind::Workshop?FacadeGroup::Industrial:
        kind==BuildingKind::Office || (kind==BuildingKind::Tower && layoutSeed%5u!=0u) ||
        (kind!=BuildingKind::Tower && modernFacade(design,layoutSeed) && key%5u<2u)?
            FacadeGroup::Office:FacadeGroup::Masonry;
    const auto& styles=facadeMaterials[unsigned(group)];
    const unsigned character=unsigned(design.character);
    // Keep a recognisable family on each street while occasional buildings
    // use a finish from a different era within the same material group.
    const unsigned variant=character!=0u && key%5u!=0u?
        character*5u+(key>>16u)%4u:(key>>16u);
    const auto& finish=styles[variant%styles.size()];
    constexpr std::array mineral{
        Color{.87f,.82f,.72f,1},Color{.75f,.63f,.52f,1},Color{.62f,.70f,.69f,1},Color{.61f,.61f,.60f,1},
        Color{.86f,.76f,.67f,1},Color{.78f,.80f,.76f,1},Color{.67f,.66f,.59f,1},Color{.83f,.85f,.86f,1}
    };
    constexpr std::array paint{
        Color{.91f,.86f,.72f,1},Color{.69f,.83f,.79f,1},Color{.76f,.80f,.89f,1},Color{.84f,.72f,.63f,1},
        Color{.76f,.81f,.68f,1},Color{.89f,.86f,.84f,1},Color{.63f,.70f,.74f,1},Color{.84f,.76f,.82f,1}
    };
    constexpr std::array metal{
        Color{.78f,.84f,.88f,1},Color{.66f,.73f,.80f,1},Color{.77f,.76f,.65f,1},Color{.56f,.67f,.70f,1},
        Color{.83f,.82f,.79f,1},Color{.67f,.77f,.76f,1},Color{.74f,.79f,.84f,1},Color{.81f,.76f,.71f,1}
    };
    const auto& palette=group==FacadeGroup::Residential?paint:group==FacadeGroup::Masonry?mineral:metal;
    const auto tone=palette[(key>>8u)%palette.size()];
    const float weight=group==FacadeGroup::Office?.24f:.36f;
    const float grade=rf::mix(.83f,1.10f,float(key&255u)/255.f);
    const auto& color=design.color;
    return {finish.finish,finish.cladding,{
        rf::mix(color.r,tone.r,weight)*grade,rf::mix(color.g,tone.g,weight)*grade,
        rf::mix(color.b,tone.b,weight)*grade,color.a},key};
}

RoofPlan planRoof(BuildingKind kind,float w,float d,unsigned seed,bool rural) {
    const unsigned style=seed/271u%6u;
    const unsigned subtype=seed/3907u%10u;
    RoofForm form;
    switch (kind) {
    case BuildingKind::House:
        form=std::array{RoofForm::Gable,RoofForm::Hip,RoofForm::Shed,RoofForm::Gable,
            RoofForm::Hip,rural?RoofForm::Gable:RoofForm::Terrace}[style];
        if (subtype<2u) form=RoofForm::Saltbox;
        else if (subtype<4u) form=RoofForm::Gambrel;
        else if (!rural && subtype==4u) form=RoofForm::Butterfly;
        break;
    case BuildingKind::Rowhouse:
        form=std::array{RoofForm::Gable,RoofForm::Hip,RoofForm::Shed,RoofForm::Terrace,
            RoofForm::Flat,RoofForm::Terrace}[style];
        if (subtype<3u) form=RoofForm::Mansard;
        else if (subtype==3u) form=RoofForm::Butterfly;
        break;
    case BuildingKind::Workshop:
        form=std::array{RoofForm::Sawtooth,RoofForm::Shed,RoofForm::Shed,RoofForm::Gable,
            rural?RoofForm::Gable:RoofForm::Flat,RoofForm::Sawtooth}[style];
        break;
    case BuildingKind::Tower:
        form=RoofForm::Flat;
        break;
    default:
        form=style<4u?RoofForm::Terrace:RoofForm::Flat;
        break;
    }
    return {form,form!=RoofForm::Mansard && seed/773u%2u==0u,std::min(w,d)*rf::mix(.15f,.29f,random01(seed+1229u)),
        (random01(seed+3571u)-.5f)*.38f};
}

bool slopedRoof(const RoofPlan& plan) {
    return plan.form!=RoofForm::Flat && plan.form!=RoofForm::Terrace;
}

int towerPodium(const BuildingDesign& design,unsigned seed) {
    return std::clamp(design.floors/6+int(seed%4u),3,9);
}

std::array<TowerSection,3> towerSections(float w,float d,const BuildingDesign& design,int podium,unsigned seed) {
    const int height=design.floors-podium;
    const auto massing=towerMassing(seed);
    const bool asymmetric=massing==TowerMassing::Prow || massing==TowerMassing::ChamferedSlab;
    const bool stepped=asymmetric || massing==TowerMassing::Terrace || massing==TowerMassing::Wedge || (seed/31u)%3u!=0u;
    const int crown=std::max(3,int(float(height)*rf::mix(.13f,.23f,random01(seed+5017u))));
    const int middle=stepped?std::max(4,int(float(height-crown)*rf::mix(.24f,.45f,random01(seed+731u)))):0;
    const float width=w*rf::mix(massing==TowerMassing::Blade?.78f:.70f,.84f,random01(seed+2711u));
    const float depth=d*rf::mix(massing==TowerMassing::Blade?.52f:.69f,
        massing==TowerMassing::Blade?.67f:.83f,random01(seed+1871u));
    const V3 first{(w-width)*(random01(seed+3719u)-.5f)*.60f,0,
        (d-depth)*(random01(seed+1070u)-.5f)*.68f};
    std::array<TowerSection,3> result{{
        {width,depth,podium,height-middle-crown,first},
        {width,depth,podium+height-middle-crown,middle,first},
        {width,depth,podium+height-crown,crown,first}
    }};
    const auto setBack=[&](TowerSection& section,const TowerSection& lower,unsigned key,float minWidth,float minDepth) {
        if (asymmetric) {
            // Contract about an interior point. Each upper footprint stays
            // inside its supporting floor even at the angled prow.
            const float ratio=rf::mix(.69f,.87f,random01(key+3389u));
            const float x=massing==TowerMassing::Prow?-.06f:(seed%2u?.23f:-.23f);
            const float z=massing==TowerMassing::Prow?-.26f:.11f;
            section.width=lower.width*ratio;
            section.depth=lower.depth*ratio;
            section.offset=lower.offset+V3{x*lower.width,0.f,z*lower.depth}*(1.f-ratio);
            return;
        }
        section.width=lower.width*rf::mix(minWidth,.89f,random01(key+3389u));
        section.depth=lower.depth*rf::mix(minDepth,.91f,random01(key+5351u));
        section.offset=lower.offset+V3{(lower.width-section.width)*(random01(key+931u)-.5f)*.81f,0,
            (lower.depth-section.depth)*(random01(key+5917u)-.5f)*.81f};
    };
    if (stepped) setBack(result[1],result[0],seed+8921u,massing==TowerMassing::Wedge?.61f:.74f,.72f);
    setBack(result[2],result[1],seed+3089u,massing==TowerMassing::Wedge?.51f:.65f,
        massing==TowerMassing::Terrace?.55f:.62f);
    return result;
}

} // namespace relay::scenery
