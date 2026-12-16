#pragma once

#include "track.hpp"

#include <map>
#include <span>

namespace relay {
class CityLayout;

enum class RailStop : unsigned { Central, North, Airport, East, South, West, Count };
inline constexpr unsigned railStopCount=unsigned(RailStop::Count);

struct RailStation {
    std::string_view name;
    float distance{};
    V3 center{},forward{},entrance{},approach{};
};

struct RailPoint {
    V3 center;
    V3 forward,right;
    float distance{};
};

struct MetroTrain {
    unsigned id;
    float distance;
    bool reverse;
};

class Railway {
public:
    static constexpr double headway=300.,dwell=18.;
    static constexpr unsigned carriageCount=5;
    static constexpr float spacing=18.6f,trackOffset=5.1f,deckHalfWidth=7.8f,deckDepth=1.30f;
    static constexpr float vehicleWidth=2.96f,platformHalfLength=58.f;
    static constexpr float maximumGrade=.028f;
    static constexpr unsigned maximumTrains=16;
    struct Service {
        std::array<MetroTrain,maximumTrains> units{};
        unsigned count{};
        auto trains() const { return std::span(units).first(count); }
    };

    void build(const CityLayout&);
    const auto& stations() const { return stations_; }
    const auto& points() const { return points_; }
    const auto& mapLine() const { return mapLine_; }
    float length() const { return length_; }
    double period() const { return period_; }
    const RailStation* findStation(std::string_view name) const;
    RailPoint at(float distance) const;
    V3 trackPoint(float distance,bool reverse) const;
    bool reserves(V3 center,float radius=0.f) const;
    Service service(double seconds) const;
    double untilDeparture(RailStop,bool reverse,double seconds) const;

private:
    static int cell(float coordinate);
    std::array<RailStation,railStopCount> stations_{};
    std::vector<RailPoint> points_;
    std::vector<V3> mapLine_;
    std::map<std::pair<int,int>,std::vector<unsigned>> footprint_;
    rf::AABB bounds_{};
    float length_{};
    double period_{};
    unsigned trainsPerTrack_{};
    std::array<double,railStopCount> runTime_{};
    std::array<std::array<double,railStopCount>,2> arrivalTime_{};
};
}
