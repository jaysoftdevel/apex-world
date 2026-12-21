#pragma once

#include "art.hpp"

namespace relay::scenery {

struct IslandPlants {
    std::array<StaticBatch,9> swaths;
    explicit IslandPlants(Art&);
};
void ornamentalGrasses(Art&,const IslandPlants&,V3,float,float,unsigned);
void lowShrub(Art&,V3,float,unsigned,Color);
void plantedFlowers(Art& art,V3 center,V3 along,float length,float width,unsigned seed,unsigned count);
void landscapeDetails(Art& a,const CityLayout& city,const std::filesystem::path& assets);
void foliageCluster(Art& a,V3 center,float size,uint32_t seed,Color color,Finish species=Foliage);
bool tree(Art& a,V3 p,float height,float seed,bool fruit=false,SceneryLayer layer=SceneryLayer::Main);
void downtownTrees(Art& a,const CityLayout& city);

} // namespace relay::scenery
