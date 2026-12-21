#pragma once
#include "highway.hpp"

namespace relay {
struct MotorwayWarning {
    unsigned exitRamp,section,metres;
    float station,side;
    unsigned via=~0u; // Intermediate connector when the warning precedes a motorway's start.
};
struct MotorwayDistances {
    unsigned section;
    float station,side;
    std::array<unsigned,2> ramps;
    std::array<float,2> metres;
};
struct MotorwayEntryBoard {
    static constexpr float width=2.40f,height=1.32f;
    V3 support,center,normal;
};
std::optional<MotorwayEntryBoard> motorwayEntryBoard(const Highway&,unsigned section,float station);
bool atMotorwayEntry(const Highway&,unsigned host,float station,float side);
struct MotorwayLaneArrow {
    enum class Direction { Continue, Merge, Depart };
    unsigned section,lane;
    float station,side;
    Direction direction;
};
std::vector<MotorwayLaneArrow> motorwayLaneArrows(const Highway&);
float departureOpening(const HighwaySection&);
std::vector<MotorwayWarning> motorwayWarnings(const Highway&);
std::vector<MotorwayDistances> motorwayDistances(const Highway&);
} // namespace relay
