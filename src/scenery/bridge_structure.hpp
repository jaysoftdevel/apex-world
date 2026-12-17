#pragma once

#include "art.hpp"

namespace relay::scenery {

void highwaySupports(Art& art,const CityLayout& city,const Highway& highway,const HighwayBridgePlan& plan,Color concrete);
void highwayBridgeGirders(Art& art,const Highway& highway,const HighwayBridgePlan& plan,Color concrete);
void bridgeRailHardware(Art& art,const CityLayout& city,const CityStreet& bridge,
                        float from,float to,float offset,bool first,bool last);
void bridgeGirderHardware(Art& art,const CityLayout& city,const CityStreet& bridge,float station);
void bridgeServiceSpan(Art& art,const CityLayout& city,const CityStreet& bridge,
                       float from,float to,float halfDeck,std::size_t section);

} // namespace relay::scenery
