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
    const auto& walk=access.walk;
    const bool forecourt=surface==PlazaTerrazzo && walk.width>3.9f;
    const auto point=[&](float t,float x) {
        auto p=rf::mix(door,curb,t)+walk.right*x;
        const float floor=a.pavingGrid.elevation(city,p)+rf::mix(.027f,.009f,t);
        // Fade the level sill into the local grade at the outer edges.
        const float weight=std::clamp(1.f-std::abs(x)/std::max(3.f,walk.width*.5f),0.f,1.f);
        if (t==1.f || !levelEntrance) p.y=floor;
        else p.y=rf::mix(floor,std::max(p.y,floor),forecourt?weight:1.f);
        return p;
    };
    const auto vertex=[&](float t,float x) {
        return gfx::Vertex{point(t,x),{0,1,0},{.91f,.89f,.83f,1},x*.60f,t*walk.depth*.60f};
    };
    const auto spans=unsigned(std::max(2.f,std::ceil(walk.depth/1.65f)));
    const auto columns=unsigned(std::ceil(walk.width/2.5f));
    const float half=.5f*walk.width;
    for (unsigned i=0;i<spans;++i) {
        const float near=float(i)/float(spans),far=float(i+1u)/float(spans);
        for (unsigned col=0;col<columns;++col) {
            const float x=rf::mix(-half,half,float(col)/float(columns));
            const float y=rf::mix(-half,half,float(col+1)/float(columns));
            a.bucket[surface].smoothQuad(vertex(near,x),vertex(far,x),vertex(far,y),vertex(near,y));
        }
        if (forecourt) for (float side:{-1.f,1.f}) {
            const float x=side*(half-.19f);
            const V3 lift{0,.008f,0};
            a.beam(ChampagneAlloy,point(near,x)+lift,point(far,x)+lift,.21f,.016f);
            if (walk.width>7.f && walk.depth>2.f && i+1<spans)
                a.beam(WarmDiffuser,point(near,1.39f*side)+lift,point(far,1.39f*side)+lift,.042f,.014f);
        }
    }
    if (forecourt && walk.depth>4.8f && half>4.75f) {
        // Raised beds sit well inside the reserved plot, leaving the central
        // approach and the entire public sidewalk unobstructed.
        const float yaw=std::atan2(walk.front.x,walk.front.z);
        for (float side:{-1.f,1.f}) {
            const auto bed=point(.42f,(half-1.39f)*side);
            a.cube(HonedConcrete,bed+V3{0,.17f,0},{1.76f,.51f,1.31f},{},yaw);
            a.cube(FoliageDark,bed+V3{0,.51f,0},{1.55f,.29f,1.07f},{.70f,.88f,.76f,1},yaw);
            a.cube(Timber,bed+walk.front*.76f+V3{0,.44f,0},{1.87f,.11f,.43f},{},yaw);
        }
    }
    a.flush(SceneryLayer::PublicSpace);
}

} // namespace relay::scenery
