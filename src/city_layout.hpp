#pragma once

#include "track.hpp"
#include "airport.hpp"
#include "highway.hpp"
#include "road_markings.hpp"
#include "railway.hpp"
#include <span>
#include <utility>

namespace relay {

enum class StreetKind { Local, Avenue, Orchard, Bridge, Drag };
enum class CircuitSection { None, PaddockStraight, BankedBend };
enum class LandUse { Meadow, City, Civic, Orchard, Airport };
inline constexpr unsigned foundryWestJunction=5;

struct CityJunction {
    V3 position;
    float radius{}, sidewalk{};
    std::vector<unsigned> streets;
    bool motorwayFork{};
    float islandRadius{}; // Raised kerb. The flush block apron is outside this radius.
    float ringDivider() const {
        // Keep 3.9 m per running lane beyond the block apron and its yellow edge.
        const float inner=islandRadius+1.20f;
        return islandRadius>0.f && radius-inner>=7.8f?(radius+inner)*.5f:0.f;
    }
    float circulatingRadius(int lane=0) const {
        const float split=ringDivider();
        if (split>0.f && lane) return split+float(lane)*(radius-split)*.5f;
        return (radius+islandRadius+.30f)*.5f;
    }
    // A racing line uses the full width. Public traffic follows an inner
    // (-1) or outer (+1) lane when there is a marked divider.
    std::vector<V3> circulation(V3 entry,V3 exit,int lane=0) const;
};

struct StreetProjection { float along{}, offset{}; };

struct CityStreet {
    static constexpr float curbRise=.107f,curbRampWidth=.72f;
    static constexpr float circuitKerbWidth=.92f;
    std::array<unsigned,2> junctions;
    std::string_view name;
    V3 start, direction, side;
    float length, halfWidth, sidewalk;
    StreetKind kind;
    unsigned poolBegin{}, poolEnd{};
    float chord{}, curveStart{}, curveSpan{}, bow{}, meander{};
    std::vector<float> curveStations;
    CircuitSection circuit=CircuitSection::None;
    int rampDirection{}; // Positive is away from the city junction, negative is toward it.
    bool outskirts{};
    bool plannedNeighborhood{};
    enum class AirportAccess { Public, Freight, Closed };
    bool airportAccess{},airportExpress{};
    bool dividedParkway() const { return airportExpress; }
    AirportAccess access=AirportAccess::Public;
    V3 circle{};
    float circleRadius{},circleBearing{};
    float approachSlope{},departureSlope{};
    int oneWay{};
    signed char northstarDirection{}; // Signed route to the circuit along a two-way street.

    unsigned char tunnel{}; // One-based index into tunnels::routes, zero for open roads.
    V3 at(float distance,float offset=0.f) const;
    V3 tangent(float distance) const;
    V3 lateral(float distance) const;
    StreetProjection project(V3 position) const;
    void bend(float startTrim,float endTrim,float sweep,float sBend);
    void align(V3 from,V3 to);
    float circuitWeight(float along) const;
    float vergeWidth(float along,float offset) const;
    bool curved() const { return circleRadius>0.f || !curveStations.empty(); }
    int travelDirection() const { return circleRadius>0.f?1:rampDirection?rampDirection:oneWay; }

    unsigned lanesPerDirection() const {
        if (kind==StreetKind::Avenue) return halfWidth>=13.35f?3u:2u;
        return kind==StreetKind::Bridge?2u:1u;
    }

    float laneWidth() const {
        // Two-way local streets have a centre stripe and no edge line or
        // parking strip. Each usable lane runs all the way to its kerb.
        // Share this spacing with navigation, turn arcs and passing checks.
        if (kind==StreetKind::Local && !travelDirection()) return halfWidth;
        if (kind==StreetKind::Drag) return 3.56f; // See streetLaneMarkings.
        return rampDirection?Highway::rampLaneWidth:std::min(3.65f,(halfWidth-2.7f)/float(lanesPerDirection()));
    }
    // Positive offsets are screen-right for travel from junctions[0] to junctions[1].
    float laneCenter(bool forward,unsigned laneFromCenter) const {
        if (travelDirection()) return 0.f;
        return (forward?1.f:-1.f)*(float(std::min(laneFromCenter,lanesPerDirection()-1))+.5f)*laneWidth();
    }
    V3 heading(float station,bool forward) const {
        const auto directionAtStation=tangent(station);
        return rf::normalized({directionAtStation.x,0.f,directionAtStation.z})*(forward?1.f:-1.f);
    }

private:
    void sampleCurve();
    float chordAt(float along) const;
    float alongAt(float chordPosition) const;
    std::array<float,3> curve(float chordPosition) const;
};

struct RiverStation { V3 position; float halfWidth; V3 bankNormal{}; };
struct CityPool {
    V3 position, forward, side;
    float length,width,depth,shoreSkew{};

    float rim(float along,float across) const {
        const float third=along*(along*along-3.f*across*across);
        const float second=2.f*along*across;
        return .88f+.067f*third*shoreSkew+.039f*(2.f*along*along-1.f)+.021f*second;
    }

    float basin(float radius) const {
        const float filled=std::max(0.f,1.f-radius*radius);
        return filled*filled;
    }
};

struct MotorwayApproach {
    unsigned street, trunk;
    float mergeAt, side;
    bool entrance;
    unsigned interchange;
    bool appendedBeltway{};
};

struct RoadPoint {
    unsigned street{};
    float along{};
};

enum class DestinationKind {
    MemorialArch, FoundersColumn, BeaconTower, TreatyPavilion, Hotel, Mall, Airport,
    Observatory, Windmill, RailViaduct, WaterTower, RailStation, MotorPark, RidgeSign, Store, Supermarket, Port, Stadium, Salvage
};
constexpr bool outerLandmark(DestinationKind kind) {
    return kind>=DestinationKind::Observatory && kind<=DestinationKind::WaterTower;
}

struct CityDestination {
    std::string_view name;
    DestinationKind kind;
    RoadPoint approach;
    V3 front, outward, right;
    float halfWidth, depth, apron, streetSide;
    unsigned design;

    V3 at(float x,float z) const { return front+right*x+outward*z; }
    bool retail() const { return kind==DestinationKind::Store || kind==DestinationKind::Supermarket; }
    bool commercial() const { return kind==DestinationKind::Hotel || kind==DestinationKind::Mall || retail(); }
    float throatOffset() const { return kind==DestinationKind::Hotel?17.f:25.5f; }
    V3 entrance() const { return commercial()?at(throatOffset(),-1.f):at(0.f,-2.5f); }
    bool occupies(V3,float margin=0.f) const;
    float laneEdge(V3) const;
    float pavingWeight(V3) const;
    float gradingWeight(V3) const;
};

struct CityPaving {
    static constexpr float tileAlong=2.60f,tileAcross=1.60f;
    float road{}, verge{}, kerb{}, elevation{};
    StreetKind kind=StreetKind::Local;
    bool driveway{}, circuit{};
    const CityStreet* street{};
    const CityJunction* junction{};
    V3 sidewalkUV(V3 position,V3 reference) const;
};

enum class Facility { Tuning, BodyWorks, Repair, MotorExchange, SelectMotors, GrandTouring, Signature, Safehouse, Count };
enum class DealerTier { Budget, Mainstream, Premium, Exotic };
enum class WorkshopBranch {
    Foundry, BeaconHill, Highridge, Glasshouse, VineFarm,
    Canal, SlateEnd, Northwood, EastMill, FenCross,
    Harbor, Moorland, HollowEnd, Granary, WestMarsh,
    CedarPass, Summit, OrchardGrove, NorthShore, Count
};
struct GarageSite {
    static constexpr std::string_view name="Foundry Garage";
    static constexpr std::string_view bodyShopName="Canal Body Works";
    static constexpr std::string_view repairName="Harbor Auto Repair";
    static constexpr std::string_view exchangeName="Westbank Motor Exchange";
    static constexpr std::string_view selectName="Meridian Select Motors";
    static constexpr std::string_view grandName="Eastbank Grand Touring";
    static constexpr std::string_view signatureName="Glassport Signature";
    static constexpr std::string_view safehouseName="Moorland Safehouse";
    static constexpr float halfWidth=9.05f, depth=17.8f, doorHalfWidth=3.45f, entrySpeed=1.4f;
    static constexpr float homeLotHalfWidth=12.8f,homeLotDepth=12.05f;
    static constexpr float homeGarageHalfWidth=3.45f,homeGarageDepth=11.6f,homeGarageOpening=2.35f;
    static constexpr float cottageX=8.45f,cottageZ=-6.22f,cottageHalfWidth=4.f,cottageHalfDepth=4.8f;
    RoadPoint approach;
    V3 door, outward, right;
    float streetSide{}, apron{};
    Facility kind=Facility::Tuning;
    std::string_view branch{};
    WorkshopBranch architecture=WorkshopBranch::Count;

    std::string_view label() const {
        if (!branch.empty()) return branch;
        return std::array{name,bodyShopName,repairName,exchangeName,selectName,grandName,signatureName,safehouseName}[unsigned(kind)];
    }
    bool dealer() const { return kind>=Facility::MotorExchange && kind<=Facility::Signature; }
    DealerTier tier() const { return DealerTier(unsigned(kind)-unsigned(Facility::MotorExchange)); }
    bool residence() const { return kind==Facility::Safehouse; }
    WorkshopBranch workshopBranch() const {
        if (architecture!=WorkshopBranch::Count) return architecture;
        if (kind==Facility::Tuning) return WorkshopBranch::Foundry;
        if (kind==Facility::BodyWorks) return WorkshopBranch::Canal;
        if (kind==Facility::Repair) return WorkshopBranch::Harbor;
        return WorkshopBranch::Count;
    }
    const std::pair<float,float>& workshopFootprint() const {
        static constexpr std::array<std::pair<float,float>,unsigned(WorkshopBranch::Count)+1u> sizes{{
            {9.05f,17.8f},{7.55f,13.40f},{8.64f,17.10f},{8.95f,17.65f},{6.80f,14.45f},
            {8.75f,17.50f},{7.55f,15.10f},{8.05f,16.0f},{9.02f,17.85f},{6.95f,13.25f},
            {8.35f,16.75f},{7.15f,13.95f},{7.84f,16.55f},{7.64f,17.3f},{6.70f,13.35f},
            {8.15f,15.95f},{7.90f,16.10f},{9.02f,17.74f},{8.79f,17.34f},
            {halfWidth,depth}
        }};
        return sizes[unsigned(workshopBranch())];
    }
    float buildingHalfWidth() const { return residence()?homeLotHalfWidth:dealer()?
        std::array{6.5f,8.35f,9.75f,11.80f}[unsigned(tier())]:workshopFootprint().first; }
    float buildingDepth() const { return residence()?homeLotDepth:dealer()?
        std::array{11.8f,15.f,17.4f,20.2f}[unsigned(tier())]:workshopFootprint().second; }
    float entranceHalfWidth() const { return residence()?homeGarageOpening:doorHalfWidth; }
    V3 at(float x,float z) const { return door+right*x+outward*z; }
    V3 stall() const { return at(0.f,-7.6f); }
    bool parked(V3 position) const;
    bool occupies(V3 position,float margin=0.f) const;
    float pavingWeight(V3 position) const;
};

struct FuelSite {
    static constexpr float halfWidth=23.7f, depth=28.f, entranceHalfWidth=5.05f, entrySpeed=.45f;
    static constexpr float entranceOffset=17.25f, laneDepth=11.55f, aisleOffset=3.75f, padRadius=1.53f, laneHalfWidth=2.85f;
    static constexpr float shopWidth=18.f, shopDepth=7.1f, shopZ=-23.43f;
    static constexpr unsigned pumpCount=4, preferredPump=0;
    std::string_view name;
    RoadPoint approach, departure;
    V3 forecourt, outward, right;
    float streetSide{}, apron{};
    unsigned centsPerLitre{};

    V3 at(float x,float z) const { return forecourt+right*x+outward*z; }
    V3 mouth(bool exit) const { return at(exit?-entranceOffset:entranceOffset,0.f); }
    static constexpr float pumpX(unsigned pump) { return pump%2==0?4.4f:-4.4f; }
    static constexpr float aisleSide(unsigned pump) { return pump<2?1.f:-1.f; }
    static constexpr float laneZ(unsigned pump) { return -laneDepth+aisleSide(pump)*aisleOffset; }
    V3 bay(unsigned pump=preferredPump) const { return at(pumpX(pump),laneZ(pump)); }
    V3 heading() const { return right*-1.f; }
    float throatHalfWidth(float out) const;
    float laneEdge(V3) const;
    std::array<V3,11> lanePath(bool exit,unsigned pump=preferredPump) const;
    unsigned closestPump(V3) const;
    bool parked(V3,unsigned pump) const;
    bool parked(V3 p) const { return parked(p,closestPump(p)); }
    bool occupies(V3,float margin=0.f) const;
    float pavingWeight(V3) const;
};

class CityLayout final : public TerrainSurface {
public:
    static constexpr unsigned previousGarageCount=20,previousFuelCount=18;
    static constexpr unsigned originalFuelCount=4,publishedFuelCount=12;
    static constexpr float waterLevel=-1.72f;

    CityLayout();
    const auto& streets() const { return streets_; }
    std::span<const CityStreet> frontageStreets() const { return std::span(streets_).subspan(frontageStreetBegin_,frontageStreetEnd_-frontageStreetBegin_); }
    const auto& junctions() const { return junctions_; }
    const ApproachMarkings& roadMarkings(unsigned street,bool first) const { return roadMarkings_[street][first?0:1]; }
    const auto& river() const { return river_; }
    RoadPoint airportArrival() const { return airportArrival_; }
    unsigned airportEventLane() const { return airportEventLane_; }
    // This opening's section is an at-grade M3 street index.
    const HighwayMedianOpening& airportMedianOpening() const { return airportMedianOpening_; }
    V3 riverBank(std::size_t station,float side) const {
        const auto& row=river_[station];
        return row.position+row.bankNormal*(side*row.halfWidth);
    }
    const auto& lake() const { return lake_; }
    const auto& pools() const { return pools_; }
    const auto& motorwayApproaches() const { return motorwayApproaches_; }
    const auto& bounds() const { return bounds_; }
    const auto& roundabouts() const { return roundabouts_; }
    const auto& streetBounds() const { return streetBounds_; }
    const Highway& highway() const { return highway_; }
    const Railway& railway() const { return railway_; }
    const auto& garages() const { return garages_; }
    const GarageSite& facility(Facility kind) const { return garages_[unsigned(kind)]; }
    const GarageSite& garage() const { return facility(Facility::Tuning); }
    const GarageSite& bodyShop() const { return facility(Facility::BodyWorks); }
    const GarageSite& repairShop() const { return facility(Facility::Repair); }
    const GarageSite& nearestRepair(V3 position) const;
    const GarageSite* parkedGarage(V3 position) const;
    bool occupiesGarage(V3 position,float margin=0.f) const;
    const auto& fuelSites() const { return fuelSites_; }
    const FuelSite* nearbyFuel(V3 position) const;
    bool occupiesService(V3 position,float margin=0.f) const;
    const auto& destinationSites() const { return destinations_; }
    std::span<const unsigned> route(Venue venue) const;
    const CityStreet& streetBetween(unsigned a,unsigned b) const;
    LandUse landUse(V3 position) const;
    float urbanDensity(V3 position) const;
    bool insideBeltway(V3 position) const;

    float streetElevation(const CityStreet&,float distance,float offset) const;
    float waterDistance(float x,float z) const;
    bool waterAt(float x,float z) const;
    std::optional<float> waterCrossing(float x,float z) const;
    float landElevation(float x,float z) const;
    float roadClearance(V3 position) const;
    float islandClearance(V3 position) const;
    float sidewalkClearance(V3 position) const;
    CityPaving paving(float x,float z) const;
    RoadPoint nearestRoad(V3 position,bool publicOnly=false) const;
    V3 roadPosition(RoadPoint point) const;
    std::pair<V3,V3> recoveryPoint(V3 position,V3 preferredHeading={}) const;
    std::pair<V3,V3> closestStreetRecovery(V3 position,V3 preferredHeading={}) const;
    bool markingFits(unsigned street,V3 position) const;
    float elevation(float x,float z) const override;
    GroundSample ground(float x,float z,bool withNormal=false) const override;
    GroundSample tirePatch(V3 position,V3 forward,float radius,float tread) const override;

private:
    static constexpr float cellSize=56.f;
    static constexpr rf::AABB bounds_{{-4536.f,-14.f,-4536.f},{4536.f,285.f,4536.f}};
    static constexpr int columns=int((bounds_.hi.x-bounds_.lo.x)/cellSize)+1;
    static constexpr int rows=int((bounds_.hi.z-bounds_.lo.z)/cellSize)+1;
    rf::AABB streetBounds_{};

    struct Cell { std::vector<unsigned> roads, junctions, riverSpans, garages, fuel,destinations; };
    struct GroundLocation {
        const CityStreet* street{};
        const CityJunction* junction{};
        float along{}, offset{}, edge=100.f;

        float sidewalk() const { return street?street->vergeWidth(along,offset):junction?junction->sidewalk:2.25f; }
    };
    struct Zone {
        std::vector<V3> points;
        rf::AABB bounds;
        bool contains(V3 position) const;
    };
    int cellIndex(float x,float z) const;
    template<class Add> void index(V3 a,V3 b,float padding,Add add);
    unsigned addStreet(unsigned from,unsigned to,std::string_view name,StreetKind kind,float width,
        float sidewalk,int rampDirection,bool outskirts,bool plannedNeighborhood=false);
    void indexJunction(unsigned id);
    void indexStreet(unsigned id);
    bool streetLinkClear(V3 from,V3 to,unsigned attachment=~0u,float verge=10.f,unsigned arrival=~0u) const;
    void extendStreetNetwork(std::span<const std::vector<V3>> rampRunways);
    unsigned addRuralRoads();
    void addAirportRoads(unsigned ashFord);
    void addAirportTurnarounds();
    void planIntersections();
    void addAirportInterchange();
    void addHighlandRoads();
    void formPortDistrict();
    struct Slip {
        std::string_view name;
        unsigned junction;
        V3 foot;
        float merge,side;
        bool entering;
        unsigned interchange;
        unsigned regionalRoute{};
    };
    void addBeltwaySlip(const Slip&);
    void addBeltwayInterchanges();
    void buildRiver();
    std::span<const unsigned> riverSpans(float x,float z) const;
    void addSuburbanStreets();
    void addFrontageStreets();
    void addMotorwayApproaches(std::vector<std::vector<V3>>& rampRunways,bool afterInfill);
    GroundLocation locate(float x,float z,bool includeSidewalk=false,float* pavedEdge=nullptr) const;
    void placeFuelSites();
    void placeRegionalServices(bool outer);
    void placeOuterFuelStops();
    void placeDestinations(bool retail);
    void indexGarage(unsigned id);
    void indexFuel(unsigned id);
    const Cell* serviceCell(V3 point) const;
    float fuelLaneEdge(V3) const;
    float destinationLaneEdge(V3) const;
    float drivewayWeight(V3 position) const;
    float sampleHeight(const GroundLocation&,float x,float z) const;
    SurfaceContact contact(const GroundLocation&,float x,float z) const;
    float poolDepth(const GroundLocation&,float x,float z) const;

    std::vector<CityJunction> junctions_;
    std::vector<CityStreet> streets_;
    std::vector<std::array<ApproachMarkings,2>> roadMarkings_;
    unsigned frontageStreetBegin_{},frontageStreetEnd_{};
    RoadPoint airportArrival_{};
    unsigned airportEventLane_{};
    std::vector<std::pair<V3,float>> roundabouts_;
    unsigned airportParkwayEnd_{};
    HighwayMedianOpening airportMedianOpening_{};
    struct RiverReach {
        std::vector<unsigned> spans;
        float west{},east{};
    };
    std::array<RiverReach,2> outerRiver_;
    std::vector<RiverStation> river_;
    std::vector<V3> lake_;
    std::vector<CityPool> pools_;
    std::vector<MotorwayApproach> motorwayApproaches_;
    Highway highway_;
    Railway railway_;
    std::vector<GarageSite> garages_;
    std::vector<FuelSite> fuelSites_=std::vector<FuelSite>(originalFuelCount);
    std::vector<CityDestination> destinations_;
    Zone civicSquare_, orchards_, eastFields_;
    rf::AABB metropolitanBounds_{};
    std::array<std::vector<unsigned>,rows> beltwayEdges_;
    std::vector<Cell> cells_;
    std::array<unsigned,7> granaryCourse_{};
    bool portGraded_{};
};

const CityLayout& cityLayout();
}
