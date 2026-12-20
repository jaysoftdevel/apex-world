#include "props.hpp"

namespace relay::scenery {

// Cast-in road stud with an inclined retroreflective face toward traffic.
// The foot is buried, so there is no coplanar bottom face or separate light.
void laneStud(MeshBuilder& mesh,V3 center,V3 tangent,V3 normal,Color lens,bool bidirectional) {
    const auto side=rf::normalized(rf::cross(normal,tangent));
    const auto along=rf::normalized(rf::cross(side,normal));
    const auto base=center-normal*.006f,top=center+normal*.037f;
    const auto left=side*.076f,lip=side*.058f;
    constexpr Color casing{.35f,.38f,.37f,1},cap{.72f,.73f,.68f,1};
    for (float end:{-1.f,1.f}) {
        const auto offset=along*(end*.071f),rim=along*(end*.034f);
        mesh.quad(base+offset-left,base+offset+left,top+rim+lip,top+rim-lip,
            end<0 || bidirectional?lens:casing,offset);
        const auto low=base+left*end,high=top+lip*end;
        mesh.quad(low-offset,low+offset,high+rim,high-rim,casing,left*end);
    }
    const auto rim=along*.034f;
    mesh.quad(top-lip-rim,top+lip-rim,top+lip+rim,top-lip+rim,cap,normal);
}

void stockCrate(Art& a,V3 base,float yaw,float size,Finish finish) {
    const V3 up{0,1,0},forward{std::sin(yaw),0,std::cos(yaw)},right{forward.z,0,-forward.x};
    const Color side{.82f,.72f,.55f,1};
    a.cube(Charcoal,base+up*(size*.24f),{size*.99f,size*.47f,size*.78f},{.69f,.68f,.65f,1},yaw);
    for (float face:{-1.f,1.f}) {
        for (int slat=0;slat<3;++slat) {
            const V3 p=base+up*(size*(.10f+float(slat)*.163f));
            a.cube(finish,p+forward*(face*size*.407f),{size,size*.142f,size*.056f},side,yaw);
            a.cube(finish,p+right*(face*size*.501f),{size*.055f,size*.142f,size*.801f},side,yaw);
        }
        a.cube(finish,base+right*(face*size*.445f)+up*(size*.502f),{size*.099f,size*.045f,size*.84f},side,yaw);
    }
}

void pavementBench(Art& a,V3 base,float yaw,Color wood) {
    const V3 back{std::sin(yaw),0,std::cos(yaw)},right{back.z,0,-back.x};
    const auto at=[&](float x,float y,float z) { return base+right*x+V3{0,y,0}+back*z; };
    for (float side:{-.71f,.71f}) {
        a.beam(CastIron,at(side,.035f,-.19f),at(side,.41f,-.11f),.073f,.075f);
        a.pipe(CastIron,std::array{at(side,.032f,.20f),at(side,.43f,.17f),at(side,.74f,.26f),at(side,.88f,.28f)},
            .032f,{.74f,.76f,.73f,1});
        a.cube(CastIron,at(side,.025f,-.18f),{.129f,.051f,.149f},{.81f,.79f,.71f,1},yaw);
        a.pipe(CastIron,std::array{at(side,.439f,-.18f),at(side,.588f,-.18f),at(side,.621f,-.128f),
            at(side,.621f,.12f),at(side,.563f,.201f)},.019f);
    }
    for (float z:{-.183f,-.080f,.023f,.126f})
        a.cube(Timber,at(0,.452f,z),{1.81f,.042f,.088f},wood,yaw);
    for (int i=0;i<3;++i)
        a.cube(Timber,at(0,.635f+float(i)*.101f,.226f+float(i)*.025f),{1.81f,.085f,.032f},wood,yaw);
}

void roadsideBench(Art& a,V3 base,float yaw,Color wood) {
    a.flush();
    pavementBench(a,base,yaw,wood);
    const auto center=base+rf::rotate({0,.45f,.06f},yaw);
    a.flushRoadside(a.roadsideProp(center,{1.84f,.92f,.59f},yaw,RoadsideKind::Bench));
}

void guardCollision(Art& a,V3 start,V3 end,float width,float height) {
    const float length=rf::flatDistance(start,end);
    if (length<.03f) return;
    const float top=std::max(start.y,end.y)+height,base=std::min(start.y,end.y)-.58f;
    const V3 center=(start+end)*.5f;
    const float yaw=std::atan2(end.x-start.x,end.z-start.z);
    a.obstacle({center.x,(top+base)*.5f,center.z},{width,top-base,length+.23f},yaw);
}

} // namespace relay::scenery
