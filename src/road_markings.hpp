#pragma once

#include <array>
#include <vector>

namespace relay {
class CityLayout;

struct ApproachMarkings {
    float crossing{},depth{},stop{},start{};
    float signalStation{},signalOffset{},signalHeight{},signalArm{};
    bool signalled{},alternate{},overnightFlash{},continues{};
};
std::vector<std::array<ApproachMarkings,2>> buildApproachMarkings(const CityLayout&);
bool markingAreaFits(const CityLayout&,unsigned street,float start,float end,float left,float right);
const ApproachMarkings& approachMarkings(const CityLayout&,unsigned street,bool first);

} // namespace relay
