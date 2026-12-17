#pragma once

namespace relay {
class CityLayout;
namespace scenery {
struct Art;
void bakeNightIrradiance(Art&,const CityLayout&);
void prepareNightReflectionBoxes(Art&,const CityLayout&);
}
}
