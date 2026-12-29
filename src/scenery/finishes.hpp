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
              HighwayCast, StreetInlay, BrushedAluminum,
              HearthRoom, GalleyRoom, LibraryRoom, DraftingRoom, ToolRoom,
              LiftRoom, Boardroom, NetworkRoom, BakeryRoom, OrchidRoom,
              StringsRoom, UtilityRoom, CinemaRoom, PantryRoom, StudyRoom,
              Newsroom, MachineRoom, LandingRoom, LectureRoom, ElectronicsRoom,
              EspressoRoom, NurseryRoom, MixingRoom, LaundromatRoom,
              DarkHearthRoom, DarkGalleyRoom, DarkLibraryRoom, DarkDraftingRoom,
              DarkToolRoom, DarkLiftRoom, DarkBoardroom, DarkNetworkRoom,
              DarkBakeryRoom, DarkOrchidRoom, DarkStringsRoom, DarkUtilityRoom,
              DarkCinemaRoom, DarkPantryRoom, DarkStudyRoom, DarkNewsroom,
              DarkMachineRoom, DarkLandingRoom, DarkLectureRoom, DarkElectronicsRoom,
              DarkEspressoRoom, DarkNurseryRoom, DarkMixingRoom, DarkLaundromatRoom,
              QuayStratus, QuayAurora, QuayTitanium, QuayArctic,
              QuayBrass, QuayMineral, QuayGraphite, QuayAlabaster,
              QuayGinger, QuayFogbank, QuayCarbon, QuayIvory,
              QuayMerlot, QuayBuff, QuayShale, QuayKiln,
              QuayOolite, QuayCeladon, QuayOxblood, QuayButter,
              QuayAsh, QuayTravertine, QuayChestnut, QuayLazuli,
              QuayWillow, QuayOatmeal, QuayTeak, QuayBlush,
              QuayMint, QuayWalnut, QuayBirch, QuayDovetail,
              QuayFlint, QuayMarsh, QuayHoney, QuayJuniper,
              QuayDockyard, QuayRailyard, QuaySilos, QuayIronworks,
              QuayWarehouse, QuayMill, QuayBoilerhouse, QuaySawmill,
              QuayTurbine, QuayWorkshop, QuayFreight, QuayFoundry,
              QuayIcefall, QuayEstuary, QuayNacre, QuayTopaz,
              QuayAtelier, QuayMuseum, QuayLoggia, QuayPavilion,
              QuayHangar, QuayAspen, QuayMerchant, QuayBazaar,
              DockPavers, HullPlate, FreightRibs, NorthEnamel, EastBasalt, SouthClay, WestAlloy,
              NeonMint, NeonRose, NeonCobalt, NeonHoney, PortEnamel, CanopyFabric,
              // Generated from the authored panes, before the lettering range.
              SecondFacade, LastSecondFacade=SecondFacade+119,
              SecondRoom, LastSecondRoom=SecondRoom+35,
              SecondDarkRoom, LastSecondDarkRoom=SecondDarkRoom+35,
              TunnelLed, LetterWhite, LetterCharcoal, LetterCastIron, LetterAmber, LetterWarm, LetterNeutral,
              LetterFuel, LetterSignWhite, LetterSignBlack, LetterSignYellow, LetterBacklitSign,
              LetterMint, LetterRose, LetterCobalt, LetterHoney, Count };
inline constexpr std::array letterInks{White,Charcoal,CastIron,AmberLamp,WarmDiffuser,NeutralDiffuser,
    FuelDiffuser,SignWhite,SignBlack,SignYellow,BacklitSign,NeonMint,NeonRose,NeonCobalt,NeonHoney};
constexpr Finish neon(unsigned key) { return Finish(unsigned(NeonMint)+key%4); }
constexpr bool neonInk(unsigned ink) { return ink>=NeonMint && ink<=NeonHoney; }
static_assert(LetterWhite+letterInks.size()==Count);

constexpr unsigned letterSource(unsigned finish) {
    return finish<LetterWhite?finish:unsigned(letterInks[finish-LetterWhite]);
}
// Keep the original finish numbers stable. The two additional suites follow
// the same family order, so a bay can reuse its matching 3D foreground props.
inline constexpr unsigned roomFamilyCount=LaundryRoom-LoungeRoom+1u;
inline constexpr unsigned authoredRooms=roomFamilyCount+(LaundromatRoom-HearthRoom+1u);
inline constexpr unsigned roomStyleCount=2u*authoredRooms;
static_assert(authoredRooms==3u*roomFamilyCount && authoredRooms==LastSecondRoom-SecondRoom+1u);
static_assert(DarkLaundryRoom-DarkLoungeRoom==LaundryRoom-LoungeRoom);
static_assert(DarkLaundromatRoom-DarkHearthRoom==LaundromatRoom-HearthRoom);
constexpr bool litRoomFinish(unsigned finish) {
    return (finish>=SecondRoom && finish<=LastSecondRoom) ||
           (finish>=LoungeRoom && finish<=LaundryRoom) || (finish>=HearthRoom && finish<=LaundromatRoom);
}
constexpr unsigned roomStyleIndex(Finish lit) {
    if (lit>=SecondRoom) return authoredRooms+unsigned(lit-SecondRoom);
    return lit<=LaundryRoom?unsigned(lit-LoungeRoom):roomFamilyCount+unsigned(lit-HearthRoom);
}
constexpr Finish roomBackdrop(unsigned index) {
    if (index>=authoredRooms) return Finish(SecondRoom+(index-authoredRooms));
    return index<roomFamilyCount?Finish(LoungeRoom+index):Finish(HearthRoom+(index-roomFamilyCount));
}
constexpr Finish roomFamily(Finish lit) {
    return Finish(LoungeRoom+roomStyleIndex(lit)%roomFamilyCount);
}
constexpr Finish darkRoomFinish(Finish lit) {
    if (lit>=SecondRoom) return Finish(SecondDarkRoom+(lit-SecondRoom));
    return lit<=LaundryRoom?Finish(DarkLoungeRoom+(lit-LoungeRoom)):Finish(DarkHearthRoom+(lit-HearthRoom));
}

constexpr bool roadFinish(unsigned finish) {
    return finish==CityAsphalt || finish==RoadRepair || finish==RunoffChannel;
}
constexpr bool pavingFinish(unsigned finish) {
    return finish==DockPavers || finish==PlazaTerrazzo || finish==CityWalk || finish==Shoulder || finish==Paving || finish==CircuitApron || finish==FoundryKerb ||
           finish==FoundryPaving || finish==TactilePaving || finish==StreetInlay || finish==CastIron || finish==GravelShoulder ||
           finish==Boardwalk || finish==YardPavers || finish==DrainGrating ||
           (finish>=PromenadeFlags && finish<=RibbedTactile);
}
// Both palettes share the same 12 district archetypes, including trim
// profiles. Every new sheet has an 8 by 8 layout and a pane mask in ORM.a.
inline constexpr unsigned facadePaletteWidth=12;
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
        FacadeMaterial{FacadePorcelainGrid,"facade-urban-porcelain-grid",LimeRender},
        FacadeMaterial{QuayStratus,"facade-quay-stratus",PaintedCladding},
        FacadeMaterial{QuayAurora,"facade-quay-aurora",PressedSteel},
        FacadeMaterial{QuayTitanium,"facade-quay-titanium",CopperPanel},
        FacadeMaterial{QuayArctic,"facade-quay-arctic",PressedSteel},
        FacadeMaterial{QuayBrass,"facade-quay-brass",CopperPanel},
        FacadeMaterial{QuayMineral,"facade-quay-mineral",OxidizedZinc},
        FacadeMaterial{QuayGraphite,"facade-quay-graphite",MarineSteel},
        FacadeMaterial{QuayAlabaster,"facade-quay-alabaster",BoardConcrete},
        FacadeMaterial{QuayGinger,"facade-quay-ginger",CopperPanel},
        FacadeMaterial{QuayFogbank,"facade-quay-fogbank",Galvanized},
        FacadeMaterial{QuayCarbon,"facade-quay-carbon",AnodizedTrim},
        FacadeMaterial{QuayIvory,"facade-quay-ivory",LimeRender}},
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
        FacadeMaterial{FacadeBlueFaience,"facade-urban-blue-faience",BlueBrick},
        FacadeMaterial{QuayMerlot,"facade-quay-merlot",RedBrick},
        FacadeMaterial{QuayBuff,"facade-quay-buff",CreamBrick},
        FacadeMaterial{QuayShale,"facade-quay-shale",SootBrick},
        FacadeMaterial{QuayKiln,"facade-quay-kiln",RedBrick},
        FacadeMaterial{QuayOolite,"facade-quay-oolite",RusticatedStone},
        FacadeMaterial{QuayCeladon,"facade-quay-celadon",BlueBrick},
        FacadeMaterial{QuayOxblood,"facade-quay-oxblood",RusticatedStone},
        FacadeMaterial{QuayButter,"facade-quay-butter",CreamBrick},
        FacadeMaterial{QuayAsh,"facade-quay-ash",RusticatedStone},
        FacadeMaterial{QuayTravertine,"facade-quay-travertine",RibbedConcrete},
        FacadeMaterial{QuayChestnut,"facade-quay-chestnut",RedBrick},
        FacadeMaterial{QuayLazuli,"facade-quay-lazuli",BlueBrick}},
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
        FacadeMaterial{FacadeSlateHung,"facade-urban-slate-hung",OxidizedZinc},
        FacadeMaterial{QuayWillow,"facade-quay-willow",Stucco},
        FacadeMaterial{QuayOatmeal,"facade-quay-oatmeal",Siding},
        FacadeMaterial{QuayTeak,"facade-quay-teak",BattenCladding},
        FacadeMaterial{QuayBlush,"facade-quay-blush",PaintedCladding},
        FacadeMaterial{QuayMint,"facade-quay-mint",LimeRender},
        FacadeMaterial{QuayWalnut,"facade-quay-walnut",LimeRender},
        FacadeMaterial{QuayBirch,"facade-quay-birch",Timber},
        FacadeMaterial{QuayDovetail,"facade-quay-dovetail",BattenCladding},
        FacadeMaterial{QuayFlint,"facade-quay-flint",Stucco},
        FacadeMaterial{QuayMarsh,"facade-quay-marsh",LimeRender},
        FacadeMaterial{QuayHoney,"facade-quay-honey",PaintedCladding},
        FacadeMaterial{QuayJuniper,"facade-quay-juniper",OxidizedZinc}},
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
        FacadeMaterial{FacadeInsulatedPanel,"facade-urban-insulated-panel",PressedSteel},
        FacadeMaterial{QuayDockyard,"facade-quay-dockyard",CorrugatedMetal},
        FacadeMaterial{QuayRailyard,"facade-quay-railyard",PressedSteel},
        FacadeMaterial{QuaySilos,"facade-quay-silos",BoardConcrete},
        FacadeMaterial{QuayIronworks,"facade-quay-ironworks",OxidizedZinc},
        FacadeMaterial{QuayWarehouse,"facade-quay-warehouse",CorrugatedMetal},
        FacadeMaterial{QuayMill,"facade-quay-mill",BoardConcrete},
        FacadeMaterial{QuayBoilerhouse,"facade-quay-boilerhouse",Galvanized},
        FacadeMaterial{QuaySawmill,"facade-quay-sawmill",WeatheredMetal},
        FacadeMaterial{QuayTurbine,"facade-quay-turbine",CorrugatedMetal},
        FacadeMaterial{QuayWorkshop,"facade-quay-workshop",PaintedCladding},
        FacadeMaterial{QuayFreight,"facade-quay-freight",RusticatedStone},
        FacadeMaterial{QuayFoundry,"facade-quay-foundry",PressedSteel}},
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
        FacadeMaterial{FacadeArcade,"facade-core-arcade",ChampagneAlloy},
        FacadeMaterial{QuayIcefall,"facade-quay-icefall",SilkSpandrel},
        FacadeMaterial{QuayEstuary,"facade-quay-estuary",SilkSpandrel},
        FacadeMaterial{QuayNacre,"facade-quay-nacre",AnodizedTrim},
        FacadeMaterial{QuayTopaz,"facade-quay-topaz",ChampagneAlloy},
        FacadeMaterial{QuayAtelier,"facade-quay-atelier",HonedConcrete},
        FacadeMaterial{QuayMuseum,"facade-quay-museum",HonedConcrete},
        FacadeMaterial{QuayLoggia,"facade-quay-loggia",RibbedConcrete},
        FacadeMaterial{QuayPavilion,"facade-quay-pavilion",HonedConcrete},
        FacadeMaterial{QuayHangar,"facade-quay-hangar",PressedSteel},
        FacadeMaterial{QuayAspen,"facade-quay-aspen",BattenCladding},
        FacadeMaterial{QuayMerchant,"facade-quay-merchant",RedBrick},
        FacadeMaterial{QuayBazaar,"facade-quay-bazaar",ChampagneAlloy}},
};
static_assert(facadeMaterials.front().size()==2u*facadePaletteWidth);
inline constexpr auto facadeSources=[] {
    std::array<Finish,LastSecondFacade-SecondFacade+1> sources{};
    unsigned index=0;
    for (const auto& group:facadeMaterials)
        for (const auto& facade:group) sources[index++]=facade.finish;
    return sources;
}();
static_assert(facadeSources.size()==facadeMaterials.size()*facadeMaterials.front().size());
inline constexpr auto secondFacades=[] {
    std::array<Finish,Count> second{};
    for (unsigned i=0;i<facadeSources.size();++i)
        second[facadeSources[i]]=Finish(SecondFacade+i);
    return second;
}();
constexpr bool secondFacade(unsigned finish) {
    return finish>=SecondFacade && finish<=LastSecondFacade;
}
constexpr Finish sourceFacade(unsigned finish) {
    return secondFacade(finish)?facadeSources[finish-SecondFacade]:Finish(finish);
}
constexpr bool quayFacade(unsigned finish) {
    finish=sourceFacade(finish);
    return finish>=QuayStratus && finish<=QuayBazaar;
}
constexpr Finish districtProfile(Finish finish) {
    finish=sourceFacade(finish);
    return finish>=QuayIcefall && finish<=QuayBazaar?
        Finish(FacadeGlacier+(finish-QuayIcefall)):finish;
}
constexpr bool glazedFacade(Finish finish) {
    const auto profile=districtProfile(finish);
    return profile>=FacadeGlacier && profile<=FacadeAurum;
}
constexpr bool facadeAtlas(unsigned finish) {
    return secondFacade(finish) || finish==Facade || finish==FacadeBrick || finish==FacadeHome || finish==FacadeIndustrial ||
           (finish>=FacadeCurtainA && finish<=FacadeIndustrialB) ||
           (finish>=FacadeBlueSteel && finish<=FacadePrecastRibbon) ||
           (finish>=FacadeSmokedMullion && finish<=FacadeInsulatedPanel) ||
           (finish>=FacadeGlacier && finish<=FacadeArcade) || quayFacade(finish);
}
constexpr bool windowLightFinish(unsigned finish,bool includeSimpleWindows) {
    return facadeAtlas(finish) || litRoomFinish(finish) ||
        (includeSimpleWindows && (finish==WarmWindow || finish==CoolWindow));
}
static_assert([] {
    std::array<bool,Count> assigned{};
    for (const auto& group:facadeMaterials) for (const auto& facade:group) {
        if (!facadeAtlas(facade.finish) || assigned[facade.finish]) return false;
        const Finish second=secondFacades[facade.finish];
        if (!secondFacade(second) || assigned[second] || sourceFacade(second)!=facade.finish) return false;
        assigned[facade.finish]=assigned[second]=true;
    }
    for (unsigned index=0;index<Count;++index)
        if (assigned[index]!=facadeAtlas(index)) return false;
    return true;
}());

constexpr int facadeColumns(unsigned finish) { return sourceFacade(finish)>=FacadeBlueSteel?8:12; }
constexpr int facadeRows(unsigned finish) { return sourceFacade(finish)>=FacadeGlacier?8:sourceFacade(finish)>=FacadeBlueSteel?12:18; }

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
