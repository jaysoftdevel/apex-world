#include "parcels.hpp"

#include <limits>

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

namespace {

// The survey endpoint sits inside the walk for pedestrian routing.
// Terminate each mesh column at the actual public/private boundary,
// including the uphill side and the longer side of an oblique approach.
float privateFraction(const CityLayout& city,const Frontage& access,float x) {
    const auto [door,curb]=access.line;
    const auto& walk=access.walk;
    const auto clearance=[&](float t) {
        return city.sidewalkClearance(rf::mix(door,curb,t)+walk.right*x);
    };
    // Most properties are perpendicular to the verge. Use the
    // surveyed setback directly if it is already within a millimetre.
    const float nominal=1.f-.23f/walk.depth;
    if (nominal>0.f && std::abs(clearance(nominal))<.001f) return nominal;
    if (clearance(1.f)>=0.f) return 1.f;
    float outside=0.f,inside=1.f;
    for (int j=0;j<13;++j) {
        const float m=.5f*(outside+inside);
        if (clearance(m)>0.f) outside=m;
        else inside=m;
    }
    return inside;
}

// Only the wall and sidewalk cuts can be skewed. Interior cuts are square.
struct WalkProfile {
    static constexpr int limit=80; // surveyed parcels are at most 19 m deep
    std::array<float,3> starts,ends;
    std::array<float,limit> level;
    float first{},run{},porch{},base{},edgeLow{};
    int spans{};

    float distance(int i,int c) const {
        if (i==0) return starts[c];
        if (i==spans) return ends[c];
        return first+porch+(run-porch)*float(i-1)/float(spans-1);
    }
    V3 point(const Frontage& access,int i,int c,float y) const {
        const auto& walk=access.walk;
        auto p=access.line.door+walk.front*distance(i,c)+walk.right*(float(c-1)*walk.width*.5f);
        p.y=y;
        return p;
    }

    WalkProfile(const CityLayout& city,const PavingGrid& grid,const Frontage& access,V3 front);
};

WalkProfile::WalkProfile(const CityLayout& city,const PavingGrid& grid,const Frontage& access,V3 front) {
    const auto& walk=access.walk;
    const auto door=access.line.door;
    const float half=walk.width*.5f;
    const float cosine=std::max(.8f,rf::dot(walk.front,front));
    const auto across=[&](int col) { return float(col-1)*half; };
    for (int c=0;c<3;++c) ends[c]=walk.depth*privateFraction(city,access,across(c));
    // The survey point lies 70 mm in front of the wall. Seat the leading
    // edge just inside the plinth, even for an oblique approach.
    for (int c=0;c<3;++c) starts[c]=(-.075f-across(c)*rf::dot(walk.right,front))/cosine;
    first=std::max({starts[0],starts[1],starts[2]});
    const float last=std::min({ends[0],ends[1],ends[2]});
    run=last-first;
    if (run<.04f) return;

    // Sample the rendered terrain, then merge consecutive level runs. A
    // normal flat yard needs only a short stoop and one continuous path.
    spans=std::clamp(1+int(std::floor((run-.45f)/.275f)),1,limit);
    porch=spans==1?run:std::min(.78f,run-.275f*float(spans-1));
    base=door.y-.16f;
    edgeLow=std::numeric_limits<float>::max();
    float previous=door.y+.006f;
    for (int i=0;i<=spans;++i) {
        float ground=-std::numeric_limits<float>::max();
        for (int c=0;c<3;++c) {
            const float h=grid.elevation(city,point(access,i,c,0.f));
            if (i==spans) edgeLow=std::min(edgeLow,h);
            ground=std::max(ground,h+.024f);
            base=std::min(base,h-.15f);
        }
        if (i==0) {
            previous=std::max(ground,previous);
            continue;
        }
        level[i-1]=std::max(previous,ground);
        previous=ground;
    }

    // Carry a landing across local dips. Each flight must run in a
    // single direction and meet the low end at the local paving height.
    if (level[0]>=level[spans-1]) {
        for (int i=spans-2;i>=0;--i) level[i]=std::max(level[i],level[i+1]);
    } else {
        for (int i=1;i<spans;++i) level[i]=std::max(level[i],level[i-1]);
    }
    const float low=std::min(level[0],level[spans-1]);
    const float high=std::max(level[0],level[spans-1]);
    // Work in either direction. Propagate a tall landing to its neighbours
    // only as far as necessary to avoid a single over-height riser.
    const float range=high-low;
    if (range<.04f) std::fill_n(level.begin(),spans,high);
    else {
        const float rise=range/std::ceil(range/.178f);
        std::array<int,limit> index;
        for (int i=0;i<spans;++i) {
            index[i]=std::max(0,int(std::ceil((level[i]-low-.005f)/rise)));
            if (i>0) index[i]=std::max(index[i],index[i-1]-1);
        }
        for (int i=spans-1;i>=0;--i) {
            if (i+1<spans) index[i]=std::max(index[i],index[i+1]-1);
            level[i]=low+rise*float(index[i]);
        }
    }
}

void houseWalk(Art& a,const CityLayout& city,const Frontage& access,Finish surface,V3 front) {
    const WalkProfile profile(city,a.pavingGrid,access,front);
    const int spans=profile.spans;
    if (!spans) return;
    const auto& level=profile.level;
    const auto& walk=access.walk;
    const auto door=access.line.door;
    const float half=walk.width*.5f,base=profile.base;
    const auto across=[&](int c) { return float(c-1)*half; };
    const auto at=[&](int i,int c,float y) { return profile.point(access,i,c,y); };
    const auto distance=[&](int i,int c) { return profile.distance(i,c); };
    const bool historic=surface==RusticatedStone;
    const Color paving=historic?Color{.75f,.67f,.55f,1}:Color{.92f,.89f,.83f,1};
    const Color foundation{.64f,.60f,.54f,1};
    const auto vertex=[&](int i,int c,float y) {
        return gfx::Vertex{at(i,c,y),{0,1,0},paving,across(c)/CityPaving::tileAlong,
                           distance(i,c)/CityPaving::tileAcross};
    };
    // A continuous foundation, with one exposed face per change in height.
    // No buried overlapping boxes and no inclined pavement under the steps.
    const auto face=[&](int i,float top,float bottom,V3 normal) {
        for (int c=0;c<2;++c)
            a.bucket[HonedConcrete].quad(at(i,c,top),at(i,c+1,top),at(i,c+1,bottom),at(i,c,bottom),
                                        foundation,normal);
    };
    face(0,level[0],base,front*(-1.f));
    int transitions=0;
    for (int i=0;i<spans;) {
        const float y=level[i];
        int j=i+1;
        while (j<spans && level[j]==y) ++j;
        for (int c=0;c<2;++c)
            a.bucket[surface].smoothQuad(vertex(i,c,y),vertex(j,c,y),vertex(j,c+1,y),vertex(i,c+1,y));
        for (int c:{0,2})
            a.bucket[HonedConcrete].quad(at(i,c,y),at(j,c,y),at(j,c,base),at(i,c,base),foundation,
                                        walk.right*float(c-1));
        if (j<spans) {
            face(j,std::max(y,level[j]),std::min(y,level[j]),walk.front*(y>level[j]?1.f:-1.f));
            ++transitions;
        }
        i=j;
    }
    face(spans,level[spans-1],base,walk.front);

    // Stay inside the reserved path. Split the handrail at each landing
    // and support it on the actual treads, including on downhill lots.
    if (!transitions || (!historic && transitions<3)) return;
    const float yaw=std::atan2(walk.front.x,walk.front.z);
    const Finish metal=historic?CastIron:AnodizedTrim;
    const Color tint=historic?Color{.32f,.33f,.34f,1}:Color{.84f,.83f,.80f,1};
    for (float side:{1.f,-1.f}) {
        if (side<0.f && !historic) break;
        const auto post=[&](float d,float y) {
            auto p=door+walk.front*d+walk.right*(side*(half-.075f));
            p.y=y+.46f;
            a.cube(metal,p,{.046f,.92f,.046f},tint,yaw);
            return p+V3{0,.46f,0};
        };
        int first=1,last=spans-1;
        while (first<spans && level[first]==level[first-1]) ++first;
        while (last>first && level[last]==level[last-1]) --last;
        // Tie flights together across intermediate terraces. Extend the
        // ends onto the two landings without reaching the door or sidewalk.
        const float begin=std::max(profile.first+.23f,distance(first,1)-.37f);
        const float end=std::min(profile.first+profile.run-.09f,distance(last,1)+.43f);
        auto p=post(begin,level[0]);
        float prev=begin;
        const auto connect=[&](float d,float y) {
            const auto q=post(d,y);
            a.beam(metal,p,q,.056f,.062f,tint);
            p=q;
            prev=d;
        };
        for (int i=first;i<=last;) {
            int j=i;
            while (j<last && level[j]!=level[j+1]) ++j;
            // Keep posts at the ends of each flight, adding supports
            // on long runs. Only the handrail slopes, never the walkway.
            const float near=distance(i,1)-.13f;
            if (i>first) {
                const int parts=std::max(1,int(std::ceil((near-prev)/1.50f)));
                const float from=prev;
                for (int k=1;k<=parts;++k)
                    connect(rf::mix(from,near,float(k)/parts),level[i-1]);
            }
            for (int k=i;k<j;++k)
                if ((k-i)%4==3) connect(distance(k,1)+.13f,level[k]);
            connect(j==last?end:distance(j,1)+.13f,level[j]);
            i=j+1;
            while (i<=last && level[i]==level[i-1]) ++i;
        }
    }
}

} // namespace

bool fitsResidentialApproach(const CityLayout& city,const PavingGrid& grid,const Frontage& access,V3 front) {
    // Reject unsuitable plots before reserving a house. Avoid a tall
    // exposed last riser across a steep verge or a buried front door.
    const float run=std::max(0.f,access.walk.depth-.23f-.50f);
    if (std::abs(access.line.door.y-access.line.sidewalk.y)>.18f+.65f*run) return false;
    const WalkProfile profile(city,grid,access,front);
    if (!profile.spans) return false;
    const float foot=profile.level[profile.spans-1];
    const float rise=access.line.door.y-access.line.sidewalk.y;
    return (profile.level[0]-foot)*rise>=0.f && profile.level[0]-access.line.door.y<=.04f &&
           foot-profile.edgeLow<=.178f && std::abs(foot-access.line.sidewalk.y)<=.178f;
}

void paveStreetAccess(Art& a,const CityLayout& city,const Frontage& access,Finish surface,bool levelEntrance,
                      std::optional<V3> houseFront) {
    const auto [door,curb]=access.line;
    const auto& walk=access.walk;
    const bool forecourt=surface==PlazaTerrazzo && walk.width>3.9f;
    const auto endFraction=[&](float x) { return privateFraction(city,access,x); };
    if (houseFront) {
        houseWalk(a,city,access,surface,*houseFront);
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
