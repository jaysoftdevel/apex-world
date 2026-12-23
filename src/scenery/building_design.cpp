#include "building_design.hpp"
#include "tower_massing.hpp"

namespace relay::scenery {

bool modernFacade(BuildingKind kind,unsigned seed) {
    constexpr std::array variation{27u,42u,74u,72u,45u,100u,100u};
    return unsigned(random01(seed+18879u)*100.f)<variation[unsigned(kind)];
}

void ElevationPlan::assign(BuildingDesign& design,unsigned seed,bool urban,bool protectedRow) {
    using Kind=BuildingKind;
    using Skin=FacadeFamily;
    const auto kind=design.kind;
    const bool office=kind==Kind::Office,tower=kind==Kind::Tower;
    const auto identity=seed^(design.facadeOrdinal*2654435761u);
    const bool major=tower || office || (design.floors>=6 && (kind==Kind::Apartments || kind==Kind::Shop));
    design.innerCityMajor=urban && major && !protectedRow;
    if (tower || office || design.innerCityMajor) {
        auto& ledger=balance[tower?0u:office?1u:2u];
        // Pick a lead finish per pair. Reserve uninterrupted curtain walls for
        // skyline landmarks, then balance them on lower sites of the same type.
        const bool glass=design.height()>=200.f || !urban || ledger<0 ||
                         (ledger==0 && random01(identity+221u)<.5f);
        design.family=glass?Skin::Glass:Skin::Concrete;
        if (design.innerCityMajor) ledger+=glass?1:-1;
    } else if (protectedRow) design.family=Skin::Historic;
    else if (kind==Kind::Workshop) design.family=Skin::Industrial;
    else if (kind==Kind::House) design.family=Skin::Residential;
    else {
        const bool periodRoof=design.roof.form==RoofForm::Mansard;
        const float chance=design.character==BuildingCharacter::Foundry?.44f:
            design.character==BuildingCharacter::Terrace?.23f:urban?.075f:.20f;
        const bool old=periodRoof || (design.roof.form!=RoofForm::RaisedRidge &&
            random01(identity+413u)<chance);
        design.family=old?Skin::Historic:Skin::Modern;
    }
}

bool modernFacade(const BuildingDesign& design,unsigned seed) {
    if (design.family==FacadeFamily::Historic) return false;
    if (design.largeWindows() || design.family==FacadeFamily::Modern) return true;
    switch (design.roof.form) {
    case RoofForm::RaisedRidge: return true;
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
    using Skin=FacadeFamily;
    const auto family=design.family;
    const unsigned district=unsigned(design.character);
    // Preserve the same palette on the shell, reflection, lobby and street
    // mesh. Select the alternate finish independently of the floor pattern.
    const unsigned bank=((key>>7u)&1u)*facadePaletteWidth;
    unsigned slot=((key>>12u)+district*5u)%facadePaletteWidth;
    const bool regional=design.quarter!=Quarter::Unspecified && ((key>>16u)%4u)!=0u;
    if (regional) {
        constexpr unsigned glass[]{0,2,3,1};
        const auto lane=glass[unsigned(design.quarter)];
        slot=4u*(slot/4u)+lane;
    }
    const unsigned variant=slot+bank;
    const auto choice=[&]() -> FacadeMaterial {
        const auto& core=facadeMaterials[unsigned(FacadeGroup::District)];
        const auto& home=facadeMaterials[unsigned(FacadeGroup::Residential)];
        switch (family) {
        case Skin::Glass: return core[bank+slot%4u];
        case Skin::Concrete: return core[bank+4u+slot%4u];
        case Skin::Historic:
            // The brick arch belongs here, away from modern housing.
            if (design.kind==BuildingKind::Rowhouse && key%7u==0u)
                return home[9];
            return key%3u==0u?core[bank+10u]:facadeMaterials[unsigned(FacadeGroup::Masonry)][variant];
        case Skin::Industrial:
            return key%4u==0u?core[bank+8u]:facadeMaterials[unsigned(FacadeGroup::Industrial)][variant];
        case Skin::Residential:
            // The brick-arch asset belongs to period buildings only.
            return variant==9u || key%4u==0u?core[bank+9u]:home[variant];
        case Skin::Modern:
            if (design.kind==BuildingKind::Rowhouse) return key%3u?core[bank+9u]:home[bank+7u];
            if (key%5u<2u) return core[bank+11u];
            if (key%5u==2u) return core[bank+4u+slot%4u];
            return facadeMaterials[unsigned(FacadeGroup::Office)][variant];
        case Skin::Unassigned:
            // Special buildings outside the parcel planner still get a safe finish.
            return core[bank+(design.kind==BuildingKind::Workshop?8u:slot%4u)];
        }
        return core[0];
    };
    auto finish=choice();
    // Parcel identity is stable across LODs, camera cuts and time of day.
    if (key&0x80000000u) finish.finish=secondFacades[finish.finish];
    if (regional && family!=Skin::Historic && family!=Skin::Industrial)
        finish.cladding=quarterFinish(design.quarter);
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
    const auto& palette=family==Skin::Residential?paint:
        family==Skin::Historic || family==Skin::Concrete?mineral:metal;
    const auto tone=palette[(key>>8u)%palette.size()];
    if (design.largeWindows()) {
        // Keep the material identity on the resident shell, detailed cladding,
        // and reflection proxy. Glazing absorbs more light than cast stone.
        const bool glass=family==Skin::Glass;
        const float brightness=rf::mix(glass?.66f:.79f,glass?1.01f:1.06f,random01(key+113u));
        const auto mix=[&](float v,float paint) {
            return brightness*rf::mix(1.f,rf::mix(v,paint,.22f),glass?.62f:.48f);
        };
        const Color coat{mix(tone.r,design.color.r),mix(tone.g,design.color.g),mix(tone.b,design.color.b),1};
        constexpr std::array glazing{
            Color{.79f,.95f,1.07f,1},Color{.73f,1.04f,.99f,1},
            Color{.94f,.98f,1.01f,1},Color{1.07f,.93f,.74f,1}
        };
        return {finish.finish,finish.cladding,glass?tint(coat,glazing[slot%4u]):coat,key};
    }
    const float weight=family==Skin::Modern?.51f:.36f;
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
        else if (!rural && subtype==4u) form=RoofForm::RaisedRidge;
        break;
    case BuildingKind::Rowhouse:
        form=std::array{RoofForm::Gable,RoofForm::Hip,RoofForm::Shed,RoofForm::Terrace,
            RoofForm::Flat,RoofForm::Terrace}[style];
        if (subtype<3u) form=RoofForm::Mansard;
        else if (subtype==3u) form=RoofForm::RaisedRidge;
        break;
    case BuildingKind::Workshop:
        form=rural?std::array{RoofForm::Gable,RoofForm::Hip,RoofForm::Shed,
            RoofForm::Gable,RoofForm::Gambrel,RoofForm::RaisedRidge}[style]:
            std::array{RoofForm::Sawtooth,RoofForm::Shed,RoofForm::Shed,RoofForm::Gable,
            RoofForm::Flat,RoofForm::Sawtooth}[style];
        break;
    case BuildingKind::Tower:
        form=RoofForm::Flat;
        break;
    default:
        form=style<4u?RoofForm::Terrace:RoofForm::Flat;
        break;
    }
    // On long cottages run the ridge along the long axis. Keep the two
    // gable ends centred, with a shallower pitch on low outbuildings.
    const bool across=form!=RoofForm::Mansard &&
        ((rural || kind==BuildingKind::House) && std::abs(w-d)>1.4f?w>d:seed/773u%2u==0u);
    const float span=across?d:w;
    const bool lowRise=rural || kind==BuildingKind::House || kind==BuildingKind::Rowhouse;
    const float rise=lowRise?std::clamp(span*rf::mix(.177f,.273f,random01(seed+1229u)),1.12f,3.55f):
        std::min(w,d)*rf::mix(.15f,.29f,random01(seed+1229u));
    return {form,across,rise,form==RoofForm::Hip || form==RoofForm::Gable?
        0.f:(random01(seed+3571u)-.5f)*.38f};
}

bool slopedRoof(const RoofPlan& plan) {
    return plan.form!=RoofForm::Flat && plan.form!=RoofForm::Terrace;
}

int towerPodium(const BuildingDesign& design,unsigned seed) {
    return std::clamp(3+int(seed/997u%3u)+(design.floors>44?1:0),3,6);
}

std::array<TowerSection,3> towerSections(float w,float d,const BuildingDesign& design,int podium,unsigned seed) {
    const int height=design.floors-podium;
    const auto massing=towerMassing(seed);
    const bool blade=massing==TowerMassing::Blade || massing==TowerMassing::ChamferedSlab;
    const bool curve=curvedTower(massing);
    const bool shoulder=design.family==FacadeFamily::Concrete || massing==TowerMassing::Terrace;
    const bool stepped=shoulder || seed/31u%4u!=0u;
    const int crown=std::max(3,int(float(height)*rf::mix(.14f,.29f,random01(seed+5017u))));
    const int middle=stepped?std::max(3,int(float(height-crown)*rf::mix(.31f,.64f,random01(seed+731u)))):0;
    const float width=w*rf::mix(curve?.89f:.79f,.954f,random01(seed+2711u));
    const float depth=d*rf::mix(blade?.59f:.76f,blade?.78f:.93f,random01(seed+1871u));
    const V3 first{(w-width)*(random01(seed+3719u)-.5f)*.60f,0,
        (d-depth)*(random01(seed+1070u)-.5f)*.68f};
    std::array<TowerSection,3> result{{
        {width,depth,podium,height-middle-crown,first},
        {width,depth,podium+height-middle-crown,middle,first},
        {width,depth,podium+height-crown,crown,first}
    }};
    const auto setBack=[&](TowerSection& section,const TowerSection& lower,unsigned key,bool cap) {
        // Push the crown to one side on selected towers. Keep dimensions
        // and centre identical for the facade, resident shell and reflection.
        const bool inset=cap && !curve && random01(key+391u)<.51f;
        const float narrow=inset?.68f:shoulder?(cap?.74f:.80f):curve?.90f:.866f;
        const float ratio=rf::mix(narrow,inset?.78f:shoulder?.90f:.977f,random01(key+3389u));
        const float shift=(seed%2u?1.f:-1.f)*(inset?.37f:.26f);
        const float x=massing==TowerMassing::Prow?-.04f:shift*(cap && blade?-1.f:1.f);
        const float z=massing==TowerMassing::Prow?-.245f:.094f;
        section.width=lower.width*ratio;
        section.depth=lower.depth*ratio;
        section.offset=lower.offset+V3{x*lower.width,0.f,z*lower.depth}*(1.f-ratio);
    };
    if (stepped) setBack(result[1],result[0],seed+8921u,false);
    setBack(result[2],result[1],seed+3089u,true);
    return result;
}

} // namespace relay::scenery
