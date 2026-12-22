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
    // Climbing a raised foundation with a single quad leaves a floating
    // ribbon. Cut equal risers, spread the remaining run between the two
    // landings and bury the stair sides in the actual hillside.
    const bool residential=surface==YardPavers;
    const float rise=door.y-curb.y;
    // The survey endpoint sits inside the walk for pedestrian routing.
    // Terminate each mesh column at the actual public/private boundary,
    // including the uphill side and the longer side of an oblique approach.
    const auto endFraction=[&](float x) {
        const auto clearance=[&](float t) {
            return city.sidewalkClearance(rf::mix(door,curb,t)+walk.right*x);
        };
        if (clearance(1.f)>=0.f) return 1.f;
        float outside=0.f,inside=1.f;
        for (int j=0;j<13;++j) {
            const float m=.5f*(outside+inside);
            if (clearance(m)>0.f) outside=m;
            else inside=m;
        }
        return inside;
    };
    if (residential && rise>.25f && walk.depth>1.42f) {
        const int steps=int(std::ceil(rise/.173f));
        // Descend at the street end of the walk. Centring the flight can
        // put the bottom treads inside the bank on a convex road cut.
        const float run=std::min(.36f,(walk.depth-1.42f)/float(steps-1));
        const float landing=walk.depth-run*(steps-1)-.58f;
        const float yaw=std::atan2(walk.front.x,walk.front.z);
        const auto station=[&](int i) {
            return i==0?0.f:landing+(float(i)-1.f)*run;
        };
        const auto tread=[&](int i,float distance) {
            return door+walk.front*distance-V3{0,rise*float(i)/steps,0};
        };
        for (int i=0;i<steps;++i) {
            const float near=station(i),far=station(i+1);
            const auto top=tread(i,(near+far)*.5f);
            float bottom=top.y-.22f;
            const int samples=int(std::ceil(far-near));
            for (int j=0;j<=samples;++j) for (float x:{-.5f,.5f}) {
                const auto p=tread(i,rf::mix(near,far,float(j)/samples))+walk.right*(x*walk.width);
                bottom=std::min(bottom,a.pavingGrid.elevation(city,p)-.12f);
            }
            const float depth=top.y-bottom;
            a.cube(surface,top-V3{0,depth*.5f,0},{walk.width,depth,far-near},{.92f,.89f,.83f,1},yaw);
        }
        // Continue the sidewalk crossfall over the bottom landing so its
        // uphill corner stays visible and its downhill edge stays grounded.
        const auto foot=[&](float side,float distance) {
            auto p=tread(steps,distance)+walk.right*(side*.5f*walk.width);
            p.y=a.pavingGrid.elevation(city,p)+.018f;
            return p;
        };
        const auto left=foot(-1.f,station(steps)),right=foot(1.f,station(steps));
        const auto endLeft=foot(-1.f,std::max(station(steps),walk.depth*endFraction(-.5f*walk.width)));
        const auto endRight=foot(1.f,std::max(station(steps),walk.depth*endFraction(.5f*walk.width)));
        const auto normal=rf::normalized(rf::cross(endLeft-left,right-left));
        a.bucket[surface].quad(left,endLeft,endRight,right,{.92f,.89f,.83f,1},normal);
        if (steps>=4) {
            const V3 up{0,.92f,0};
            const auto rail=[&](int i,float distance) {
                const auto p=tread(i,distance)+walk.right*(walk.width*.5f-.075f);
                a.cube(AnodizedTrim,p+up*.5f,{.046f,.92f,.046f},{},yaw);
                return p+up;
            };
            const auto corner=rail(0,landing-.1f);
            auto last=corner;
            const int sections=int(std::ceil((landing-.35f)/1.6f));
            for (int j=1;j<=sections;++j) {
                const auto next=rail(0,rf::mix(landing-.1f,.25f,float(j)/sections));
                a.beam(AnodizedTrim,last,next,.056f,.062f);
                last=next;
            }
            last=corner;
            for (int i=1;i<steps;++i) if (i%3==0 || i==steps-1) {
                const auto next=rail(i,station(i+1)-.10f);
                a.beam(AnodizedTrim,last,next,.056f,.062f);
                last=next;
            }
        }
        a.flush(SceneryLayer::PublicSpace);
        return;
    }
    const float half=.5f*walk.width;
    const auto columns=unsigned(std::max(1.f,std::ceil(walk.width/1.35f)));
    std::vector<float> ends(columns+1u);
    for (unsigned i=0;i<=columns;++i)
        ends[i]=endFraction(rf::mix(-half,half,float(i)/float(columns)));
    const auto lengthAt=[&](float x) {
        const float column=rf::clamp(x/walk.width+.5f)*float(columns);
        const auto i=std::min(unsigned(column),columns-1u);
        return rf::mix(ends[i],ends[i+1],column-float(i));
    };
    const auto point=[&](float t,float x) {
        auto p=rf::mix(door,curb,t*lengthAt(x))+walk.right*x;
        const float floor=a.pavingGrid.elevation(city,p)+rf::mix(.027f,.012f,t);
        // Fade the level sill into the local grade at the outer edges.
        const float weight=std::clamp(1.f-std::abs(x)/std::max(3.f,walk.width*.5f),0.f,1.f);
        if (t==1.f || !levelEntrance) p.y=floor;
        else p.y=rf::mix(floor,std::max(p.y,floor),forecourt?weight:1.f);
        return p;
    };
    const auto vertex=[&](float t,float x) {
        const auto p=point(t,x);
        const bool stone=surface==CityWalk;
        return gfx::Vertex{p,{0,1,0},{.91f,.89f,.83f,1},x*(stone?1.f/CityPaving::tileAlong:.6f),
                           t*lengthAt(x)*walk.depth*(stone?1.f/CityPaving::tileAcross:.6f)};
    };
    const auto spans=unsigned(std::max(2.f,std::ceil(walk.depth/1.65f)));
    for (unsigned i=0;i<spans;++i) {
        const float near=float(i)/float(spans),far=float(i+1u)/float(spans);
        for (unsigned col=0;col<columns;++col) {
            const float x=rf::mix(-half,half,float(col)/float(columns));
            const float y=rf::mix(-half,half,float(col+1)/float(columns));
            a.bucket[surface].smoothQuad(vertex(near,x),vertex(far,x),vertex(far,y),vertex(near,y));
        }
        if (residential) for (float side:{-1.f,1.f}) {
            const auto start=point(near,half*side),end=point(far,half*side);
            auto lower=start,deep=end;
            lower.y=a.pavingGrid.elevation(city,start)-.11f;
            deep.y=a.pavingGrid.elevation(city,end)-.11f;
            a.bucket[surface].quad(start,end,deep,lower,{.69f,.67f,.60f,1},walk.right*side);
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
