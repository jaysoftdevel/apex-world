#pragma once

#include "geometry.hpp"

namespace relay::scenery {

enum Finish { Shoulder, Ground, White, Vermilion, Accent, Charcoal, Steel, Cement, Glass, Glow, Foliage,
              Stone, Roof, Paving, Tar, StandingWater, Fence, WeatheredMetal, Brick, Rubber, FoliageDark, WarmWindow,
              CoolWindow, AmberLamp, BlueLamp, MagentaLamp, Facade, RoadPaint, TowerBand, Bark, Cliff, HarborWater,
              FoundryKerb, FoundryPaving, FoundryStone,
              Stucco, CorrugatedMetal, RoofTile, Timber, TactilePaving, CastIron, MeadowGrass,
              DisplayGlass, ArchitecturalGlass, CurtainGlass, InteriorPlaster, InteriorWarm, InteriorCool, Siding, Lawn,
              WarmDiffuser, NeutralDiffuser, CoolDiffuser, FacadeBrick, FacadeHome, FacadeIndustrial, BridgeSteel,
              GuideBoard, AnodizedTrim, SignHousing, ShopLed, ShopLedAnnex, ShopLedQuay, ShopLedMarket, ShopLedArcade, ShopLedOrchard,
              AdLed, AdLedAnnex, AdLedQuay, CircuitApron,
              PromenadeFlags, PromenadeSetts, ParkGravel, RibbedTactile,
              MeadowSoil, OrchardSoil, ShoreSoil, BankGrass, OrchardLawn, GravelShoulder,
              PlaneBark, BirchBark, OrchardBark, HedgeLeaves,
              RedBrick, CreamBrick, BlueBrick, SootBrick, RusticatedStone, RibbedConcrete, BoardConcrete,
              LimeRender, PaintedCladding, BattenCladding, PressedSteel, OxidizedZinc, CopperPanel,
              TerracottaRoof, StandingSeamRoof, GravelRoof, MarineSteel, Galvanized, Boardwalk,
              SatinGlass, SpandrelGlass, InteriorTile, InteriorOak, InteriorLinen, InteriorBlind,
              InteriorWallpaper, InteriorAcoustic, InteriorStock, RetailPrint, OfficeFiles,
              FacadeCurtainA, FacadeCurtainB, FacadeBrickA, FacadeBrickB, FacadeHomeA, FacadeHomeB,
              FacadeIndustrialA, FacadeIndustrialB, LoungeRoom, KitchenRoom, ReadingRoom, StudioRoom,
              WorkRoom, StairRoom, ConferenceRoom, ServerRoom, CafeRoom, ConservatoryRoom, MusicRoom, LaundryRoom,
              CityAsphalt, CityWalk, TreeSprays, FuelDiffuser, SignWhite, SignBlack, SignYellow, RouteBlue,
              FineBark, FineCanopy, FineGrass, FlowerPetals, PrintedAd, PrintedAdAnnex, PrintedAdQuay,
              BillboardLed, BillboardLedAnnex, BillboardLedQuay,
              FacadeBlueSteel, FacadeBronzeLouvers, FacadeJadeSpandrel,
              FacadeTerracotta, FacadeLimestone, FacadeGlazedCeramic,
              FacadeCreamClapboard, FacadeSageShutters, FacadeLimeArch,
              FacadeZincClerestory, FacadeWarehouse, FacadePrecastRibbon,
              DarkLoungeRoom, DarkKitchenRoom, DarkReadingRoom, DarkStudioRoom, DarkWorkRoom, DarkStairRoom,
              DarkConferenceRoom, DarkServerRoom, DarkCafeRoom, DarkConservatoryRoom, DarkMusicRoom, DarkLaundryRoom,
              RoadRepair,
              FacadeSmokedMullion, FacadeOpalGlass, FacadeCopperFins, FacadeSilverRibbon, FacadeMidnightGlass,
              FacadePorcelainGrid, FacadeRedSandstone, FacadeBasaltAshlar, FacadeCreamGlazedBrick,
              FacadeFlutedLimestone, FacadeYellowStock, FacadeBlueFaience, FacadeCedarShingle, FacadePaintedBatten,
              FacadeIvoryRoughcast, FacadeBrickArch, FacadeSeafoamSiding, FacadeSlateHung, FacadeRibbedAluminum,
              FacadeWeatheringSteel, FacadeSawtoothClerestory, FacadeEnamelTrim, FacadeSplitfaceBlock, FacadeInsulatedPanel,
              MotorwayPaint, AirportTerrazzo, AirportWarmPanel, AirportCoolPanel, AirportCeiling, TouristBrown,
              MetroBallast, MetroRail, MetroConcrete, MetroTile, MetroSteel, MetroGlass, MetroLamp,
              EntryPlaque, YardPavers, YardCedar, YardMulch, BuildingPlinth, SuburbanShingles,
              BacklitSign, SignLightTrim,
              WorkshopBoard, WorkshopBoardAnnex, WorkshopPoster, WorkshopPosterAnnex, WorkshopMarquee,
              ViaductConcrete, CoatedGirder, TidalGranite, StorefrontCeramic, DrainGrating,
              RegattaCanvas, RunoffChannel, FlutedZinc, RoundaboutSetts,
              HonedConcrete, SilkSpandrel, ChampagneAlloy, PlazaTerrazzo,
              FacadeGlacier, FacadeViridian, FacadePearl, FacadeAurum,
              FacadeLoft, FacadeGallery, FacadePortico, FacadeModular,
              FacadeDepot, FacadeLarch, FacadeHeritage, FacadeArcade,
              HighwayCast, StreetInlay,
              LetterWhite, LetterCharcoal, LetterCastIron, LetterAmber, LetterWarm, LetterNeutral,
              LetterFuel, LetterSignWhite, LetterSignBlack, LetterSignYellow, LetterBacklitSign, Count };
inline constexpr std::array letterInks{White,Charcoal,CastIron,AmberLamp,WarmDiffuser,NeutralDiffuser,
    FuelDiffuser,SignWhite,SignBlack,SignYellow,BacklitSign};
static_assert(LetterWhite+letterInks.size()==Count);

constexpr unsigned letterSource(unsigned finish) {
    return finish<LetterWhite?finish:unsigned(letterInks[finish-LetterWhite]);
}
static_assert(LaundryRoom-LoungeRoom<16);
static_assert(DarkLaundryRoom-DarkLoungeRoom==LaundryRoom-LoungeRoom);

constexpr bool roadFinish(unsigned finish) {
    return finish==CityAsphalt || finish==RoadRepair || finish==RunoffChannel;
}
constexpr bool pavingFinish(unsigned finish) {
    return finish==PlazaTerrazzo || finish==CityWalk || finish==Shoulder || finish==Paving || finish==CircuitApron || finish==FoundryKerb ||
           finish==FoundryPaving || finish==TactilePaving || finish==StreetInlay || finish==CastIron || finish==GravelShoulder ||
           finish==Boardwalk || finish==YardPavers || finish==DrainGrating ||
           (finish>=PromenadeFlags && finish<=RibbedTactile);
}
constexpr bool facadeAtlas(unsigned finish) {
    return finish==Facade || finish==FacadeBrick || finish==FacadeHome || finish==FacadeIndustrial ||
           (finish>=FacadeCurtainA && finish<=FacadeIndustrialB) ||
           (finish>=FacadeBlueSteel && finish<=FacadePrecastRibbon) ||
           (finish>=FacadeSmokedMullion && finish<=FacadeInsulatedPanel) ||
           (finish>=FacadeGlacier && finish<=FacadeArcade);
}
constexpr bool windowLightFinish(unsigned finish,bool includeSimpleWindows) {
    return facadeAtlas(finish) || (finish>=LoungeRoom && finish<=LaundryRoom) ||
        (includeSimpleWindows && (finish==WarmWindow || finish==CoolWindow));
}
enum class FacadeGroup { Office, Masonry, Residential, Industrial, District };
struct FacadeMaterial { Finish finish; const char* texture; Finish cladding; };
inline constexpr std::array facadeMaterials{
    std::array{FacadeMaterial{Facade,"facade-hd-curtain-0",PaintedCladding},
        FacadeMaterial{FacadeCurtainA,"facade-hd-curtain-1",PressedSteel},
        FacadeMaterial{FacadeCurtainB,"facade-hd-curtain-2",CopperPanel},
        FacadeMaterial{FacadeBlueSteel,"facade-urban-blue-steel",PressedSteel},
        FacadeMaterial{FacadeBronzeLouvers,"facade-urban-bronze-louvers",CopperPanel},
        FacadeMaterial{FacadeJadeSpandrel,"facade-urban-jade-spandrel",OxidizedZinc},
        FacadeMaterial{FacadeSmokedMullion,"facade-urban-smoked-mullion",MarineSteel},
        FacadeMaterial{FacadeOpalGlass,"facade-urban-opal-glass",BoardConcrete},
        FacadeMaterial{FacadeCopperFins,"facade-urban-copper-fins",CopperPanel},
        FacadeMaterial{FacadeSilverRibbon,"facade-urban-silver-ribbon",Galvanized},
        FacadeMaterial{FacadeMidnightGlass,"facade-urban-midnight-glass",AnodizedTrim},
        FacadeMaterial{FacadePorcelainGrid,"facade-urban-porcelain-grid",LimeRender}},
    std::array{FacadeMaterial{FacadeBrick,"facade-hd-brick-0",RedBrick},
        FacadeMaterial{FacadeBrickA,"facade-hd-brick-1",CreamBrick},
        FacadeMaterial{FacadeBrickB,"facade-hd-brick-2",SootBrick},
        FacadeMaterial{FacadeTerracotta,"facade-urban-terracotta",RedBrick},
        FacadeMaterial{FacadeLimestone,"facade-urban-limestone",RusticatedStone},
        FacadeMaterial{FacadeGlazedCeramic,"facade-urban-glazed-ceramic",BlueBrick},
        FacadeMaterial{FacadeRedSandstone,"facade-urban-red-sandstone",RusticatedStone},
        FacadeMaterial{FacadeBasaltAshlar,"facade-urban-basalt-ashlar",SootBrick},
        FacadeMaterial{FacadeCreamGlazedBrick,"facade-urban-cream-glazed-brick",CreamBrick},
        FacadeMaterial{FacadeFlutedLimestone,"facade-urban-fluted-limestone",RibbedConcrete},
        FacadeMaterial{FacadeYellowStock,"facade-urban-yellow-stock",CreamBrick},
        FacadeMaterial{FacadeBlueFaience,"facade-urban-blue-faience",BlueBrick}},
    std::array{FacadeMaterial{FacadeHome,"facade-hd-home-0",Stucco},
        FacadeMaterial{FacadeHomeA,"facade-hd-home-1",Siding},
        FacadeMaterial{FacadeHomeB,"facade-hd-home-2",BattenCladding},
        FacadeMaterial{FacadeCreamClapboard,"facade-urban-cream-clapboard",PaintedCladding},
        FacadeMaterial{FacadeSageShutters,"facade-urban-sage-shutters",LimeRender},
        FacadeMaterial{FacadeLimeArch,"facade-urban-lime-arch",LimeRender},
        FacadeMaterial{FacadeCedarShingle,"facade-urban-cedar-shingle",Timber},
        FacadeMaterial{FacadePaintedBatten,"facade-urban-painted-batten",BattenCladding},
        FacadeMaterial{FacadeIvoryRoughcast,"facade-urban-ivory-roughcast",Stucco},
        FacadeMaterial{FacadeBrickArch,"facade-urban-brick-arch",RedBrick},
        FacadeMaterial{FacadeSeafoamSiding,"facade-urban-seafoam-siding",PaintedCladding},
        FacadeMaterial{FacadeSlateHung,"facade-urban-slate-hung",OxidizedZinc}},
    std::array{FacadeMaterial{FacadeIndustrial,"facade-hd-industrial-0",CorrugatedMetal},
        FacadeMaterial{FacadeIndustrialA,"facade-hd-industrial-1",PressedSteel},
        FacadeMaterial{FacadeIndustrialB,"facade-hd-industrial-2",BoardConcrete},
        FacadeMaterial{FacadeZincClerestory,"facade-urban-zinc-clerestory",OxidizedZinc},
        FacadeMaterial{FacadeWarehouse,"facade-urban-warehouse",CorrugatedMetal},
        FacadeMaterial{FacadePrecastRibbon,"facade-urban-precast-ribbon",BoardConcrete},
        FacadeMaterial{FacadeRibbedAluminum,"facade-urban-ribbed-aluminum",Galvanized},
        FacadeMaterial{FacadeWeatheringSteel,"facade-urban-weathering-steel",WeatheredMetal},
        FacadeMaterial{FacadeSawtoothClerestory,"facade-urban-sawtooth-clerestory",CorrugatedMetal},
        FacadeMaterial{FacadeEnamelTrim,"facade-urban-enamel-trim",PaintedCladding},
        FacadeMaterial{FacadeSplitfaceBlock,"facade-urban-splitface-block",RusticatedStone},
        FacadeMaterial{FacadeInsulatedPanel,"facade-urban-insulated-panel",PressedSteel}},
    std::array{FacadeMaterial{FacadeGlacier,"facade-core-glacier",SilkSpandrel},
        FacadeMaterial{FacadeViridian,"facade-core-viridian",SilkSpandrel},
        FacadeMaterial{FacadePearl,"facade-core-pearl",AnodizedTrim},
        FacadeMaterial{FacadeAurum,"facade-core-aurum",ChampagneAlloy},
        FacadeMaterial{FacadeLoft,"facade-core-loft",HonedConcrete},
        FacadeMaterial{FacadeGallery,"facade-core-gallery",HonedConcrete},
        FacadeMaterial{FacadePortico,"facade-core-portico",RibbedConcrete},
        FacadeMaterial{FacadeModular,"facade-core-modular",HonedConcrete},
        FacadeMaterial{FacadeDepot,"facade-core-depot",PressedSteel},
        FacadeMaterial{FacadeLarch,"facade-core-larch",BattenCladding},
        FacadeMaterial{FacadeHeritage,"facade-core-heritage",RedBrick},
        FacadeMaterial{FacadeArcade,"facade-core-arcade",ChampagneAlloy}},
};
static_assert([] {
    std::array<bool,Count> assigned{};
    for (const auto& group:facadeMaterials) for (const auto& facade:group) {
        if (!facadeAtlas(facade.finish) || assigned[facade.finish]) return false;
        assigned[facade.finish]=true;
    }
    for (unsigned index=0;index<Count;++index)
        if (assigned[index]!=facadeAtlas(index)) return false;
    return true;
}());

constexpr int facadeColumns(unsigned finish) { return finish>=FacadeBlueSteel?8:12; }
constexpr int facadeRows(unsigned finish) { return finish>=FacadeGlacier?8:finish>=FacadeBlueSteel?12:18; }

struct FacadeUV {
    int columns,rows;
    float x,y;
    FacadeUV(unsigned finish,unsigned seed,unsigned floor=0) :
        columns(facadeColumns(finish)),rows(facadeRows(finish)),
        x(float((seed^(seed>>11u))%unsigned(columns))),
        y(float((((seed>>5u)^(seed>>23u))+floor)%unsigned(rows))) {}
    float u(float bays=0.f) const { return (x+bays)/float(columns); }
    float v(float levels=0.f) const { return (y+levels)/float(rows); }
};

} // namespace relay::scenery
