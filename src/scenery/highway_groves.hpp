#pragma once

#include "city/port.hpp"
#include "parcels.hpp"
#include "city/southern_ridge.hpp"
#include "city/forecourt.hpp"

namespace relay::scenery {

struct GroveTree {
    V3 foot;
    float height;
    unsigned seed;
};

// All cards, including their wind excursion, must fit in this cleared disc.
inline bool wildPlantingSite(const CityLayout& city,const Parcels& lots,V3 foot,float radius) {
    if (port::reserved(foot.x,foot.z,radius)) return false;
    const auto use=city.landUse(foot);
    if (use!=LandUse::City && use!=LandUse::Meadow) return false;
    const float verge=city.sidewalkClearance(foot);
    return verge>=radius+2.f && city.waterDistance(foot.x,foot.z)>=radius+2.f &&
        !city.occupiesService(foot,radius) && city_detail::forecourtEdge(city,foot,verge)>=radius &&
        !lots.occupied({foot,{0,0,1},{1,0,0},2.f*radius,2.f*radius});
}

struct VergePatch {
    V3 foot;
    float radius;
    unsigned seed;
};

// Broken drifts of tall grasses and shrubs. A shared phase within each
// stand gives long banks of growth interspersed with bare shoulders.
template<class Accept>
void planVergePatches(const CityLayout& city,const Parcels& lots,Accept accept) {
    unsigned section=0;
    for (const auto& road:city.highway().sections()) {
        ++section;
        if (!road.mainline()) continue;
        for (float side:{-1.f,1.f}) for (unsigned band=0;band<2;++band) {
            const unsigned origin=section*28731u+band*9973u+(side>0.f?197u:0u);
            for (float s=12.f;s<road.length()-12.f;s+=band?16.f:9.f) {
                const unsigned key=origin+unsigned(s)*5167u;
                const float patch=random01(origin+unsigned(s/79.f)*4523u);
                if (random01(key)<.068f+.55f*patch*patch) continue;
                const auto station=road.at(s+8.f*(random01(key+1)-.5f));
                const float drift=band?28.f+44.f*random01(key+2):8.f+6.f*patch+7.f*random01(key+2);
                const auto p=station.at(road.edge(station,side)+side*drift);
                const V3 foot{p.x,0.f,p.z};
                const float radius=5.f+3.1f*random01(key+3);
                if (wildPlantingSite(city,lots,foot,radius)) accept(VergePatch{foot,radius,key});
            }
        }
    }
}

// Sample the orchard-sized gaps between the viaduct and the first city
// blocks. Keep open sight lines between groups and leave the airport,
// cultivated rows, street furniture, driveways and walking routes alone.
template<class Accept>
void planHighwayGroves(const CityLayout& city,const Parcels& lots,Accept accept) {
    Parcels stems;
    unsigned section=0;
    for (const auto& road:city.highway().sections()) {
        ++section;
        if (!road.mainline()) continue;
        for (float side:{-1.f,1.f}) for (unsigned band=0;band<3;++band) {
            const unsigned origin=section*2654435761u+band*7043u+(side>0.f?149u:0u);
            // Keep the near shoulder continuous. Thin the two background
            // bands by whole stands where the longer network adds overlap.
            constexpr std::array keep{.75f,.31f,.12f};
            for (float s=17.f;s<road.length()-17.f;s+=51.f) {
                const unsigned key=origin+unsigned(s)*3407u;
                if (random01(key)<1.f-keep[band]) continue;
                const auto station=road.at(s+30.f*(random01(key+1)-.5f));
                const float drift=std::array{35.f,104.f,240.f}[band]+
                    std::array{48.f,126.f,234.f}[band]*(random01(key+2)-.5f);
                const auto anchor=station.at(road.edge(station,side)+side*drift);
                const float bearing=random01(key+3)*rf::pi;
                const V3 axis{std::cos(bearing),0,std::sin(bearing)},across{-axis.z,0,axis.x};
                const unsigned count=4u+unsigned(random01(key+4)*6.f);
                for (unsigned n=0;n<count;++n) {
                    const unsigned seed=key+n*2371u+501u;
                    const float turn=2.399963f*float(n);
                    const float reach=std::sqrt(float(n))*(6.1f+2.6f*random01(seed));
                    const auto p=anchor+(axis*(1.46f*std::cos(turn))+across*(.73f*std::sin(turn)))*reach;
                    const V3 foot{p.x,0.f,p.z};
                    const float height=(n<3?10.3f:5.2f)+6.5f*random01(seed+1);
                    if (!wildPlantingSite(city,lots,foot,height*.64f+.6f)) continue;
                    const Parcel stem{foot,{0,0,1},{1,0,0},4.6f,4.6f};
                    if (!stems.occupied(stem) && accept(GroveTree{foot,height,seed})) stems.insert(stem);
                }
            }
        }
    }
}

// Combine the mountain woodlands with the existing tiled canopy buffers.
// Vary the stand density across gullies, leaving the steep ledges and
// the view fan between the lookout and the sign free of trees.
template<class Accept>
void planRidgeGroves(const CityLayout& city,const Parcels& lots,Accept accept) {
    for (unsigned row=0;row<121;++row) for (unsigned column=0;column<106;++column) {
        const unsigned seed=733427u+row*117883u+column*31357u;
        const float x=-4504.f+20.f*(float(column)+random01(seed));
        const float z=-4504.f+20.f*(float(row)+random01(seed+1));
        if (!southern::inHills(x,z)) continue;
        const float density=.48f+.18f*std::sin(.019f*x-.009f*z)+.21f*std::sin(.034f*z+.017f*x);
        if (random01(seed+2)>density) continue;
        const auto count=1u+unsigned(random01(seed+3)*3.f);
        for (unsigned i=0;i<count;++i) {
            const unsigned key=seed+127u*i+913u;
            const float turn=2.399963f*float(i)+random01(seed+4)*6.283185f;
            const float reach=i?11.f+random01(key)*13.f:0.f;
            const V3 p{x+std::sin(turn)*reach,0,z+std::cos(turn)*reach};
            if (p.x>southern::signX-100.f && p.x<southern::lookoutX+19.f &&
                std::abs(p.z-southern::signZ)<91.f) continue;
            const float height=7.f+10.f*random01(key+1);
            const float radius=height*.64f+.6f;
            if (!wildPlantingSite(city,lots,p,radius) || city.highway().reserves(p,radius) ||
                city.railway().reserves(p,radius)) continue;
            const float dx=city.elevation(p.x+2.f,p.z)-city.elevation(p.x-2.f,p.z);
            const float dz=city.elevation(p.x,p.z+2.f)-city.elevation(p.x,p.z-2.f);
            if (dx*dx+dz*dz>7.84f) continue;
            accept(GroveTree{p,height,key});
        }
    }
}

void highwayGroves(Art&,const CityLayout&,const Parcels&);

} // namespace relay::scenery
