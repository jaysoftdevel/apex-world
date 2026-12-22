#pragma once

#include "art.hpp"

namespace relay::scenery {

struct RoadPanel {
    V3 face, normal, right;
    float width, height;
    V3 at(float x,float y) const { return face+right*x+V3{0,y,0}; }
};
void streetNameSigns(Art& a,const CityLayout& city);
void signTray(Art&,V3 center,V3 normal,float width,float height);
void signRectangle(Art& art,const RoadPanel& sign,Finish finish,float x,float y,float width,float height);
RoadPanel roadPanel(Art& art,V3 center,V3 normal,float width,float height,Finish color,Finish border);
void signText(Art& art,const RoadPanel& sign,std::string_view text,float x,float y,float height,Finish ink=SignWhite);
void signArrow(Art& art,const RoadPanel& panel,float x,float y,V3 direction,float length,Finish ink=SignWhite);
void signPost(Art& art,V3 foot,float height,bool collision=true);
RoadPanel speedRoundel(Art&,V3 center,V3 normal,float diameter,unsigned kph);
RoadPanel noEntryRoundel(Art&,V3 center,V3 normal,float diameter);
std::string metricSignDistance(float metres);
std::string_view highwayRouteNumber(const HighwaySection& highway);
std::string highwayDestination(const HighwaySection& road,float station,float side);
bool clearAboveRoad(const Highway& highway,V3 foot,float height,unsigned ownSection=~0u);
void districtEntranceSigns(Art& art,const CityLayout& city);
void streetTrafficSigns(Art& art,const CityLayout& city);
void roadGuideGantry(Art& a,const CityLayout& city,unsigned from,unsigned junction,unsigned toward);
void advanceDirectionSigns(Art& art,const CityLayout& city);
void highwayGuideSigns(Art& art,const Highway& highway);

} // namespace relay::scenery
