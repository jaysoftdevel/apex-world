#pragma once

#include "navigation.hpp"
#include <map>
#include <utility>

namespace relay {
struct WorldEvent {
    Venue venue;
    V3 position, forward;
};
enum class RoadsideKind { Sign, TrashBin, Bench, BusShelter, TrafficLight, StreetLight, Chevron, DistrictPost, DistrictPanel };
struct WorldObstacle {
    V3 position, halfExtent;
    float yaw{};
    unsigned roadsideSign=~0u;
    RoadsideKind roadsideKind=RoadsideKind::Sign;
    float pitch{};
    bool barrierMounted{};
    unsigned releasePanel=~0u;
};

class PromenadeGround {
public:
    struct Top { float height; V3 normal; bool sheltered{}; };
    void addQuad(V3 a,V3 b,V3 c,V3 d);
    void addStackedQuad(V3 a,V3 b,V3 c,V3 d,bool sheltered,float thickness=0.f);
    std::optional<Top> top(float x,float z) const;
    std::optional<Top> drivingTop(V3 p) const;
    const auto& triangles() const { return triangles_; }

private:
    enum class Deck { Promenade, OpenParking, CoveredParking };
    void addTriangle(V3 a,V3 b,V3 c,Deck deck);
    std::optional<Top> sample(float x,float z,std::optional<float> ceiling) const;
    std::vector<V3> triangles_;
    std::vector<Deck> decks_;
    std::map<std::pair<int,int>,std::vector<unsigned>> cells_;
};

class OpenWorld final : public TerrainSurface {
public:
    static constexpr float eventRadius=12.f;
    static constexpr float entrySpeed=6.f;

    OpenWorld();
    const Track& track(Venue venue) const { return tracks_[unsigned(venue)]; }
    const auto& events() const { return events_; }
    const WorldEvent& event(Venue venue) const { return events_[unsigned(venue)]; }
    const auto& waypoints() const { return waypoints_; }
    Waypoint facilityWaypoint(Facility) const;
    Waypoint facilityWaypoint(const GarageSite&) const;
    Waypoint fuelWaypoint(const FuelSite&) const;
    Waypoint mapWaypoint(V3 position,float tolerance) const;
    Waypoint roadWaypoint(V3 position) const;
    std::optional<std::pair<V3,V3>> travelArrival(const Waypoint&) const;
    Venue district(V3 position) const;
    std::optional<Venue> nearbyEvent(V3 position) const;
    std::pair<V3,V3> recoveryPoint(V3 position,V3 heading={}) const { return cityLayout().recoveryPoint(position,heading); }
    float elevation(float x,float z) const override { return cityLayout().elevation(x,z); }
    GroundSample ground(float x,float z,bool withNormal=false) const override { return cityLayout().ground(x,z,withNormal); }
    GroundSample tirePatch(V3 position,V3 forward,float radius,float tread) const override {
        return cityLayout().tirePatch(position,forward,radius,tread);
    }

private:
    std::vector<Track> tracks_;
    std::array<WorldEvent,venueCount> events_{};
    std::vector<Waypoint> waypoints_;
};
}
