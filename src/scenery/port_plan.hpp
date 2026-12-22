#pragma once

#include "city/port.hpp"
#include "districts.hpp"
#include "parcels.hpp"

namespace relay::scenery::southhaven {

enum class Use { Processing, Fabrication, Foundry, Distribution, ColdStore, Silo, Hotel, Count };
struct Site {
    Parcel lot;
    unsigned street,seed;
    MapStreetAccess entry;
    Use use;
    float foundation;
};
struct Park {
    Parcel plot;
    unsigned street;
    MapStreetAccess access;
};

inline std::array<Park,std::size(port::gardens)> reserveGardens(const CityLayout& city,Parcels& lots) {
    std::array<Park,std::size(port::gardens)> parks{};
    for (unsigned i=0;i<parks.size();++i) {
        const auto g=port::gardens[i];
        const V3 center{g.x,port::apron,g.z};
        const Parcel plot{center,{0,0,1},{1,0,0},2*g.width,2*g.depth};
        lots.insert(plot);
        const auto link=city.nearestRoad(center,true);
        const auto& road=city.streets()[link.street];
        const auto toward=road.at(link.along)-center;
        const bool end=std::abs(toward.x)>std::abs(toward.z);
        const auto direction=end?plot.right*std::copysign(1.f,toward.x):plot.front*std::copysign(1.f,toward.z);
        const V3 gate=center+direction*(end?g.width:g.depth);
        const auto [along,offset]=road.project(gate);
        auto curb=road.at(along,std::copysign(road.halfWidth+road.vergeWidth(along,offset)-.26f,offset));
        curb.y=city.elevation(curb.x,curb.z);
        const V3 forward=rf::normalized(V3{curb.x-gate.x,0,curb.z-gate.z});
        lots.insert({(gate+curb)*.5f,forward,rf::cross({0,1,0},forward),5.f,rf::flatDistance(gate,curb)});
        parks[i]={plot,link.street,{gate,curb}};
    }
    return parks;
}

// Fit large sheds first. The second pass fills narrow street frontages
// and keeps an access strip between every loading door and its street.
// The active cranes, container fingers and existing depots have exclusive
// use of the strips beyond the two quay roads.
inline std::vector<Site> portSites(const CityLayout& city,Parcels& lots) {
    std::vector<Site> result;
    std::vector<V3> hotels;
    constexpr V3 hotelSites[]{{3690,0,-3050},{3710,0,-3460},{3310,0,-3800},
                               {3540,0,-3660},{3270,0,-3070},{2840,0,-3700}};
    for (int pass=0;pass<3;++pass) for (unsigned id=0;id<city.streets().size();++id) {
        const auto& road=city.streets()[id];
        const auto mid=road.at(road.length*.5f);
        if (mid.x<2330 || mid.z>-2340 || mid.x>3790 || mid.z<-4030 ||
            road.rampDirection || road.kind==StreetKind::Bridge || road.length<37.f) continue;
        const float spacing=pass==0?62.f:pass==1?39.f:25.f;
        const float begin=city.junctions()[road.junctions[0]].radius+4.f;
        const float end=road.length-city.junctions()[road.junctions[1]].radius-4.f;
        const int slots=std::max(1,int((end-begin)/spacing+.27f));
        for (float side:{-1.f,1.f}) for (int j=0;j<slots;++j) {
            const unsigned seed=41923u+id*129871u+unsigned(j)*9173u+unsigned(pass)*6641u+(side>0?5371u:0u);
            const float length=(end-begin)/float(slots);
            const float station=begin+length*(j+.50f);
            const float width=std::min(length-6.f,spacing*(.70f+.18f*random01(seed+17u)));
            if (width<16.f) continue;
            const float depth=(pass==0?35.f:pass==1?24.f:15.5f)*(.82f+.36f*random01(seed+19u));
            const float yard=pass==0?10.f:pass==1?6.6f:4.7f;
            const float edge=road.halfWidth+road.vergeWidth(station,side);
            const V3 front=road.lateral(station)*(-side),right=rf::cross({0,1,0},front);
            const V3 center=road.at(station,side*(edge+yard+depth*.5f));
            const float radius=std::hypot(width,depth)*.5f;
            if (center.x<2400 || center.z>-2470 || center.x>3764 || center.z<-3883 ||
                mapDistricts[relay::districtAt(center)].name!="SOUTHHAVEN" ||
                city.highway().reserves(center,radius+4.f) || city.railway().reserves(center,radius+1.f)) continue;
            const Parcel reserve{center+front*((yard-1.6f)*.5f),front,right,width+1.5f,depth+yard-1.6f};
            if (lots.occupied(reserve)) continue;
            Parcel plot{center,front,right,width,depth};
            float lo=1e6f,hi=-1e6f;
            const auto fits=[&] {
                const int nx=int(std::ceil(width/6.f)),nz=int(std::ceil(depth/6.f));
                for (int x=0;x<=nx;++x) for (int z=0;z<=nz;++z) {
                    const V3 p=plot.at((float(x)/nx-.5f)*(width+2.f),(float(z)/nz-.5f)*(depth+2.f));
                    if (p.x>3766 || p.z<-3885 || city.sidewalkClearance(p)<1.9f ||
                        city.waterDistance(p.x,p.z)<14.f || city.occupiesService(p,2.f)) return false;
                    const float h=city.elevation(p.x,p.z);
                    lo=std::min(lo,h);
                    hi=std::max(hi,h);
                    if (hi-lo>3.1f) return false;
                }
                return true;
            };
            if (!fits()) continue;
            plot.center.y=hi-.14f;
            auto door=plot.at(0,depth*.5f)+V3{0,BuildingDesign::base,0};
            auto curb=road.at(station,side*(edge-.20f));
            curb.y=city.elevation(curb.x,curb.z)+.025f;
            if (std::abs(door.y-curb.y)>yard*.26f || city.roadClearance((curb+door)*.5f)<.1f) continue;
            const bool hotel=width>27.f && depth>18.f && hi-lo<1.6f &&
                std::ranges::any_of(hotelSites,[&](V3 p){return rf::flatDistance(center,p)<132.f;}) &&
                std::ranges::none_of(hotels,[&](V3 p){return rf::flatDistance(center,p)<208.f;});
            if (hotel) hotels.push_back(center);
            Use kind=hotel?Use::Hotel:Use((seed/97u)%unsigned(Use::Hotel));
            if (width<28.f && (kind==Use::Silo || kind==Use::Processing)) kind=Use::ColdStore;
            lots.insert(reserve);
            result.push_back({plot,id,seed,{door,curb},kind,hi-lo+.62f});
        }
    }
    return result;
}

} // namespace relay::scenery::southhaven
