#pragma once

#include <frontier/math.hpp>
#include <array>
#include <optional>
#include <string_view>
#include <vector>

namespace relay {
using rf::Color;
using rf::V3;
using rf::Quat;
using rf::Mat4;

enum class Venue { Westbank, River, Orchard, Lakeside, DocklandsSprint, CrownSprint, SouthgateSprint,
    ExchangeCircuit, MeridianCircuit, QuaysideCircuit, QuarterMile, HalfMile, GlassportEndurance, OrchardEndurance,
    HighridgeCircuit, WhiteBarnSprint, GlasshouseCircuit, EastfieldSprint,
    GranaryEndurance, VineyardSprint, BeaconRidgeCircuit, MoorlandEndurance,
    CrownPasturesCircuit, HedgerowSprint, CopperHillEndurance, CharterFieldsSprint,
    MeadowgateCircuit, OldMillSprint, FenlandSprint, SlateHillsEndurance,
    BeltwayCircuit, CrossCitySprint, NorthSouthStaging,
    NorthfieldsInterchangeCircuit, MarketToMeadowSprint, BeltwayStaging,
    InnerBeltwayCircuit, NorthLinkSprint, HarborInterchangeCircuit, OrchardExchangeSprint,
    NorthwoodCircuit, SlateFieldClassic, GranaryEnduranceTrail, MillBrookCircuit, SouthGranarySprint, MoorGateSprint,
    RunwayTwelveSprint, RunwayThirtyDrag, TowerCircuit,
    NorthstarOval, NorthstarInfield, NorthstarSouth, NorthstarEast, NorthstarShore,
    NorthstarGP, NorthstarEndurance, Count };
inline constexpr unsigned venueCount=unsigned(Venue::Count);
inline constexpr bool northstarRace(Venue venue) {
    return venue>=Venue::NorthstarOval && venue<=Venue::NorthstarEndurance;
}
inline constexpr bool airportRace(Venue venue) {
    return venue==Venue::RunwayTwelveSprint || venue==Venue::RunwayThirtyDrag || venue==Venue::TowerCircuit;
}
enum class EventType { Circuit, Sprint, Drag, Endurance, Staging };
enum class Surface { Asphalt, Wet, Gravel, Earth, Concrete, Grass, Kerb, WetConcrete };
struct SurfaceSpec {
    float grip, rolling, loose, peakRatio, peakAngle, slidingGrip;
    std::string_view name;
};
const SurfaceSpec& surfaceSpec(Surface surface);

struct SurfaceContact {
    Surface surface=Surface::Asphalt;
    float grip=1.f, rolling=.015f, loose{}, peakRatio=.11f, peakAngle=.12f, slidingGrip=.78f;
    float waterDepth{}, roughness{}, compaction=1.f;
};
struct TrackInfo {
    std::string_view name, kind, condition, description;
    Color accent;
    unsigned laps;
    EventType type=EventType::Circuit;
    unsigned classes=0xFu;
    unsigned minimumClass=1u, maximumClass=20u;
};
const TrackInfo& trackInfo(Venue venue);

struct TrackPoint {
    V3 position, tangent, side;
    float s{}, curvature{};
};
struct Projection {
    float s{}, offset{}, distance{};
};
struct GroundSample {
    float height{};
    V3 normal{0,1,0};
    SurfaceContact material;
};
struct CourseTurn {
    float entry, apex, exit, curvature;
};
struct TurnAhead {
    float distance, curvature;
};

class TerrainSurface {
public:
    virtual ~TerrainSurface()=default;
    virtual float elevation(float x,float z) const=0;
    virtual float elevationAt(V3 p) const { return elevation(p.x,p.z); }
    virtual GroundSample ground(float x,float z,bool withNormal=false) const=0;
    virtual GroundSample tirePatch(V3 position,V3 forward,float radius,float tread) const=0;
};

class Track final : public TerrainSurface {
public:
    explicit Track(Venue venue);
    Venue venue() const { return venue_; }
    std::optional<unsigned> motorway() const { return motorway_; }
    bool mixedCourse() const {
        return venue_==Venue::NorthfieldsInterchangeCircuit || venue_==Venue::MarketToMeadowSprint ||
            venue_==Venue::HarborInterchangeCircuit || venue_==Venue::OrchardExchangeSprint;
    }
    bool closed() const { return trackInfo(venue_).type==EventType::Circuit || trackInfo(venue_).type==EventType::Endurance; }
    float length() const { return length_; }
    float halfWidth() const { return halfWidth_; }
    float edgeOffset() const { return halfWidth_+.72f; }
    int gateCount() const { return int(gates_.size()); }
    float gateDistance(int sequence) const;
    float gateHalfWidth(int sequence) const;
    float wrap(float s) const;
    float gap(float from, float to) const;
    TrackPoint at(float s) const;
    float curvatureAt(float s) const;
    V3 lane(float s, float offset, float raise = 0) const;
    float elevation(float x,float z) const override;
    Projection project(V3 position) const;
    GroundSample ground(float x, float z,bool withNormal=false) const override;
    GroundSample tirePatch(V3 position,V3 forward,float radius,float tread) const override;
    SurfaceContact surfaceAt(float s,float offset) const;
    std::optional<TurnAhead> nextTurn(float s,float range,bool reverse=false) const;
    const std::vector<TrackPoint>& points() const { return points_; }
    const std::vector<CourseTurn>& turns() const { return turns_; }
    rf::AABB bounds() const { return bounds_; }

private:
    void buildStreetCourse();
    void buildMotorwayCourse(unsigned);
    void buildMixedCourse();
    void buildAirportCourse();
    void buildNorthstarCourse();
    struct Interval { const TrackPoint& from; const TrackPoint& to; float position, fraction; };
    Interval interval(float s) const;
    Venue venue_;
    std::optional<unsigned> motorway_;
    struct Gate { float distance,halfWidth; };
    std::vector<Gate> gates_;
    float length_{}, halfWidth_{};
    std::vector<TrackPoint> points_;
    std::vector<CourseTurn> turns_;
    rf::AABB bounds_{};
    static constexpr float cellSize_ = 24.f;
    float cellX_{}, cellZ_{};
    int columns_{}, rows_{};
    struct CellSegment { unsigned index; float minimumSquared; };
    std::vector<std::vector<CellSegment>> cells_;
};
}
