#pragma once

#include "art.hpp"

namespace relay::scenery {

void plantedFlowers(Art& art,V3 center,V3 along,float length,float width,unsigned seed,unsigned count);
void landscapeDetails(Art& a,const CityLayout& city,const std::filesystem::path& assets);
void foliageCluster(Art& a,V3 center,float size,uint32_t seed,Color color,Finish species=Foliage);
void tree(Art& a,V3 p,float height,float seed,bool fruit=false,SceneryLayer layer=SceneryLayer::Main);
void downtownTrees(Art& a,const CityLayout& city);

} // namespace relay::scenery
