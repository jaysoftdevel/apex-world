#pragma once

#include "art.hpp"

namespace relay::scenery {

void laneStud(MeshBuilder& mesh,V3 center,V3 tangent,V3 normal,Color lens,bool bidirectional=false);
void stockCrate(Art& a,V3 base,float yaw,float size,Finish finish=Timber);
void pavementBench(Art& a,V3 base,float yaw,Color wood);
void roadsideBench(Art& a,V3 base,float yaw,Color wood);
void guardCollision(Art& a,V3 start,V3 end,float width,float height);

} // namespace relay::scenery
