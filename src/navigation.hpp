#pragma once

#include "city_layout.hpp"

namespace relay {
inline constexpr Color routeColor{.29f,.86f,1.f,1.f};
struct Waypoint {
    std::string_view name;
    RoadPoint road;
    V3 position;
    bool garage{}, fuel{};
    std::optional<Facility> facility{};
    std::optional<Venue> event{};
    bool ramp{};
    std::optional<DestinationKind> destination{};
    std::optional<MotorwayPoint> motorway{};
    // Signed direction along the street for a through checkpoint. Ordinary pins are unrestricted.
    int arrivalDirection{};
};

// Distances along the directed road network, including driveway access.
std::vector<float> routeDistances(const CityLayout&,V3 player,std::span<const Waypoint>);

struct RouteCue {
    V3 incoming, outgoing;
    float distance{};
    bool turn{};
};
struct RouteMark {
    V3 position, heading;
    float distance{};
};

struct HighwayEntranceDirection {
    unsigned branch, entrance;
    float distance{}; // From the approaching driver's next junction to the ramp mouth.
};

// For each street, entry [0] approaches junctions[0] and entry [1] approaches junctions[1].
std::vector<std::array<std::optional<HighwayEntranceDirection>,2>> highwayEntranceDirections(const CityLayout&);
std::vector<V3> motorwayRacePath(const CityLayout&,unsigned entrance,unsigned exit,bool loop);

class Navigation {
public:
    static constexpr float projectionRange=270.f;
    void select(const CityLayout&,V3 player,Waypoint);
    void clear();
    void update(const CityLayout&,V3 player);
    const auto& target() const { return target_; }
    std::span<const V3> path() const { return std::span(path_).subspan(segment_); }
    std::span<const V3> plannedPath() const { return path_; }
    std::span<const float> stations() const { return stations_; }
    std::span<const RouteMark> marks() const { return marks_; }
    uint64_t revision() const { return revision_; }
    float remaining() const { return remaining_; }
    float progress() const { return station_; }
    bool arrived() const { return arrived_; }
    bool unavailable() const { return failedPlanAt_.has_value(); }
    RouteCue cue() const;

private:
    std::optional<Waypoint> target_;
    std::vector<V3> path_;
    std::vector<float> stations_;
    std::vector<RouteMark> marks_;
    V3 lastPosition_{};
    std::optional<V3> failedPlanAt_;
    std::size_t segment_{};
    float station_{},remaining_{};
    bool arrived_{};
    uint64_t revision_{};
    bool follow(V3 player,float movement);
    void clearPath();
};
}
