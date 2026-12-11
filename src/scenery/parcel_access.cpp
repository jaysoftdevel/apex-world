#include "parcels.hpp"

namespace relay::scenery {

ParcelLayout planFootprint(const Parcel& lot,BuildingKind kind,bool rural,unsigned seed) {
    ParcelLayout plan{lot,{}};
    const bool lowRise=kind==BuildingKind::House || kind==BuildingKind::Workshop;
    if (!lowRise || (!rural && random01(seed+3371u)>.57f)) return plan;
    const float rear=lot.depth*rf::mix(.22f,.30f,random01(seed+7591u));
    const float width=lot.width*rf::mix(.37f,.54f,random01(seed+6217u));
    const float side=seed%2u?1.f:-1.f;
    const float x=side*(lot.width-width)*rf::mix(.29f,.42f,random01(seed+8741u));
    const float depth=rear+.20f;
    plan.main.center=lot.at(0,rear*.5f);
    plan.main.depth-=rear;
    plan.rearWing=Parcel{lot.at(x,-lot.depth*.5f+depth*.5f),lot.front,lot.right,width,depth};
    return plan;
}

bool overlap(const Parcel& a,const Parcel& b) {
    const V3 delta=a.center-b.center;
    const float bound=(a.width+a.depth+b.width+b.depth)*.55f;
    if (std::abs(delta.x)>bound || std::abs(delta.z)>bound) return false;
    const auto reach=[](const Parcel& p,V3 axis) {
        return (std::abs(rf::dot(axis,p.right))*p.width+std::abs(rf::dot(axis,p.front))*p.depth)*.5f;
    };
    for (const auto axis:{a.front,a.right,b.front,b.right}) {
        if (std::abs(rf::dot(delta,axis))>reach(a,axis)+reach(b,axis)+1.4f) return false;
    }
    return true;
}

void paveStreetAccess(Art& a,const CityLayout& city,const Frontage& access,Finish surface,bool levelEntrance) {
    const auto [door,curb]=access.line;
    const auto vertex=[&](float t,float side,int u) {
        auto p=rf::mix(door,curb,t)+access.walk.right*(side*access.walk.width*.50f);
        const float floor=a.pavingGrid.elevation(city,p)+rf::mix(.027f,.009f,t);
        p.y=t==1.f?floor:levelEntrance?std::max(p.y,floor):floor;
        return gfx::Vertex{p,{0,1,0},{.91f,.89f,.83f,1},float(u),t*access.walk.depth*.60f};
    };
    const auto spans=unsigned(std::max(2.f,std::ceil(access.walk.depth/1.65f)));
    for (unsigned i=0;i<spans;++i) {
        const float near=float(i)/float(spans),far=float(i+1u)/float(spans);
        a.bucket[surface].smoothQuad(vertex(near,-1.f,0),vertex(far,-1.f,0),
            vertex(far,1.f,1),vertex(near,1.f,1));
    }
    a.flush(SceneryLayer::PublicSpace);
}

} // namespace relay::scenery
