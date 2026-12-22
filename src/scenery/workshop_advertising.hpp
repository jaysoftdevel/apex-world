#pragma once

#include "sign_atlas.hpp"

namespace relay::scenery {

inline constexpr SignAtlas workshopBoardAtlas{WorkshopBoard,"workshop-board",384,152,5,2};
inline constexpr SignAtlas workshopPosterAtlas{WorkshopPoster,"workshop-poster",192,272,5,2};
inline constexpr SignAtlas workshopMarqueeAtlas{WorkshopMarquee,"workshop-marquee",544,60,10,1};

static_assert(workshopBoardAtlas.cellsPerPage()*workshopBoardAtlas.pages>=unsigned(WorkshopBranch::Count));
static_assert(workshopPosterAtlas.cellsPerPage()*workshopPosterAtlas.pages>=unsigned(WorkshopBranch::Count));
static_assert(workshopMarqueeAtlas.cellsPerPage()*workshopMarqueeAtlas.pages>=unsigned(WorkshopBranch::Count));

void prepareWorkshopAdvertising(Art&,const CityLayout&);

} // namespace relay::scenery
