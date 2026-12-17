#pragma once

#include "sign_atlas.hpp"

namespace relay::scenery {

inline constexpr SignAtlas workshopBoardAtlas{WorkshopBoard,"workshop-board",384,152,4,2};
inline constexpr SignAtlas workshopPosterAtlas{WorkshopPoster,"workshop-poster",192,272,4,2};
inline constexpr SignAtlas workshopMarqueeAtlas{WorkshopMarquee,"workshop-marquee",544,60,8,1};

void prepareWorkshopAdvertising(Art&,const CityLayout&);

} // namespace relay::scenery
