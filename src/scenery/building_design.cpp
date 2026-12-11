#include "building_design.hpp"
#include "tower_massing.hpp"

namespace relay::scenery {

bool modernFacade(BuildingKind kind,unsigned seed) {
    constexpr std::array variation{27u,42u,74u,72u,45u,100u,100u};
    return unsigned(random01(seed+18879u)*100.f)<variation[unsigned(kind)];
}

bool brickRetrofit(BuildingKind kind,bool modern) {
    return !modern && (kind==BuildingKind::Rowhouse || kind==BuildingKind::Apartments || kind==BuildingKind::Shop);
}

RoofPlan planRoof(BuildingKind kind,float w,float d,unsigned seed,bool rural) {
    const unsigned style=seed/271u%6u;
    RoofForm form;
    switch (kind) {
    case BuildingKind::House:
        form=std::array{RoofForm::Gable,RoofForm::Hip,RoofForm::Shed,RoofForm::Gable,
            RoofForm::Hip,rural?RoofForm::Gable:RoofForm::Terrace}[style];
        break;
    case BuildingKind::Rowhouse:
        form=std::array{RoofForm::Gable,RoofForm::Hip,RoofForm::Shed,RoofForm::Terrace,
            RoofForm::Flat,RoofForm::Terrace}[style];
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
    return {form,seed/773u%2u==0u,std::min(w,d)*rf::mix(.15f,.29f,random01(seed+1229u)),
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
    const bool stepped=massing==TowerMassing::Terrace || massing==TowerMassing::Wedge || (seed/31u)%3u!=0u;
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
