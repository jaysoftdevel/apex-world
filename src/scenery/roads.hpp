#pragma once

#include "art.hpp"
#include "road_markings.hpp"

namespace relay::scenery {

gfx::Vertex surfaceVertex(V3 p,Color color,float uv=.16f);
inline constexpr Color yellowPaint{.95f,.77f,.37f,1},whitePaint{.89f,.90f,.85f,1};
inline constexpr float paintLift=.044f;
inline float bridgeGradeWeight(const CityLayout& city,const CityStreet& bridge,float station,float offset) {
    const float approach=std::min(station-city.junctions()[bridge.junctions[0]].radius,
        bridge.length-station-city.junctions()[bridge.junctions[1]].radius);
    const float verge=std::abs(offset)-bridge.halfWidth-bridge.sidewalk;
    return smooth(approach/2.f)*(1.f-smooth(verge/.85f));
}
inline float bridgePavementHeight(const Art& art,const CityLayout& city,const CityStreet& bridge,
                                  float station,float offset) {
    const float deck=city.streetElevation(bridge,station,offset);
    const float weight=bridgeGradeWeight(city,bridge,station,offset);
    return weight>=1.f?deck:rf::mix(art.pavingGrid.elevation(city,bridge.at(station,offset)),deck,weight);
}
inline V3 bridgeWalkwayPoint(const Art& art,const CityLayout& city,const CityStreet& bridge,float station,float offset) {
    auto point=bridge.at(station,offset);
    point.y=bridgePavementHeight(art,city,bridge,station,offset)+.012f;
    return point;
}

using StreetLampMeshes=std::array<std::vector<StaticBatch>,4>;
void sidewalkFixture(Art& art,const CityLayout& city,const CityStreet& street,float station,float side,unsigned type);
StreetLampMeshes streetLampMeshes(Art& art);
void streetLaneMarkings(Art&,const CityLayout&,const CityStreet&,unsigned id);
void throughJunctionMarkings(Art&,const CityLayout&,unsigned junction);
void airportForkMarkings(Art&,const CityLayout&,unsigned junction);
void streetMesh(Art& art,const CityLayout& city,const CityStreet& street,unsigned id);
void streetLamps(Art& art,const CityLayout& city,const CityStreet& street,unsigned id,const StreetLampMeshes& lamps);
struct IslandPlants;
void roundaboutGarden(Art&,const CityLayout&,const IslandPlants&,V3 center,float radius,unsigned seed);
void junctionMesh(Art& art,const CityLayout& city,unsigned index);
void junctionStreetLights(Art& art,const CityLayout& city,const StreetLampMeshes& lamps);
void waterways(Art& art,const CityLayout& city);
void highwayNetwork(Art& art,const CityLayout& city);

void foundryBridgeArches(Art& art,const CityLayout& city,const CityStreet& bridge,float first,float last);
void curbInlet(Art& a,const CityLayout& city,const CityStreet& street,float station,float side);
void bridgeJoint(Art& a,const CityLayout& city,const CityStreet& street,float station);

} // namespace relay::scenery
