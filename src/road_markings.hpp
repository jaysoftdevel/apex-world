#pragma once

#include <array>
#include <vector>

namespace relay {
class CityLayout;

struct ApproachMarkings {
    float crossing{},depth{},stop{},start{};
    float signalStation{},signalOffset{},signalHeight{},signalArm{};
    bool signalled{},alternate{},overnightFlash{},continues{};
    unsigned stage{},stageCount{2};
    bool suspended{},giveWay{};
    static constexpr float barWidth=.43f;
    std::array<unsigned,3> movements{}; // bit 0 left, bit 1 through, bit 2 right
};
std::vector<std::array<ApproachMarkings,2>> buildApproachMarkings(const CityLayout&);
bool markingAreaFits(const CityLayout&,unsigned street,float start,float end,float left,float right);
const ApproachMarkings& approachMarkings(const CityLayout&,unsigned street,bool first);

} // namespace relay
