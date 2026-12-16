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
                city.sidewalkClearance(p)<1.05f ||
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
        const float side=roadId%2u?1.f:-1.f;
        for (float s=41.f+36.f*random01(roadSeed);s<road.length-28.f;s+=197.f) {
            const unsigned seed=roadSeed+unsigned(s*347.f);
            const float edge=side*(road.halfWidth+rf::mix(22.f,40.f,random01(seed+17u)));
            for (unsigned i=0;i<3u;++i) {
                const unsigned key=seed+i*2719u;
                const auto along=s+float(i)*6.8f+(random01(key+13u)-.5f)*5.3f;
                const auto offset=edge+side*(random01(key)-.5f)*10.1f;
                auto point=road.at(along,offset);
                const float height=rf::mix(4.65f,8.9f,random01(key+41u));
                if (city.sidewalkClearance(point)<height || city.waterDistance(point.x,point.z)<4.f ||
                    airport::contains(point,height) || city.railway().reserves(point,height*.5f) ||
                    lots.occupied({point,{0,0,1},{1,0,0},height,height})) continue;
                point.y=a.pavingGrid.elevation(city,point);
                tree(a,point,height,random01(key+503u));
            }
            a.flush(SceneryLayer::Clutter);
        }
    }
}

} // namespace relay::scenery
