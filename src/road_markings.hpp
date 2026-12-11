#pragma once

namespace relay {
class CityLayout;

struct ApproachMarkings {
    float crossing{},depth{},stop{},start{};
    bool signalled{},alternate{};
};
bool markingAreaFits(const CityLayout&,unsigned street,float start,float end,float left,float right);
ApproachMarkings approachMarkings(const CityLayout&,unsigned street,bool first);

} // namespace relay
