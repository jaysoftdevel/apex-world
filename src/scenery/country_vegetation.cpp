#include "city/port.hpp"
#include "furniture.hpp"
#include "vegetation.hpp"

namespace relay::scenery {

void orchardRows(Art& a,const CityLayout& city,const Parcels& lots) {
    for (int x=-94;x<94;++x) {
        for (int z=-81;z<28;++z) {
            const unsigned seed=unsigned((x+94)*11297+(z+81)*457u);
            const V3 grid=rf::rotate({float(x)*15.9f,0.f,float(z)*12.8f},(x%27+27)%27<13?.246f:-.247f);
            auto p=grid+V3{(random01(seed)-.5f)*1.20f,0.f,(random01(seed+13)-.5f)*.95f};
            if (city.landUse(p)!=LandUse::Orchard || city.waterDistance(p.x,p.z)<8.f || city.roadClearance(p)<7.2f ||
                city.sidewalkClearance(p)<1.05f || city.occupiesService(p,4.7f) || !a.clearOfStreetWalks(p,1.45f) ||
                lots.occupied({p,{0,0,1},{1,0,0},5.0f,4.6f}))
                continue;
            p.y=a.pavingGrid.elevation(city,p);
            tree(a,p,rf::mix(3.52f,4.89f,random01(seed+17)),random01(seed+71u),true);
            a.flush();
        }
    }
}

void countryTreeBelts(Art& a,const CityLayout& city,const Parcels& lots) {
    for (unsigned roadId=0;roadId<city.streets().size();++roadId) {
        const auto& road=city.streets()[roadId];
        if (!road.outskirts || road.kind!=StreetKind::Orchard) continue;
        const unsigned roadSeed=roadId*1499u;
        // Vary the size and spacing of windbreaks by field. Keep the
        // regular fruit rows intact and shelter the outer grass banks.
        const float spacing=rf::mix(107.f,173.f,random01(roadSeed+1u));
        for (float s=41.f+36.f*random01(roadSeed);s<road.length-28.f;s+=spacing) {
            const unsigned seed=roadSeed+unsigned(s*347.f);
            const float side=random01(seed+7u)<.5f?1.f:-1.f;
            const float edge=side*(road.halfWidth+rf::mix(19.f,43.f,random01(seed+17u)));
            const unsigned stand=3u+seed%5u;
            for (unsigned i=0;i<stand;++i) {
                const unsigned key=seed+i*2719u;
                const auto along=s+float(i)*6.8f+(random01(key+13u)-.5f)*5.3f;
                if (along>road.length-16.f) break;
                const auto offset=edge+side*(random01(key)-.5f)*10.1f;
                auto point=road.at(along,offset);
                const float height=rf::mix(4.25f,10.4f,random01(key+41u));
                if (port::reserved(point.x,point.z,height) || city.sidewalkClearance(point)<height || city.waterDistance(point.x,point.z)<height ||
                    city.occupiesService(point,height) || !a.clearOfStreetWalks(point,height) ||
                    lots.occupied({point,{0,0,1},{1,0,0},height*1.8f,height*1.8f})) continue;
                point.y=a.pavingGrid.elevation(city,point);
                tree(a,point,height,random01(key+503u));
                if (random01(key+823u)<.57f) {
                    const float size=rf::mix(.96f,1.87f,random01(key+129u));
                    auto foot=point-road.lateral(along)*(side*height*.43f);
                    foot.y=a.pavingGrid.elevation(city,foot)+size*.23f;
                    lowShrub(a,foot,size,key+17u,{.51f,.68f,.36f,1});
                }
            }
            a.flush(SceneryLayer::Clutter);
        }
    }
}

} // namespace relay::scenery
