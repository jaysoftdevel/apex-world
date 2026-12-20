#include "metro.hpp"

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr Color concrete{.81f,.82f,.83f,1}, steel{.58f,.67f,.72f,1};

V3 deckPoint(const RailPoint& point,float offset,float lift) {
    return point.center+point.right*offset+up*lift;
}

void strip(Art& art,Finish finish,const RailPoint& a,const RailPoint& b,
           float u0,float y0,float u1,float y1,V3 normal,Color color,float repeat) {
    const auto vertex=[&](const RailPoint& point,float offset,float height,float u) {
        return gfx::Vertex{deckPoint(point,offset,height),normal,color,u,point.distance/repeat};
    };
    art.bucket[finish].smoothQuad(vertex(a,u0,y0,0.f),vertex(b,u0,y0,0.f),
        vertex(b,u1,y1,1.f),vertex(a,u1,y1,1.f));
}

// Keep the two running tracks intact. The visual mesh, rain catcher and
// collision box all use exactly the same sections of the slab.
void slab(Art& art,const RailPoint& a,const RailPoint& b,float left,float right) {
    constexpr float depth=Railway::deckDepth;
    const auto delta=b.center-a.center;
    const float length=rf::length(delta);
    if (length<.001f) return;
    strip(art,MetroBallast,a,b,left,0,right,0,up,concrete,3.8f);
    strip(art,MetroConcrete,a,b,right,-depth,left,-depth,up*-1.f,concrete,6.f);
    art.art.rainCover.addQuad(deckPoint(a,left,0),deckPoint(b,left,0),deckPoint(b,right,0),deckPoint(a,right,0));
    const auto offset=(left+right)*.5f;
    const auto center=(deckPoint(a,offset,-depth*.5f)+deckPoint(b,offset,-depth*.5f))*.5f;
    art.obstacle(center,{right-left,depth,length+.015f},std::atan2(delta.x,delta.z),-std::asin(delta.y/length));
}

void deck(Art& art,const Railway& line,const RailPoint& a,const RailPoint& b) {
    constexpr float half=Railway::deckHalfWidth,slot=RailAccess::halfWidth;
    for (const auto& station:line.stations()) {
        // Use the physical axis, so both directions work even where the
        // access opening crosses distance zero on the closed route.
        if (std::abs(std::remainder(a.distance-station.distance,line.length()))>
            Railway::platformHalfLength+8.f) continue;
        const auto& access=station.access;
        const float u=rf::dot(a.center-access.foot,access.axis);
        const float v=rf::dot(b.center-access.foot,access.axis);
        const float start=-RailAccess::rear,finish=access.length();
        if (std::max(u,v)<=start || std::min(u,v)>=finish) continue;
        const auto cut=[&](float t) {
            const float k=rf::clamp((t-u)/(v-u));
            return RailPoint{rf::mix(a.center,b.center,k),a.forward,a.right,rf::mix(a.distance,b.distance,k)};
        };
        const auto first=cut(v>u?start:finish),last=cut(v>u?finish:start);
        slab(art,a,first,-half,half);
        slab(art,first,last,-half,-slot);
        slab(art,first,last,slot,half);
        strip(art,MetroConcrete,first,last,-slot,0,-slot,-Railway::deckDepth,a.right,concrete,5.f);
        strip(art,MetroConcrete,first,last,slot,-Railway::deckDepth,slot,0,a.right*-1.f,concrete,5.f);
        slab(art,last,b,-half,half);
        return;
    }
    slab(art,a,b,-half,half);
}

void viaduct(Art& art,const Railway& railway) {
    const auto& points=railway.points();
    constexpr float half=Railway::deckHalfWidth,depth=Railway::deckDepth;
    for (std::size_t i=1;i<points.size();++i) {
        const auto& a=points[i-1u];
        const auto& b=points[i];
        const auto across=rf::normalized(a.right+b.right);
        deck(art,railway,a,b);
        for (float side:{-1.f,1.f}) {
            const auto face=across*side;
            strip(art,MetroConcrete,a,b,side*half,-depth,side*half,.82f,face,concrete,6.f);
            strip(art,MetroConcrete,a,b,side*(half-.19f),.03f,side*(half-.19f),.80f,face*-1.f,concrete,6.f);
            strip(art,MetroConcrete,a,b,side*(half-.19f),.80f,side*half,.82f,up,concrete,6.f);
            strip(art,BridgeSteel,a,b,side*(half-.04f),1.10f,side*(half-.08f),1.16f,up,steel,4.f);
            const float line=side*Railway::trackOffset;
            for (float gauge:{-.7175f,.7175f}) {
                const float track=line+gauge;
                strip(art,MetroRail,a,b,track-.034f,.19f,track+.034f,.19f,up,{.83f,.84f,.83f,1},3.f);
                strip(art,MetroRail,a,b,track-.034f,.048f,track-.034f,.19f,across*-1.f,steel,3.f);
                strip(art,MetroRail,a,b,track+.034f,.19f,track+.034f,.048f,across,steel,3.f);
            }
        }
        if (i%9u==0u || i+1u==points.size()) art.flush(SceneryLayer::Infrastructure);
        if (i%2u==0u) for (float side:{-1.f,1.f}) {
            const auto p=deckPoint(a,side*(half-.06f),.76f);
            art.beam(Galvanized,p,p+up*.40f,.082f,.11f,steel);
        }
    }
    art.flush(SceneryLayer::Infrastructure);
}

bool clearPier(const CityLayout& city,V3 foot) {
    if (city.sidewalkClearance(foot)<2.05f || city.waterDistance(foot.x,foot.z)<2.3f ||
        city.highway().reserves(foot,3.2f) || city.occupiesGarage(foot,4.f) || airport::contains(foot,5.f))
        return false;
    if (std::ranges::any_of(city.fuelSites(),[&](const auto& site){return site.occupies(foot,4.f);})) return false;
    return std::ranges::none_of(city.destinationSites(),[&](const auto& site){return site.occupies(foot,4.f);});
}

void piers(Art& art,const CityLayout& city) {
    const auto& line=city.railway();
    std::vector<float> foundations;
    for (float distance=17.f;distance<line.length();distance+=36.f) {
        bool placed=false;
        for (float advance:{0.f,7.f,-7.f,13.f,-13.f}) {
            const auto p=line.at(distance+advance);
            // The cap spans both tracks. Never put it across a stairwell,
            // inside a lift shaft or over the approach to the lower landing.
            if (std::ranges::any_of(line.stations(),[&](const RailStation& station) {
                if (std::abs(std::remainder(p.distance-station.distance,line.length()))>75.f) return false;
                const auto& access=station.access;
                const float along=rf::dot(p.center-access.foot,access.axis);
                return along>-RailAccess::rear-4.f && along<access.length()+4.f;
            })) continue;
            for (float offset:{0.f,-3.3f,3.3f}) {
                auto foot=deckPoint(p,offset,0.f);
                if (!clearPier(city,foot)) continue;
                foot.y=city.elevation(foot.x,foot.z);
                const float top=p.center.y-Railway::deckDepth;
                const float height=top-foot.y;
                const float yaw=std::atan2(p.forward.x,p.forward.z);
                art.rounded(MetroConcrete,foot+up*(height*.49f),{2.27f,height*.99f,2.58f},concrete,yaw);
                art.cube(MetroConcrete,foot+up*.27f,{3.32f,.74f,3.48f},concrete,yaw);
                art.cube(MetroConcrete,p.center-up*(Railway::deckDepth+.66f),{13.1f,1.34f,3.03f},concrete,yaw);
                if (offset!=0.f)
                    art.beam(MetroConcrete,foot+up*(height-3.1f),p.center-up*(Railway::deckDepth+.36f),
                        1.71f,1.53f,concrete);
                art.obstacle(foot+up*(height*.50f),{2.27f,height,2.58f},yaw);
                art.flush(SceneryLayer::Infrastructure);
                ++art.art.metroPiers;
                foundations.push_back(distance+advance);
                placed=true;
                break;
            }
            if (placed) break;
        }
    }
    if (foundations.empty()) return;
    foundations.push_back(line.length()+foundations.front());
    for (std::size_t i=1;i<foundations.size();++i) {
        const float gap=foundations[i]-foundations[i-1u];
        if (gap<65.f) continue;
        const auto spans=unsigned(std::ceil(gap/12.f));
        for (unsigned span=0;span<spans;++span) {
            const auto start=line.at(rf::mix(foundations[i-1u],foundations[i],float(span)/float(spans)));
            const auto end=line.at(rf::mix(foundations[i-1u],foundations[i],float(span+1u)/float(spans)));
            for (float side:{-1.f,1.f}) {
                constexpr float top=3.12f,bottom=.42f;
                const float beam=side*(Railway::deckHalfWidth-.055f);
                art.beam(BridgeSteel,deckPoint(start,beam,top),deckPoint(end,beam,top),.29f,.30f,steel);
                art.beam(BridgeSteel,deckPoint(start,beam,bottom),deckPoint(end,beam,bottom),.28f,.26f,steel);
                const bool ascending=span%2u==0u;
                art.beam(BridgeSteel,deckPoint(start,beam,ascending?bottom:top),
                    deckPoint(end,beam,ascending?top:bottom),.178f,.23f,steel);
            }
        }
        art.flush(SceneryLayer::Infrastructure);
    }
}
}

void buildMetro(Art& art,const CityLayout& city) {
    metroMaterials(art);
    viaduct(art,city.railway());
    piers(art,city);
    metroStations(art,city);
    metroVehicles(art);
}
}
