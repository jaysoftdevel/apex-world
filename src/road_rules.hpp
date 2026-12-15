#pragma once

#include "track.hpp"

namespace relay {
class CityLayout;
struct HighwaySection;

unsigned streetSpeedLimitKph(const CityLayout&,V3 position);
unsigned motorwaySpeedLimitKph(const HighwaySection&);
}
