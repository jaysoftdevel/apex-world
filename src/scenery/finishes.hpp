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
              Count };
static_assert(LaundryRoom-LoungeRoom<16);
static_assert(DarkLaundryRoom-DarkLoungeRoom==LaundryRoom-LoungeRoom);

constexpr bool roadFinish(unsigned finish) {
    return finish==CityAsphalt || finish==RoadRepair;
}
constexpr bool pavingFinish(unsigned finish) {
    return finish==CityWalk || finish==Shoulder || finish==Paving || finish==CircuitApron || finish==FoundryKerb ||
           finish==FoundryPaving || finish==TactilePaving || finish==CastIron || finish==GravelShoulder ||
           finish==Boardwalk || (finish>=PromenadeFlags && finish<=RibbedTactile);
}
constexpr bool facadeAtlas(unsigned finish) {
    return finish==Facade || finish==FacadeBrick || finish==FacadeHome || finish==FacadeIndustrial ||
           (finish>=FacadeCurtainA && finish<=FacadeIndustrialB) ||
           (finish>=FacadeBlueSteel && finish<=FacadePrecastRibbon);
}
enum class FacadeGroup { Office, Masonry, Residential, Industrial };
struct FacadeMaterial { Finish finish; const char* texture; };
inline constexpr std::array facadeMaterials{
    std::array{FacadeMaterial{Facade,"facade-hd-curtain-0"},FacadeMaterial{FacadeCurtainA,"facade-hd-curtain-1"},
        FacadeMaterial{FacadeCurtainB,"facade-hd-curtain-2"},FacadeMaterial{FacadeBlueSteel,"facade-urban-blue-steel"},
        FacadeMaterial{FacadeBronzeLouvers,"facade-urban-bronze-louvers"},FacadeMaterial{FacadeJadeSpandrel,"facade-urban-jade-spandrel"}},
    std::array{FacadeMaterial{FacadeBrick,"facade-hd-brick-0"},FacadeMaterial{FacadeBrickA,"facade-hd-brick-1"},
        FacadeMaterial{FacadeBrickB,"facade-hd-brick-2"},FacadeMaterial{FacadeTerracotta,"facade-urban-terracotta"},
        FacadeMaterial{FacadeLimestone,"facade-urban-limestone"},FacadeMaterial{FacadeGlazedCeramic,"facade-urban-glazed-ceramic"}},
    std::array{FacadeMaterial{FacadeHome,"facade-hd-home-0"},FacadeMaterial{FacadeHomeA,"facade-hd-home-1"},
        FacadeMaterial{FacadeHomeB,"facade-hd-home-2"},FacadeMaterial{FacadeCreamClapboard,"facade-urban-cream-clapboard"},
        FacadeMaterial{FacadeSageShutters,"facade-urban-sage-shutters"},FacadeMaterial{FacadeLimeArch,"facade-urban-lime-arch"}},
    std::array{FacadeMaterial{FacadeIndustrial,"facade-hd-industrial-0"},FacadeMaterial{FacadeIndustrialA,"facade-hd-industrial-1"},
        FacadeMaterial{FacadeIndustrialB,"facade-hd-industrial-2"},FacadeMaterial{FacadeZincClerestory,"facade-urban-zinc-clerestory"},
        FacadeMaterial{FacadeWarehouse,"facade-urban-warehouse"},FacadeMaterial{FacadePrecastRibbon,"facade-urban-precast-ribbon"}},
};

constexpr int facadeColumns(unsigned finish) { return finish>=FacadeBlueSteel?8:12; }
constexpr int facadeRows(unsigned finish) { return finish>=FacadeBlueSteel?12:18; }

struct FacadeUV {
    int columns,rows;
    float x,y;
    FacadeUV(unsigned finish,unsigned horizontal,unsigned vertical) :
        columns(facadeColumns(finish)),rows(facadeRows(finish)),
        x(float(horizontal%unsigned(columns))),y(float(vertical%unsigned(rows))) {}
    float u(float bays=0.f) const { return (x+bays)/float(columns); }
    float v(float levels=0.f) const { return (y+levels)/float(rows); }
};

Finish facadeVariant(FacadeGroup group,unsigned seed);

} // namespace relay::scenery
