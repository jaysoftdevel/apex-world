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
float departureOpening(const HighwaySection&);
std::vector<MotorwayWarning> motorwayWarnings(const Highway&);
std::vector<MotorwayDistances> motorwayDistances(const Highway&);
} // namespace relay
