#include "city/salvage_sites.hpp"
#include "city/stadium.hpp"
#include "city/port.hpp"
#include "parcels.hpp"
#include "city/southern_ridge.hpp"
#include "northstar.hpp"
#include "neighborhood_models.hpp"
#include "architecture.hpp"
#include "city_queue.hpp"
#include "complex_frontages.hpp"
#include "district_design.hpp"
#include "facilities.hpp"
#include "industrial.hpp"
#include "landmarks.hpp"
#include "palisade_row.hpp"
#include "props.hpp"
#include "roads.hpp"
#include "residential_yards.hpp"
#include "sign_atlas.hpp"
#include "storefronts.hpp"
#include "vegetation.hpp"

#include <algorithm>
#include <cstdio>

namespace relay::scenery {

Parcels cityBlocks(Art& a,const CityLayout& city,const LoadingProgress& progress) {
    // All sweeps use the full street array as their denominator, including
    // skipped streets. Sample before filtering so sparse areas keep updating.
    const auto sweep=[&](unsigned street,std::string_view phase,float begin,float span) {
        if (street%16u!=0u) return;
        if (progress) progress(phase,begin+span*(float(street)/float(city.streets().size())));
        else if (a.loadHeartbeat) a.loadHeartbeat();
    };
    Parcels lots;
    for (const auto& yard:salvage_sites::yards) {
        const float length=yard.streetDistance+salvage_sites::depth;
        lots.insert({yard.at(salvage_sites::depth-length*.5f,0,0),
            {1,0,0},{0,0,1},2.f*salvage_sites::halfLength+6.f,length+4.f});
    }
    const auto reserve=[&](stadium::Pad site) {
        lots.insert({{(site.x0+site.x1)*.5f,site.level,(site.z0+site.z1)*.5f},
            {0,0,1},{1,0,0},site.x1-site.x0+6.f,site.z1-site.z0+6.f});
    };
    for (auto pad:stadium::lots) reserve(pad);
    for (auto drive:stadium::drives) reserve(drive);
    ElevationPlan elevations;
    NeighborhoodModels neighborhoodModels(a);
    struct Rooftop { Parcel plot; float height; unsigned seed; };
    std::vector<Rooftop> advertisingRoofs;
    const auto streetFootprint=[](const CityStreet& road,float distance,float side,float width,float depth,float setback) {
        const V3 front=road.lateral(distance)*(-side);
        const auto p=road.at(distance,side*(road.halfWidth+road.vergeWidth(distance,side)+setback+depth*.5f));
        return Parcel{p,front,rf::cross({0,1,0},front),width,depth};
    };
    const auto survey=[&](Parcel& plot) {
        plot.center.y=city.elevation(plot.center.x,plot.center.z)-.20f;
    };
    const auto streetSide=[&](const CityStreet& road,float distance,float side,float width,float depth,float setback=2.6f) {
        auto plot=streetFootprint(road,distance,side,width,depth,setback);
        survey(plot);
        return plot;
    };
    const auto clearance=[&](const Parcel& parcel,float edgePad=.84f,float vergeGap=.61f) {
        const float reach=std::hypot(parcel.width,parcel.depth)*.5f;
        if (port::reserved(parcel.center.x,parcel.center.z,reach) || northstar::reserved(parcel.center,reach) ||
            std::hypot(parcel.center.x-southern::signX,parcel.center.z-southern::signZ)<235.f+reach ||
            airport::contains(parcel.center,airport::residentialSetback+reach) ||
            city.railway().reserves(parcel.center,reach+.6f) ||
            city.highway().reserves(parcel.center,reach+2.6f))
            return false;
        for (auto x:{-1.f,0.f,1.f}) {
            for (auto z:{-1.f,0.f,1.f}) {
                const V3 p=parcel.at(x*(parcel.width*.5f+edgePad*.845f),z*(parcel.depth*.5f+edgePad));
                const auto use=city.landUse(p);
                if (city.sidewalkClearance(p)<vergeGap || city.waterDistance(p.x,p.z)<9.f ||
                    (use==LandUse::Civic || use==LandUse::Airport)) return false;
            }
        }
        return true;
    };
    const auto fits=[&](const Parcel& parcel,float edgePad=.84f,float vergeGap=.61f) {
        return !lots.occupied(parcel) && clearance(parcel,edgePad,vergeGap);
    };
    const auto projectAccess=[&](const Parcel& plot,const CityStreet& road,float doorOffset,
                                 float maxLength,float halfWidth) -> std::optional<Frontage> {
        auto door=plot.at(doorOffset,plot.depth*.50f+.07f);
        const auto [along,offset]=road.project(door);
        const float side=offset<0.f?-1.f:1.f;
        if (along<city.junctions()[road.junctions[0]].radius ||
            along>road.length-city.junctions()[road.junctions[1]].radius) return {};
        const float verge=road.vergeWidth(along,offset);
        if (verge<.60f) return {};
        auto curb=road.at(along,side*(road.halfWidth+verge-.23f));
        const float length=rf::flatDistance(door,curb);
        if (length<.82f || length>maxLength) return {};
        const auto forward=rf::normalized(V3{curb.x-door.x,0.f,curb.z-door.z});
        if (rf::dot(forward,plot.front)<.87f) return {};
        const auto right=rf::cross(V3{0,1,0},forward);
        const Parcel walk{(door+curb)*.5f,forward,right,halfWidth*2.f,length};
        if (lots.occupied(walk) || northstar::reserved(walk.center,std::hypot(walk.depth,walk.width)*.5f)) return {};
        return Frontage{{door,curb},walk};
    };
    const auto finishAccess=[&](const Parcel& plot,Frontage access) -> std::optional<Frontage> {
        auto& [door,curb]=access.line;
        const auto right=access.walk.right;
        const float halfWidth=access.walk.width*.5f;
        const auto sections=unsigned(std::max(2.f,std::ceil(access.walk.depth/1.85f)));
        for (unsigned step=0;step<=sections;++step) {
            const auto center=rf::mix(door,curb,float(step)/float(sections));
            const auto left=center-right*halfWidth,rightEdge=center+right*halfWidth;
            if (city.roadClearance(left)<.10f || city.roadClearance(rightEdge)<.10f ||
                city.occupiesService(center,halfWidth+.25f) || city.waterDistance(center.x,center.z)<8.f)
                return {};
        }
        door.y=std::max(city.elevation(door.x,door.z)+.032f,plot.center.y+BuildingDesign::base);
        curb.y=a.pavingGrid.elevation(city,curb)+.021f;
        return access;
    };
    const auto accessFor=[&](const Parcel& plot,const CityStreet& road,float doorOffset,
                             float maxLength=19.f,float halfWidth=.63f) -> std::optional<Frontage> {
        const auto approach=projectAccess(plot,road,doorOffset,maxLength,halfWidth);
        if (!approach) return {};
        return finishAccess(plot,*approach);
    };
    const auto paveAccess=[&](const Frontage& access,Finish surface=CityWalk,bool levelEntrance=true,
                              std::optional<V3> houseFront={}) {
        lots.insert(access.walk);
        if (a.deferred) {
            a.deferred->add(access.walk.center,[&a,&city,access,surface,levelEntrance,houseFront] {
                paveStreetAccess(a,city,access,surface,levelEntrance,houseFront);
            });
        } else paveStreetAccess(a,city,access,surface,levelEntrance,houseFront);
    };
    const auto place=[&](const Parcel& plot,SceneryLayer layer,const auto& build,unsigned buildingLod=~0u) {
        placeParcel(a,plot,layer,build,buildingLod);
    };
    const auto streetId=[&](const CityStreet& road) { return unsigned(&road-city.streets().data()); };
    const auto serviceAccess=[&](V3 door,RoadPoint approach,float side) {
        const auto& road=city.streets()[approach.street];
        auto sidewalk=road.at(approach.along,side*(road.halfWidth+road.vergeWidth(approach.along,side)-.24f));
        sidewalk.y=a.pavingGrid.elevation(city,sidewalk)+.022f;
        return MapStreetAccess{door,sidewalk};
    };
    const auto mapBuilding=[&](const Parcel& plot,bool landmark,unsigned sourceStreet) {
        a.art.mapBuildings.push_back({plot.center,plot.front,plot.right,plot.width*.5f,plot.depth*.5f,
            landmark,{},sourceStreet});
    };
    const auto prepareFoundation=[&](Parcel& plot,BuildingDesign& design) {
        float low=plot.center.y,high=plot.center.y;
        // A corner-only check misses the cut where the verge blends into
        // a slope. Include both physical terrain and the visible paving mesh.
        if (southern::inHills(plot.center.x,plot.center.z)) {
            const int nx=int(std::ceil(plot.width/1.8f)),nz=int(std::ceil(plot.depth/1.8f));
            for (int i=0;i<=nx;++i) for (int j=0;j<=nz;++j) {
                const auto p=plot.at((plot.width+.18f)*(float(i)/nx-.5f),(plot.depth+.18f)*(float(j)/nz-.5f));
                const float ground=city.elevation(p.x,p.z),mesh=a.pavingGrid.elevation(city,p);
                low=std::min({low,ground,mesh});
                high=std::max({high,ground,mesh});
            }
        } else for (float x:{-.5f,0.f,.5f}) {
            for (float z:{-.5f,.5f}) {
                const auto p=plot.at(plot.width*x,plot.depth*z);
                const float height=city.elevation(p.x,p.z);
                low=std::min(low,height);
                high=std::max(high,height);
            }
        }
        const bool terrace=design.kind==BuildingKind::House && plot.center.x<-3280.f && plot.center.z<-2730.f;
        if (high-low>(terrace?4.6f:3.1f)) return false;
        plot.center.y=high-.16f;
        design.foundation=high-low+.44f;
        design.quarter=quarterAt(plot.center);
        design.facadeOrdinal=unsigned(a.art.mapBuildings.size())+1u;
        return true;
    };
    const auto recordBuilding=[&](const Parcel& lot,const ParcelLayout& layout,const BuildingDesign& design,
                                  const Frontage& access,unsigned seed,unsigned street,unsigned buildingLod,
                                  bool dressBusiness=false,bool palisade=false) {
        const auto& plot=layout.main;
        // Claim the apron before later buildings, gardens or side streets
        // take this land. Taper the width on skewed and short frontages.
        auto entrance=access;
        if (!design.residential() && design.innerCityMajor && street<city.streets().size()) {
            const float dx=rf::dot(access.line.door-plot.center,plot.right);
            const float half=std::min(14.f,plot.width*.49f-std::abs(dx));
            for (float fraction:{1.f,.7f,.44f,.24f}) {
                const float width=half*fraction;
                if (width<=access.walk.width*.51f) break;
                const auto test=accessFor(plot,city.streets()[street],dx,access.walk.depth+.1f,width);
                if (!test) continue;
                entrance=*test;
                break;
            }
        }
        addBuildingSilhouette(a,plot,design,seed,buildingLod);
        lots.insert(lot);
        mapBuilding(plot,false,street);
        a.art.mapBuildings.back().streetAccess=access.line;
        a.art.mapBuildings.back().commercial=dressBusiness && design.kind==BuildingKind::Shop;
        const auto exterior=buildingFacadeAppearance(design,seed);
        auto& recorded=a.art.mapBuildings.back();
        recorded.facadeSeed=exterior.seed;
        recorded.facadeFamily=design.family;
        recorded.facadeFinish=unsigned(exterior.atlas);
        recorded.innerCityMajor=design.innerCityMajor;
        recorded.tower=design.kind==BuildingKind::Tower;
        recorded.roofHeight=design.height();
        const bool ridgeHome=design.kind==BuildingKind::House && southern::inHills(plot.center.x,plot.center.z);
        if (design.residential())
            paveAccess(entrance,palisade?RusticatedStone:ridgeHome?YardPavers:CityWalk,true,plot.front);
        else paveAccess(entrance,design.innerCityMajor?PlazaTerrazzo:CityWalk);
        if (layout.rearWing) {
            const auto& wing=*layout.rearWing;
            a.art.mapBuildings.back().rearWing=MapBuildingWing{wing.center,wing.width*.5f,wing.depth*.5f};
            addBuildingSilhouette(a,wing,design,seed,buildingLod,true);
        }
        const bool tower=design.kind==BuildingKind::Tower;
        const int podium=tower?towerPodium(design,seed):design.floors;
        ++a.art.buildingRoofForms[unsigned(design.roof.form)];
        if (city.landUse(plot.center)==LandUse::City || city.landUse(plot.center)==LandUse::Civic) {
            const bool glazed=design.largeWindows();
            const auto finish=design.family==FacadeFamily::Glass?tint(exterior.color,{.27f,.46f,.58f,1.f}):
                glazed?tint(exterior.color,{.48f,.56f,.59f,1.f}):colored(exterior.color,.57f);
            const float yaw=std::atan2(plot.front.x,plot.front.z);
            const auto proxy=[&](V3 center,float w,float h,float d) {
                a.art.reflectionBoxes.push_back({plot.center+rf::rotate(center,yaw),
                    {w*.5f,h*.5f,d*.5f},yaw,finish,glazed?(design.family==FacadeFamily::Glass?.52f:.33f):.17f});
            };
            const float baseHeight=BuildingDesign::base+design.floorHeight*float(podium);
            if (infillMidrise(design)) {
                const InfillEnvelope block(design,infillStyle(design,exterior.seed),plot.width,plot.depth);
                proxy({0,block.shoulder*.5f,0},plot.width,block.shoulder,plot.depth);
                if (block.lower<design.floors)
                    proxy(block.offset+V3{0,(block.shoulder+baseHeight)*.5f,0},
                        block.width,baseHeight-block.shoulder,block.depth);
            } else proxy({0,baseHeight*.5f,0},plot.width,baseHeight,plot.depth);
            if (tower) {
                const auto sections=towerSections(plot.width,plot.depth,design,podium,seed);
                a.art.steppedTowers+=unsigned(sections[1].floors>0);
                for (const auto& section:sections) {
                    if (section.floors==0) continue;
                    const float height=design.floorHeight*float(section.floors);
                    proxy(section.offset+V3{0,BuildingDesign::base+design.floorHeight*float(section.start)+height*.5f,0},
                        section.width,height,section.depth);
                }
            }
        }
        ++a.art.buildings;
        a.art.outerBuildings+=unsigned(city.landUse(plot.center)!=LandUse::City);
        a.art.towers+=unsigned(tower);
        a.art.highRises+=unsigned(design.height()>=120.f);
        a.art.tallestBuilding=std::max(a.art.tallestBuilding,design.height());
    };
    const auto fitYards=[&](const Parcel& house,float setback,unsigned seed) -> std::optional<ResidentialYards> {
        const float front=std::max(1.02f,setback-.80f);
        const float depth=rf::mix(4.0f,7.2f,random01(seed+3877u));
        for (const float back:{depth,3.55f,2.65f}) {
            const auto yards=reserveYards(house,front,back);
            const float reach=std::hypot(yards.property.width,yards.property.depth)*.5f;
            if (fits(yards.property,.09f,.29f) && !city.occupiesService(yards.property.center,reach+.50f))
                return yards;
        }
        return {};
    };
    const auto landscapeYards=[&](const Parcel& plot,const ResidentialYards& yards,const Frontage& access,
                                  const BuildingDesign& design,unsigned seed) {
        const auto render=[&a,&city,plot,yards,access,design,seed] {
            buildResidentialYards(a,city,plot,yards,access,design,seed);
        };
        if (a.deferred) a.deferred->add(yards.property.center,render);
        else render();
        ++a.art.residentialYards;
    };
    for (const auto& garage:city.garages()) {
        const float w=garage.buildingHalfWidth(),d=garage.buildingDepth(),plotDepth=d+garage.apron;
        lots.insert({garage.at(0.f,(garage.apron-d)*.5f),garage.outward,garage.right,2.f*w+.6f,plotDepth});
        for (const bool detail:{false,true})
            place({garage.door,garage.outward,garage.right,2.f*w,d},
                detail?SceneryLayer::ArchitectureDetail:SceneryLayer::Buildings,[&] { driveInGarage(a,city,garage,detail); });
        const float bayWidth=garage.residence()?GarageSite::homeGarageHalfWidth:w;
        const float bayDepth=garage.residence()?GarageSite::homeGarageDepth:d;
        mapBuilding({garage.at(0.f,-bayDepth*.5f),garage.outward,garage.right,2.f*bayWidth,bayDepth},
            true,garage.approach.street);
        a.art.mapBuildings.back().streetAccess=serviceAccess(garage.door,garage.approach,garage.streetSide);
        ++a.art.buildings;
        if (garage.residence()) {
            const auto& road=city.streets()[garage.approach.street];
            const auto cottage=garage.at(GarageSite::cottageX,GarageSite::cottageZ);
            // The covered porch already extends 1.37 m from the wall.
            auto entry=garage.at(GarageSite::cottageX,GarageSite::cottageZ+GarageSite::cottageHalfDepth+1.37f+.07f);
            entry.y=city.elevation(cottage.x,cottage.z)+.30f;
            const RoadPoint frontage{garage.approach.street,road.project(entry).along};
            mapBuilding({garage.at(GarageSite::cottageX,GarageSite::cottageZ),garage.outward,garage.right,
                2.f*GarageSite::cottageHalfWidth,2.f*GarageSite::cottageHalfDepth},true,frontage.street);
            const auto line=serviceAccess(entry,frontage,garage.streetSide);
            a.art.mapBuildings.back().streetAccess=line;
            auto delta=line.sidewalk-entry;
            delta.y=0.f;
            if (rf::length(delta)>.30f && rf::dot(delta,garage.outward)>0.f) {
                const auto forward=rf::normalized(delta);
                const Parcel walk{(entry+line.sidewalk)*.5f,forward,rf::cross(V3{0,1,0},forward),1.3f,rf::length(delta)};
                paveStreetAccess(a,city,Frontage{line,walk},FoundryPaving,true,garage.outward);
            }
            ++a.art.buildings;
        }
    }
    for (const auto& site:city.fuelSites()) {
        if (site.name.empty()) continue;
        const float plotDepth=FuelSite::depth+site.apron;
        lots.insert({site.at(0.f,(site.apron-FuelSite::depth)*.5f),site.outward,site.right,
            2.f*FuelSite::halfWidth+.8f,plotDepth+.6f});
        place({site.forecourt,site.outward,site.right,2.f*FuelSite::halfWidth,FuelSite::depth},
            SceneryLayer::Buildings,[&] { fuelStation(a,city,site); });
        mapBuilding({site.at(0.f,FuelSite::shopZ),site.outward,site.right,FuelSite::shopWidth,FuelSite::shopDepth},true,
            site.approach.street);
        const auto entrance=site.at(.94f,FuelSite::shopZ+FuelSite::shopDepth*.5f+.09f)+V3{0,.267f,0};
        a.art.mapBuildings.back().streetAccess=serviceAccess(entrance,site.approach,site.streetSide);
        ++a.art.buildings;
    }
    for (const auto& site:city.destinationSites()) {
        const float reach=site.commercial()?site.apron:0.f;
        lots.insert({site.at(0.f,(reach-site.depth)*.5f),site.outward,site.right,
            site.halfWidth*2.f,site.depth+reach});
    }
    const auto& paddock=city.streetBetween(182,183);
    for (const bool pit:{true,false}) {
        const float side=pit?1.f:-1.f;
        const float station=pit?145.f:orchardGrandstandAccess,depth=pit?11.2f:8.4f,width=pit?66.f:44.f;
        const float setback=pit?20.60f:14.5f;
        auto plot=streetSide(paddock,station,side,width,depth,
            setback-paddock.halfWidth-paddock.vergeWidth(station,side));
        BuildingDesign foundation{};
        if (!fits(plot) || !prepareFoundation(plot,foundation)) continue;
        const auto access=accessFor(plot,paddock,pit?width/16.f:0.f,20.f);
        if (!access) continue;
        for (const bool detail:{false,true})
            place(plot,detail?SceneryLayer::ArchitectureDetail:SceneryLayer::Buildings,[&] {
                if (pit) orchardPitBuilding(a,width,depth,detail);
                else orchardGrandstand(a,width,depth,detail);
            });
        lots.insert(plot);
        mapBuilding(plot,true,streetId(paddock));
        a.art.mapBuildings.back().streetAccess=access->line;
        paveAccess(*access);
        ++a.art.buildings;
        ++a.art.outerBuildings;
    }
    struct LandmarkSite { unsigned start,end; District district; float width,depth; };
    constexpr std::array sites{
        LandmarkSite{13,14,District::Westbank,16.4f,11.1f},
        LandmarkSite{164,156,District::Eastbank,15.0f,10.2f},
        LandmarkSite{182,183,District::Orchard,13.5f,8.4f}
    };
    for (const auto& site:sites) {
        const auto& street=city.streetBetween(site.start,site.end);
        std::optional<Parcel> lot;
        std::optional<Frontage> access;
        for (float along:{29.f,42.f,55.f,68.f}) {
            for (const float side:{1.f,-1.f}) {
                if (along>street.length-13.f) continue;
                const auto plot=streetSide(street,along,side,site.width,site.depth);
                const auto use=city.landUse(plot.center);
                if ((use==LandUse::City || use==LandUse::Orchard) && fits(plot) &&
                    (access=accessFor(plot,street,0.f))) { lot=plot; break; }
            }
            if (lot) break;
        }
        if (!lot) continue;
        place(*lot,SceneryLayer::Buildings,[&]{ districtLandmark(a,site.width,site.depth,site.district,false); });
        place(*lot,SceneryLayer::ArchitectureDetail,[&]{ districtLandmark(a,site.width,site.depth,site.district,true); });
        lots.insert(*lot);
        mapBuilding(*lot,true,streetId(street));
        a.art.mapBuildings.back().streetAccess=access->line;
        paveAccess(*access);
        ++a.art.buildings;
        if (city.landUse(lot->center)!=LandUse::City) ++a.art.outerBuildings;
    }
    const auto& avenue=city.streetBetween(foundryWestJunction,6);
    constexpr std::array stations{27.f,40.f,63.f,84.f};
    for (unsigned index=0;index<stations.size();++index) {
        const bool landmark=index==0;
        const float preferred=index%2u?-1.f:1.f;
        std::optional<Parcel> lot;
        std::optional<Frontage> access;
        for (const float shift:{0.f,12.f,-9.f,23.f}) {
            for (const float side:{preferred,-preferred}) {
                const auto plot=streetSide(avenue,stations[index]+shift,side,landmark?16.3f:12.1f,landmark?12.5f:9.1f);
                if (city.landUse(plot.center)==LandUse::City && fits(plot) &&
                    (access=accessFor(plot,avenue,0.f))) { lot=plot; break; }
            }
            if (lot) break;
        }
        if (!lot) continue;
        for (const bool details:{false,true}) {
            place(*lot,details?SceneryLayer::ArchitectureDetail:SceneryLayer::Buildings,[&] {
                if (landmark) clockHouse(a,lot->width,lot->depth,details);
                else foundryStore(a,lot->width,lot->depth,index-1,details);
            });
        }
        lots.insert(*lot);
        mapBuilding(*lot,true,streetId(avenue));
        a.art.mapBuildings.back().streetAccess=access->line;
        paveAccess(*access);
        ++a.art.buildings;
    }

    struct SkylineSite { unsigned from,to; float width,depth; int floors; Color color; };
    constexpr std::array skyline{
        SkylineSite{83,279,31.f,27.5f,55,{.67f,.79f,.85f,1}},
        SkylineSite{89,280,28.f,25.5f,49,{.83f,.78f,.68f,1}},
        SkylineSite{12,277,29.5f,25.f,58,{.75f,.81f,.842f,1}},
        SkylineSite{22,277,24.5f,22.5f,42,{.83f,.74f,.65f,1}},
        SkylineSite{5,6,24.5f,23.f,41,{.78f,.72f,.62f,1}},
        SkylineSite{6,7,24.f,28.f,46,{.724f,.80f,.84f,1}},
        SkylineSite{58,102,27.5f,25.f,46,{.83f,.795f,.74f,1}},
        SkylineSite{90,280,27.f,26.5f,48,{.64f,.75f,.83f,1}},
        SkylineSite{96,145,26.5f,25.f,40,{.73f,.835f,.86f,1}},
        // Mid-rise rows sit between the waterfront and the taller inland skyline.
        SkylineSite{54,55,22.4f,18.3f,21,{.64f,.75f,.83f,1}},
        SkylineSite{19,29,20.8f,19.5f,25,{.78f,.81f,.82f,1}},
        SkylineSite{88,117,21.5f,17.4f,24,{.68f,.78f,.86f,1}},
        SkylineSite{62,63,18.9f,16.9f,19,{.80f,.76f,.70f,1}},
        SkylineSite{93,112,22.0f,20.4f,23,{.68f,.77f,.82f,1}},
        SkylineSite{97,163,20.5f,19.0f,18,{.74f,.79f,.84f,1}},
        SkylineSite{120,158,24.3f,19.8f,26,{.72f,.81f,.88f,1}},
        SkylineSite{11,12,22.8f,21.5f,27,{.65f,.73f,.80f,1}}
    };
    for (unsigned index=0;index<skyline.size();++index) {
        const auto& site=skyline[index];
        const auto& road=city.streetBetween(site.from,site.to);
        const unsigned seed=176731u+index*311u;
        const auto doorOffset=[&](float width) {
            const auto grid=facadeGrid(width,BuildingKind::Tower,seed);
            return grid.bay(grid.door).center();
        };
        const auto selectPlot=[&]() -> std::optional<Parcel> {
            for (float scale:{1.23f,1.09f,1.f,.86f}) {
                for (float position:{.54f,.39f,.69f,.25f,.80f}) {
                    for (float side:{1.f,-1.f}) {
                        const auto plot=streetSide(road,position*road.length,side,site.width*scale,site.depth*scale,1.89f);
                        if (city.landUse(plot.center)==LandUse::City && fits(plot) &&
                            accessFor(plot,road,doorOffset(plot.width))) return plot;
                    }
                }
            }
            return std::nullopt;
        };
        auto plot=selectPlot();
        if (!plot) continue;
        BuildingDesign design{BuildingKind::Tower,site.color,site.floors+(index<9u?int(index%4u)*3:0),3.99f,1.f,TowerStyle::Standard,{}};
        if (!prepareFoundation(*plot,design)) continue;
        const auto access=accessFor(*plot,road,doorOffset(plot->width));
        if (!access) continue;
        design.character=districtDesign(city,plot->center,true).character;
        elevations.assign(design,seed,true);
        design.towerStyle=std::array{TowerStyle::Finned,TowerStyle::OpenCrown,TowerStyle::Braced}[index%3u];
        const auto buildingLod=a.buildingTile(plot->center);
        place(*plot,SceneryLayer::Buildings,[&] { building(a,plot->width,plot->depth,design,seed,true,false); },buildingLod);
        place(*plot,SceneryLayer::ArchitectureDetail,[&] { building(a,plot->width,plot->depth,design,seed,true,true); },
            buildingLod);
        place(*plot,SceneryLayer::CloseDetail,[&] { streetElevationFront(a,plot->width,plot->depth,design,seed); },buildingLod);
        ++a.art.refinedFronts;
        recordBuilding(*plot,{*plot,{}},design,*access,seed,streetId(road),buildingLod);
    }

    // Foundry Works occupies the connected factory streets west of the canal.
    constexpr std::array<std::array<unsigned,2>,12> foundryFrontage{{
        {4,5},{5,39},{3,39},{3,4},{3,40},{2,4},{4,23},{5,6},{6,7},{7,26},{23,26},{36,40}
    }};
    V3 industrialCenter{};
    unsigned industrialLots=0;
    for (unsigned arm=0;arm<foundryFrontage.size();++arm) {
        const auto [from,to]=foundryFrontage[arm];
        const auto& road=city.streetBetween(from,to);
        const auto roadId=streetId(road);
        for (const float side:{-1.f,1.f}) {
            const auto& plant=industrialPlants[(arm+unsigned(side>0.f))%industrialPlants.size()];
            const unsigned seed=26891u+roadId*2039u+unsigned(side>0.f)*149u;
            BuildingDesign design{BuildingKind::Workshop,plant.color,1,plant.height,1.f,TowerStyle::Standard,plant.roof};
            std::optional<Parcel> plot;
            std::optional<Frontage> access;
            for (float scale:{1.f,.82f,.68f}) {
                for (const float station:{.38f,.64f,.51f,.27f,.76f}) {
                    auto lot=streetSide(road,road.length*station,side,plant.width*scale,plant.depth*scale,4.7f);
                    if (city.landUse(lot.center)!=LandUse::City || !fits(lot) || !prepareFoundation(lot,design))
                        continue;
                    const auto grid=facadeGrid(lot.width,BuildingKind::Workshop,seed);
                    access=accessFor(lot,road,grid.bay(grid.door).center(),13.f,.86f);
                    if (access) {
                        plot=lot;
                        break;
                    }
                }
                if (plot) break;
            }
            if (!plot) continue;
            elevations.assign(design,seed,true);
            const auto buildingLod=a.buildingTile(plot->center);
            place(*plot,SceneryLayer::Buildings,[&] { buildIndustrialPlant(a,*plot,design,plant,seed,false); },
                buildingLod);
            place(*plot,SceneryLayer::ArchitectureDetail,[&] {
                buildIndustrialPlant(a,*plot,design,plant,seed,true);
            },buildingLod);
            recordBuilding(*plot,{*plot,{}},design,*access,seed,roadId,buildingLod);
            a.art.mapBuildings.back().industrial=true;
            addIndustrialSilhouette(a,*plot,design,plant,buildingLod);
            industrialCenter+=plot->center;
            ++industrialLots;
        }
    }
    if (industrialLots) a.art.industrialDistrict=industrialCenter/float(industrialLots);

    // Reserve the connected Palisade Row frontages before generic infill claims them.
    const auto palisadeHub=city.junctions()[77].position;
    float palisadeDistance=1e12f;
    for (const auto& site:palisadeStreets) {
        const auto& road=city.streetBetween(site.from,site.to);
        const auto street=streetId(road);
        const float first=city.junctions()[road.junctions[0]].radius+6.6f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-6.6f;
        if (last-first<11.f) continue;
        const int slots=std::max(1,int(std::round((last-first)/19.f)));
        const float spacing=(last-first)/float(slots);
        for (int slot=0;slot<slots;++slot) for (const float side:{-1.f,1.f}) {
            const unsigned variant=unsigned(slot)+unsigned(side>0.f)*2u+site.to;
            auto lot=palisadeLot(street*35291u+unsigned(slot)*5947u+unsigned(side>0.f)*9811u,site.shops,variant);
            const float width=std::min(lot.width,spacing-1.6f);
            if (width<7.9f) continue;
            const float offset=rf::mix(.42f,.58f,random01(lot.seed+719u));
            const float along=first+(float(slot)+offset)*spacing;
            auto plot=streetSide(road,along,side,width,lot.depth,lot.setback);
            if (city.landUse(plot.center)!=LandUse::City || !fits(plot) || !prepareFoundation(plot,lot.design))
                continue;
            const auto access=accessFor(plot,road,lot.doorOffset(width));
            if (!access || (lot.design.residential() && !fitsResidentialApproach(city,a.pavingGrid,*access,plot.front))) continue;
            elevations.assign(lot.design,lot.seed,true,true);
            const bool shop=lot.design.kind==BuildingKind::Shop;
            const float distance=rf::flatDistance(plot.center,palisadeHub);
            const bool districtSign=shop && distance<palisadeDistance;
            if (districtSign) {
                a.art.palisadeCenter=access->line.sidewalk;
                palisadeDistance=distance;
            }
            const auto buildingLod=a.buildingTile(plot.center);
            place(plot,SceneryLayer::Buildings,[&] {
                building(a,width,plot.depth,lot.design,lot.seed,true,false,false);
                palisadeFront(a,width,plot.depth,lot.design,lot.seed,districtSign);
            },buildingLod);
            const auto details=[&a,plot,lot,buildingLod] {
                placeParcel(a,plot,SceneryLayer::ArchitectureDetail,[&] {
                    building(a,plot.width,plot.depth,lot.design,lot.seed,true,true,false);
                    palisadeDetails(a,plot.width,plot.depth,lot.design,lot.seed);
                },buildingLod);
            };
            if (a.deferred) a.deferred->add(plot.center,details);
            else details();
            recordBuilding(plot,{plot,{}},lot.design,*access,lot.seed,street,buildingLod,true,true);
            a.art.mapBuildings.back().palisadeRow=true;
            ++a.art.refinedFronts;
        }
    }
    // Reserve larger sites before smaller infill claims their frontage.
    // The full podium uses the same exclusions as ordinary parcels.
    constexpr std::array complexSizes{std::pair{82.f,54.f},std::pair{70.f,45.f},std::pair{60.f,37.f},
        std::pair{51.f,32.f}};
    std::vector<V3> complexes;
    for (const auto& road:city.streets()) {
        if (complexes.size()>=12u) break;
        if (road.plannedNeighborhood || road.rampDirection || road.airportAccess ||
            (road.kind!=StreetKind::Avenue && road.kind!=StreetKind::Local)) continue;
        const float first=city.junctions()[road.junctions[0]].radius+34.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-34.f;
        for (float along=first;along<last && complexes.size()<12u;along+=82.f) {
            const auto center=road.at(along);
            if (city.urbanDensity(center)<.57f || city.landUse(center)!=LandUse::City) continue;
            for (float side:{-1.f,1.f}) {
                if (complexes.size()>=12u) break;
                const unsigned index=unsigned(complexes.size());
                const unsigned seed=streetId(road)*37213u+unsigned(along*177.f)+
                    (side<0.f?31219u:9503u);
                for (auto [width,depth]:complexSizes) {
                    if (along<first-24.f+width*.50f || along>last+24.f-width*.50f) continue;
                    auto plot=streetSide(road,along,side,width,depth,6.65f);
                    if (std::ranges::any_of(complexes,[&](V3 p){return rf::flatDistance(p,plot.center)<155.f;}))
                        break;
                    if (!fits(plot,2.95f,1.10f)) continue;
                    const auto containsRoad=[&] {
                        // Sample the full pad. A diagonal path can cross a
                        // large lot between its centre and the corner checks.
                        const int across=int(std::ceil(width/5.f)),deep=int(std::ceil(depth/5.f));
                        for (int z=0;z<=deep;++z) for (int x=0;x<=across;++x) {
                            const auto p=plot.at(width*(float(x)/float(across)-.5f),
                                depth*(float(z)/float(deep)-.5f));
                            if (city.sidewalkClearance(p)<1.20f || city.waterDistance(p.x,p.z)<11.f ||
                                city.occupiesService(p,1.20f)) return true;
                        }
                        return false;
                    };
                    if (containsRoad()) continue;
                    const auto district=districtDesign(city,plot.center,road.kind==StreetKind::Avenue);
                    const bool tower=index%3u!=1u;
                    const auto kind=tower?BuildingKind::Tower:BuildingKind::Office;
                    const Color tint=districtPaint({.73f,.79f,.84f,1},district.palette);
                    const int floors=tower?28+int(seed%17u):8+int(seed%7u);
                    BuildingDesign design{kind,tint,floors,tower?4.12f:4.39f,1.f,
                        tower?std::array{TowerStyle::OpenCrown,TowerStyle::Finned,TowerStyle::Braced}[index%3u]:
                            TowerStyle::Standard,{RoofForm::Terrace,false,0.f,.13f}};
                    design.character=district.character;
                    if (!prepareFoundation(plot,design)) continue;
                    const auto grid=facadeGrid(width,kind,seed);
                    const auto access=accessFor(plot,road,grid.bay(grid.door).center(),18.f,1.62f);
                    if (!access) continue;
                    elevations.assign(design,seed,true);
                    const auto tile=a.buildingTile(plot.center);
                    place(plot,SceneryLayer::Buildings,[&] { building(a,width,depth,design,seed,true,false); },tile);
                    const auto details=[&a,plot,design,seed,index,tile] {
                        placeParcel(a,plot,SceneryLayer::ArchitectureDetail,[&] {
                            building(a,plot.width,plot.depth,design,seed,true,true,false);
                            complexFrontage(a,plot.width,plot.depth,design,seed,index);
                        },tile);
                    };
                    // Build facade lighting with its geometry before baking the city light field.
                    details();
                    recordBuilding(plot,{plot,{}},design,*access,seed,streetId(road),tile);
                    a.art.mapBuildings.back().commercial=true;
                    a.art.mapBuildings.back().landmark=true;
                    ++a.art.refinedFronts;
                    complexes.push_back(plot.center);
                    break;
                }
            }
        }
    }
    // Assemble the core before small parcels claim every frontage. Interleave
    // river, commercial and transit sites, retaining short views at the water.
    struct Cluster { V3 origin; float radius; int peak; unsigned limit; };
    const std::array clusters{
        Cluster{{286,0,356},329.f,57,14u},Cluster{{555,0,306},296.f,62,15u},
        Cluster{{42,0,-94},339.f,43,9u},Cluster{{493,0,55},290.f,48,9u},
        Cluster{city.railway().stations()[unsigned(RailStop::Central)].entrance,286.f,35,7u},
        Cluster{{-315,0,31},288.f,36,7u},Cluster{{748,0,395},280.f,32,5u}
    };
    for (const auto& cluster:clusters) {
        struct Opportunity { unsigned road; float along,rank; };
        std::vector<Opportunity> opportunities;
        for (unsigned index=0;index<city.streets().size();++index) {
            const auto& road=city.streets()[index];
            if (road.plannedNeighborhood || road.outskirts || road.rampDirection || road.airportAccess ||
                (road.kind!=StreetKind::Avenue && road.kind!=StreetKind::Local)) continue;
            const float first=city.junctions()[road.junctions[0]].radius+16.f;
            const float last=road.length-city.junctions()[road.junctions[1]].radius-16.f;
            for (float along=first;along<last;along+=39.f) {
                const auto point=road.at(along);
                const float distance=rf::flatDistance(cluster.origin,point);
                if (distance<cluster.radius)
                    opportunities.push_back({index,along,distance+(road.kind==StreetKind::Avenue?0.f:51.f)});
            }
        }
        std::stable_sort(opportunities.begin(),opportunities.end(),
            [](const auto& x,const auto& y) { return x.rank<y.rank; });
        unsigned filled=0;
        for (const auto& site:opportunities) {
            if (filled>=cluster.limit) break;
            const auto& road=city.streets()[site.road];
            const unsigned seed=site.road*49333u+unsigned(site.along*67.f)+37697u;
            bool accepted=false;
            for (const float side:{-1.f,1.f}) {
                for (const auto scale:{1.f,.82f,.67f}) {
                    const float w=rf::mix(30.f,44.f,random01(seed+1981u))*scale;
                    const float d=rf::mix(26.f,38.f,random01(seed+2921u))*scale;
                    const float setback=rf::mix(3.35f,6.6f,random01(seed+2881u));
                    auto plot=streetSide(road,site.along,side,w,d,setback);
                    if (city.landUse(plot.center)!=LandUse::City || !fits(plot,1.42f,1.25f) ||
                        city.occupiesService(plot.center,std::hypot(w,d)*.51f)) continue;
                    const auto close=[&](const MapBuilding& b) {
                        return b.tower && rf::flatDistance(plot.center,b.center)<64.f+.43f*w;
                    };
                    if (std::ranges::any_of(a.art.mapBuildings,close)) continue;
                    // Sample inside the pad too. A shallow diagonal road can
                    // miss all four corners. Preserve entrances and access.
                    bool clear=true;
                    for (int ix=-4;ix<=4 && clear;++ix) for (int iz=-4;iz<=4;++iz) {
                        const auto p=plot.at(float(ix)*w*.125f,float(iz)*d*.125f);
                        if (city.sidewalkClearance(p)<1.2f || city.waterDistance(p.x,p.z)<12.f ||
                            city.landUse(p)!=LandUse::City) { clear=false; break; }
                    }
                    if (!clear) continue;
                    const float water=city.waterDistance(plot.center.x,plot.center.z);
                    const float grade=1.f-rf::clamp(site.rank/cluster.radius);
                    const float peak=rf::mix(21.f,float(cluster.peak),.24f+.76f*grade);
                    const int levels=std::clamp(int(peak*rf::mix(.81f,1.11f,random01(seed+8527u))),
                        18,std::min(water<55.f?24:63,int(std::min(w,d)*1.61f)));
                    BuildingDesign design{BuildingKind::Tower,{.84f,.90f,.94f,1},levels,
                        rf::mix(3.71f,4.14f,random01(seed+1561u)),1.f,TowerStyle::Standard,{}};
                    if (!prepareFoundation(plot,design)) continue;
                    const auto grid=facadeGrid(w,design.kind,seed);
                    const auto access=accessFor(plot,road,grid.bay(grid.door).center(),18.f,1.64f);
                    if (!access) continue;
                    design.character=districtDesign(city,plot.center,true).character;
                    design.towerStyle=std::array{TowerStyle::OpenCrown,TowerStyle::Finned,TowerStyle::Braced,
                        TowerStyle::Standard,TowerStyle::Finned}[seed/317u%5u];
                    elevations.assign(design,seed,true);
                    const auto tile=a.buildingTile(plot.center);
                    place(plot,SceneryLayer::Buildings,[&]{building(a,w,d,design,seed,true,false);},tile);
                    place(plot,SceneryLayer::ArchitectureDetail,[&]{building(a,w,d,design,seed,true,true);},tile);
                    place(plot,SceneryLayer::CloseDetail,[&]{streetElevationFront(a,w,d,design,seed);},tile);
                    recordBuilding(plot,{plot,{}},design,*access,seed,site.road,tile);
                    ++a.art.refinedFronts;
                    ++filled;
                    accepted=true;
                    break;
                }
                if (accepted) break;
            }
        }
    }
    for (int pass=0;pass<3;++pass) {
        for (unsigned i=0;i<city.streets().size();++i) {
            const auto& road=city.streets()[i];
            sweep(i,"Placing city buildings",.06f+float(pass)*.10f,.10f);
            if (a.deferred && i%32u==0u) a.finishClusters();
            if (road.plannedNeighborhood || road.kind==StreetKind::Bridge || road.rampDirection ||
                (road.outskirts && pass>=2)) continue;
            const bool compact=road.outskirts;
            const bool avenue=road.kind==StreetKind::Avenue;
            if ((pass==0 && !avenue) || (pass==1 && avenue))
                continue;
            const float blockDensity=city.urbanDensity(road.at(road.length*.5f,0.f));
            const float coreInfill=smooth((blockDensity-.56f)/.38f);
            for (float side:{-1.f,1.f}) {
                const auto plan=quarterPlan(quarterAt(road.at(road.length*.5f)));
                const float step=plan.spacing*(road.outskirts?(avenue?32.f:44.f):
                    pass==2?rf::mix(16.1f,14.4f,coreInfill):avenue?25.6f:19.8f);
                const float phase=pass==2?step*.49f:random01(i*2539u+127u)*4.78f;
                const float first=city.junctions()[road.junctions[0]].radius+6.f;
                const float last=road.length-city.junctions()[road.junctions[1]].radius-6.f;
                for (float along=first+phase;along<last;along+=step) {
                    const unsigned seed=i*17957u+unsigned(along*97.f)+(side<0.f?12777u:531u)+unsigned(pass)*77377u;
                    const V3 verge=road.at(along,side*(road.halfWidth+12.f));
                    // Allocate hillside streets in the residential pass. It reserves both
                    // gardens and a full approach, without random farm workshops in between.
                    if (road.outskirts && southern::inHills(verge.x,verge.z)) continue;
                    const auto use=city.landUse(verge);
                    if (use==LandUse::Civic || use==LandUse::Airport) continue;
                    const float core=city.urbanDensity(verge);
                    const bool orchard=use==LandUse::Orchard;
                    const bool suburban=use!=LandUse::City;
                    const auto district=districtDesign(city,verge,avenue);
                    const float select=random01(seed+167u);
                    const bool rural=road.outskirts && core<.13f;
                    if (road.outskirts && random01(seed+7103u)>.07f+.85f*smooth(core/.42f)) continue;
                    BuildingKind kind=BuildingKind::House;
                    if (rural) {
                        if (select<.52f) kind=BuildingKind::Workshop;
                    } else if (orchard) {
                        // Keep the orchard rows intact beyond the houses and farm workshops along the roadside.
                        if ((road.kind==StreetKind::Orchard && pass==2) ||
                            (road.kind==StreetKind::Orchard && select>.68f)) continue;
                        kind=select<.18f?BuildingKind::Workshop:
                             select<.25f && road.kind!=StreetKind::Orchard?BuildingKind::Shop:BuildingKind::House;
                    } else if (suburban) {
                        kind=avenue && select<.22f?BuildingKind::Shop:select<.33f?BuildingKind::Rowhouse:
                            avenue && select>.88f?BuildingKind::Apartments:BuildingKind::House;
                    } else {
                        kind=districtBuilding(district.character,select,core,avenue,!compact && pass<2);
                    }
                    struct Shape {
                        float width,depth,span,floorHeight;
                        int minFloors,variedFloors;
                        std::array<Color,3> paint;
                    };
                    constexpr std::array<Shape,7> styles{{
                        {8.1f,8.4f,5.f,2.91f,1,2,{{{.78f,.89f,.85f,1},{.81f,.65f,.50f,1},{.66f,.74f,.86f,1}}}},
                        {8.3f,12.f,6.f,3.32f,2,3,{{{.86f,.74f,.63f,1},{.79f,.62f,.52f,1},{.62f,.56f,.50f,1}}}},
                        {12.1f,14.f,9.f,3.41f,3,5,{{{.86f,.78f,.70f,1},{.60f,.69f,.78f,1},{.74f,.59f,.49f,1}}}},
                        {10.3f,11.9f,7.f,4.02f,2,4,{{{.93f,.82f,.65f,1},{.74f,.70f,.65f,1},{.61f,.75f,.71f,1}}}},
                        {11.8f,12.f,8.f,4.59f,1,2,{{{.79f,.61f,.44f,1},{.66f,.77f,.74f,1},{.64f,.71f,.82f,1}}}},
                        {12.7f,13.1f,8.f,3.69f,4,7,{{{.73f,.84f,.87f,1},{.68f,.75f,.73f,1},{.84f,.86f,.72f,1}}}},
                        {24.5f,23.2f,8.7f,3.92f,22,25,{{{.69f,.83f,.87f,1},{.83f,.76f,.61f,1},{.74f,.76f,.86f,1}}}}
                    }};
                    const auto& style=styles[unsigned(kind)];
                    const float fullWidth=(style.width+style.span*random01(seed+711u))*district.width;
                    const float fullDepth=(style.depth+style.span*random01(seed+2381u))*district.depth;
                    const float setback=kind==BuildingKind::House?3.1f+random01(seed+453u)*3.1f:
                        kind==BuildingKind::Workshop?std::max(3.55f,district.setback):district.setback;
                    auto plot=streetSide(road,along,side,fullWidth,fullDepth,setback);
                    if (!fits(plot)) {
                        if (suburban) continue;
                        plot=streetSide(road,along,side,fullWidth*.86f,fullDepth*.80f,setback);
                        if (!fits(plot)) continue;
                    }
                    const int extra=kind==BuildingKind::Office?14:kind==BuildingKind::Apartments?9:
                        kind==BuildingKind::Shop?7:kind==BuildingKind::Rowhouse?4:0;
                    int levels=rural?1:style.minFloors+int(random01(seed+5791u)*float(style.variedFloors))+
                        int(core*float(extra)*(suburban?.38f:1.f));
                    if (!suburban) {
                        // Lower shoulders at the promenade, taller blocks on inland avenues.
                        const float inland=smooth((city.waterDistance(plot.center.x,plot.center.z)-29.f)/86.f);
                        if (kind==BuildingKind::Tower)
                            levels=std::clamp(int(float(levels)*(.75f+.34f*inland)),18,
                                int(std::min(plot.width,plot.depth)*1.95f));
                        else if (kind==BuildingKind::Office || kind==BuildingKind::Apartments)
                            levels=std::max(3,int(float(levels)*rf::mix(.78f,1.17f,random01(seed+913u))+
                                (avenue?3.5f:1.55f)*core*inland));
                    }
                    const float shade=compact?.88f+.061f*float(seed/4817u%5u):.86f+.27f*random01(seed+3271u);
                    const Color coat=districtPaint(colored(style.paint[(seed/13u)%style.paint.size()],shade),district.palette);
                    BuildingDesign design{kind,coat,districtFloors(district.character,kind,levels),style.floorHeight,
                        1.f,TowerStyle::Standard,{}};
                    design.character=district.character;
                    if (!prepareFoundation(plot,design)) continue;
                    const auto footprint=planFootprint(plot,kind,rural,seed);
                    const auto& body=footprint.main;
                    const float width=body.width,depth=body.depth;
                    const auto facade=facadeGrid(width,kind,seed);
                    // The shared neighbourhood models all use the same odd
                    // prototype door side, regardless of the exterior palette.
                    const float door=compact?-.18f*width:facade.bay(facade.door).center();
                    auto access=accessFor(body,road,door);
                    if (!access) continue;
                    if (design.residential()) {
                        if (compact) {
                            // Match the vertical transform of the instanced doorstep.
                            auto& sill=access->line.door;
                            const float scale=design.height()/(BuildingDesign::base+infillFloor*float(design.floors));
                            sill.y=std::max(city.elevation(sill.x,sill.z)+.032f,body.center.y+BuildingDesign::base*scale);
                        }
                        if (!fitsResidentialApproach(city,a.pavingGrid,*access,body.front)) continue;
                    }
                    design.roof=planRoof(kind,width,depth,seed,rural);
                    if (kind==BuildingKind::Tower)
                        design.towerStyle=std::array{TowerStyle::Standard,TowerStyle::Finned,TowerStyle::Standard,
                            TowerStyle::OpenCrown,TowerStyle::Braced,TowerStyle::Standard}[seed/513u%6u];
                    const bool detail=!rural;
                    if (kind==BuildingKind::Tower && seed%4u!=0u)
                        design.towerStyle=quarterPlan(design.quarter).crown;
                    std::optional<ResidentialYards> yards;
                    if (suburban && kind==BuildingKind::House) {
                        yards=fitYards(plot,setback,seed);
                        if (!yards) continue;
                    }
                    elevations.assign(design,seed,!suburban);
                    const auto buildingLod=a.buildingTile(body.center);
                    if (compact) neighborhoodModels.place(body,design,seed,buildingLod);
                    else place(body,SceneryLayer::Buildings,[&] { building(a,width,depth,design,seed,detail,false); },
                        buildingLod);
                    if (footprint.rearWing) {
                        const auto& wing=*footprint.rearWing;
                        if (compact) neighborhoodModels.place(wing,design,seed,buildingLod,true);
                        else place(wing,SceneryLayer::Buildings,[&] { buildRearWing(a,wing.width,wing.depth,design,seed); },
                            buildingLod);
                    }
                    if (compact) {
                        ++a.art.refinedFronts;
                        recordBuilding(yards?yards->property:plot,footprint,design,*access,seed,i,buildingLod,true);
                        if (yards) landscapeYards(plot,*yards,*access,design,seed);
                        if (!rural && width>=8.8f && design.height()<=22.f &&
                            (kind==BuildingKind::Shop || kind==BuildingKind::Workshop || kind==BuildingKind::Office))
                            advertisingRoofs.push_back({body,design.height(),seed});
                        continue;
                    }
                    const auto frontage=[&a,body,width,depth,design,seed,buildingLod] {
                        placeParcel(a,body,SceneryLayer::CloseDetail,[&] { streetElevationFront(a,width,depth,design,seed); },
                            buildingLod);
                    };
                    if (a.deferred) a.deferred->add(body.center,frontage);
                    else frontage();
                    ++a.art.refinedFronts;
                    place(body,SceneryLayer::ArchitectureDetail,[&] {
                        buildingFacadeFixtures(a,width,depth,design,seed);
                        if (kind==BuildingKind::Shop) {
                            const auto shopDistrict=districtAt(city,plot.center);
                            streetFront(a,width,depth,seed,shopDistrict);
                            storefront(a,width,depth,design.height(),seed,shopDistrict);
                        }
                    },buildingLod);
                    const auto interiors=[&a,&city,body,width,depth,design,kind,seed,detail,suburban,setback,door,orchard,coat,buildingLod] {
                        placeParcel(a,body,SceneryLayer::ArchitectureDetail,[&] {
                            building(a,width,depth,design,seed,detail,true,false);
                            if (detail && !suburban && (kind==BuildingKind::House || kind==BuildingKind::Rowhouse)) {
                                const auto yard=[&](float x,float z) {
                                    const auto p=body.at(x,z);
                                    return V3{x,city.elevation(p.x,p.z)-body.center.y+.032f,z};
                                };
                                const float edge=depth*.5f,sidewalk=edge+setback;
                                const auto garden=[&](float left,float right) {
                                    const float stride=(sidewalk-edge)/4.f;
                                    for (int slice=0;slice<4;++slice) {
                                        const float near=edge+stride*float(slice),far=near+stride;
                                        const Color tone=colored({.88f,.91f,.81f,1},.89f+.08f*float(slice%2));
                                        a.bucket[orchard?OrchardLawn:Lawn].quad(yard(left,near),yard(right,near),yard(right,far),
                                            yard(left,far),tone,{0,1,0});
                                    }
                                };
                                garden(-width*.49f,door-.89f);
                                garden(door+.89f,width*.49f);
                                for (float x:{-.38f,.37f}) {
                                    if (std::abs(x*width-door)<1.32f) continue;
                                    auto p=yard(x*width,depth*.5f+.61f);
                                    a.cube(Timber,p+V3{0,.195f,0},{.88f,.38f,.56f},colored(coat,.80f));
                                    foliageCluster(a,p+V3{0,.48f,0},.35f,seed+unsigned(x>0),{.81f,.88f,.55f,1});
                                }
                            }
                        },buildingLod);
                    };
                    if (a.deferred) a.deferred->add(body.center,interiors);
                    else interiors();
                    recordBuilding(yards?yards->property:plot,footprint,design,*access,seed,i,buildingLod);
                    if (yards) landscapeYards(plot,*yards,*access,design,seed);
                    if (detail && width>=8.8f && design.height()<=22.f &&
                        (kind==BuildingKind::Shop || kind==BuildingKind::Workshop || kind==BuildingKind::Office))
                        advertisingRoofs.push_back({body,design.height(),seed});
                }
            }
        }
    }

    struct InfillStyle {
        BuildingKind kind;
        float width,depth,floorHeight;
        int floors,variety;
        std::array<Color,3> palette;
    };
    constexpr std::array infillStyles{
        InfillStyle{BuildingKind::Rowhouse,13.f,12.f,3.15f,2,3,
            {{{.84f,.72f,.62f,1},{.67f,.54f,.49f,1},{.72f,.73f,.68f,1}}}},
        InfillStyle{BuildingKind::Apartments,20.f,16.f,3.28f,4,4,
            {{{.74f,.79f,.79f,1},{.86f,.77f,.64f,1},{.79f,.62f,.53f,1}}}},
        InfillStyle{BuildingKind::Shop,17.f,14.f,3.83f,2,3,
            {{{.79f,.76f,.65f,1},{.68f,.78f,.77f,1},{.82f,.66f,.55f,1}}}},
        InfillStyle{BuildingKind::Office,21.f,19.f,3.62f,4,5,
            {{{.68f,.78f,.84f,1},{.75f,.84f,.81f,1},{.85f,.81f,.75f,1}}}},
        InfillStyle{BuildingKind::Workshop,19.f,18.f,4.14f,1,2,
            {{{.66f,.75f,.75f,1},{.81f,.68f,.54f,1},{.76f,.78f,.72f,1}}}}
    };
    const auto urbanPlot=[&](const Parcel& plot) {
        if (city.landUse(plot.center)!=LandUse::City || city.waterDistance(plot.center.x,plot.center.z)<20.f ||
            !fits(plot)) return false;
        const int across=std::max(2,int(std::ceil(plot.width/4.f)));
        const int back=std::max(2,int(std::ceil(plot.depth/4.f)));
        for (int x=0;x<=across;++x) for (int z=0;z<=back;++z) {
            const auto p=plot.at((float(x)/float(across)-.5f)*(plot.width+1.6f),
                (float(z)/float(back)-.5f)*(plot.depth+1.8f));
            if (city.landUse(p)!=LandUse::City || city.waterDistance(p.x,p.z)<17.f ||
                city.sidewalkClearance(p)<.95f) return false;
        }
        return true;
    };
    const auto dressFrontage=[&](const Parcel& plot,const BuildingDesign& design,unsigned seed,unsigned buildingLod) {
        const auto render=[&a,plot,design,seed,buildingLod] {
            placeParcel(a,plot,SceneryLayer::CloseDetail,[&] {
                if (design.kind==BuildingKind::House && southern::inHills(plot.center.x,plot.center.z))
                    ridgeFrontage(a,plot,design,seed);
                else frontageDetail(a,plot,design,seed);
            },buildingLod);
        };
        if (a.deferred) a.deferred->add(plot.center,render);
        else render();
    };
    // Fit each remaining gap from its curb. The second pass uses smaller
    // footprints on both the established and newly connected streets.
    for (unsigned pass=0;pass<2u;++pass) {
        for (unsigned i=0;i<city.streets().size();++i) {
            const auto& road=city.streets()[i];
            sweep(i,"Filling city blocks",.36f+float(pass)*.09f,.09f);
            if (a.deferred && i%32u==0u) a.finishClusters();
            if ((pass==0u && !road.plannedNeighborhood) || road.outskirts || road.rampDirection ||
                road.kind==StreetKind::Bridge || road.kind==StreetKind::Drag || road.circuit!=CircuitSection::None)
                continue;
            const float first=city.junctions()[road.junctions[0]].radius+4.3f;
            const float last=road.length-city.junctions()[road.junctions[1]].radius-4.3f;
            if (last-first<8.5f) continue;
            const bool avenue=road.kind==StreetKind::Avenue;
            const float spacing=pass==0u?(avenue?21.5f:17.2f):10.7f;
            const int count=std::max(1,int(std::round((last-first)/spacing)));
            const float slotWidth=(last-first)/float(count);
            for (float side:{-1.f,1.f}) for (int slot=0;slot<count;++slot) {
                const unsigned seed=i*26171u+pass*85933u+unsigned(slot)*14731u+(side>0.f?9749u:2903u);
                const float along=rf::mix(first,last,(float(slot)+rf::mix(.37f,.63f,random01(seed)))/float(count));
                const auto curb=road.at(along,side*(road.halfWidth+road.vergeWidth(along,side)));
                const float density=city.urbanDensity(curb);
                const float pick=random01(seed+5171u);
                const auto district=districtDesign(city,curb,avenue);
                const auto kind=districtBuilding(district.character,pick,density,avenue,false);
                const auto style=std::ranges::find(infillStyles,kind,&InfillStyle::kind);
                const auto& choice=style!=infillStyles.end()?*style:infillStyles.front();
                const float width=std::min(choice.width*district.width*rf::mix(.88f,1.23f,random01(seed+421u)),
                    slotWidth-1.6f);
                const float depth=choice.depth*district.depth*
                    rf::mix(.85f,1.23f,random01(seed+1297u))*(pass==0u?1.f:.74f);
                const float setback=district.setback*rf::mix(.84f,1.16f,random01(seed+1937u));
                auto plot=streetSide(road,along,side,width,depth,setback);
                if (!urbanPlot(plot)) {
                    plot=streetSide(road,along,side,std::max(6.6f,width*.81f),depth*.82f,setback);
                    if (!urbanPlot(plot)) continue;
                }
                const int levels=choice.floors+int(random01(seed+317u)*float(choice.variety))+
                    int(density*float(kind==BuildingKind::Office && pass==0u?11:kind==BuildingKind::Apartments?3:1));
                const auto hue=districtPaint(colored(choice.palette[seed/29u%choice.palette.size()],
                    rf::mix(.84f,1.13f,random01(seed+9397u))),district.palette);
                BuildingDesign design{choice.kind,hue,districtFloors(district.character,choice.kind,levels),
                    choice.floorHeight,1.f,TowerStyle::Standard,{}};
                design.character=district.character;
                if (!prepareFoundation(plot,design)) continue;
                const auto layout=planFootprint(plot,choice.kind,false,seed);
                const auto& body=layout.main;
                const auto access=accessFor(body,road,body.width*(seed%2u==0u?.18f:-.18f));
                if (!access || (design.residential() && !fitsResidentialApproach(city,a.pavingGrid,*access,body.front))) continue;
                design.roof=planRoof(choice.kind,body.width,body.depth,seed,false);
                elevations.assign(design,seed,true);
                const auto buildingLod=a.buildingTile(body.center);
                design.infill=true;
                neighborhoodModels.place(body,design,seed,buildingLod,false,true);
                if (layout.rearWing) neighborhoodModels.place(*layout.rearWing,design,seed,buildingLod,true,true);
                dressFrontage(body,design,seed,buildingLod);
                ++a.art.refinedFronts;
                recordBuilding(plot,layout,design,*access,seed,i,buildingLod,true);
            }
        }
    }

    constexpr std::array homePaint{
        Color{.92f,.85f,.70f,1},Color{.75f,.84f,.86f,1},Color{.84f,.72f,.60f,1},
        Color{.70f,.77f,.65f,1},Color{.83f,.77f,.72f,1},Color{.84f,.84f,.76f,1}
    };
    const auto placeOuterLot=[&](const CityStreet& road,unsigned street,float along,float side,
                                 unsigned seed,float spread,float slotWidth,bool pocket) {
        const auto station=road.at(along);
        const bool ridge=southern::inHills(station.x,station.z);
        // Keep stands of trees between groups of ridge homes. Do not pack
        // unused hillside frontage with a second row of tiny cottages.
        if (ridge && (pocket || random01(street*1337u+unsigned(along/100.f)*5923u)<.24f)) return false;
        // Larger homes on the rock benches need a broad retaining wall
        // and a shallower cut than the deep lots in the valley.
        const bool highland=ridge && station.x<-3300.f && station.z<-2750.f;
        if (highland && random01(seed+7167u)<.53f) return false;
        const bool villa=highland && slotWidth>15.f && random01(seed+8713u)<.52f;
        const float width=villa?std::min(slotWidth-2.1f,rf::mix(12.6f,15.4f,random01(seed+637u))):
            std::min(slotWidth-.92f,(pocket?rf::mix(7.7f,6.1f,spread):
            rf::mix(10.2f,8.35f,spread))*rf::mix(.87f,1.10f,random01(seed+637u)));
        const float depth=villa?rf::mix(8.7f,10.2f,random01(seed+927u)):std::min(13.45f,(pocket?rf::mix(9.8f,7.8f,spread):rf::mix(12.9f,10.3f,spread))*
            rf::mix(.89f,1.18f,random01(seed+927u)));
        const float setback=ridge?rf::mix(5.1f,7.3f,random01(seed+2591u)):
            (pocket?rf::mix(1.95f,3.8f,spread):rf::mix(3.1f,6.25f,spread))*rf::mix(.86f,1.14f,random01(seed+2591u));
        if (width<5.4f) return false;
        auto plot=streetSide(road,along,side,width,depth,setback);
        const float yard=setback-.83f;
        const Parcel lot{plot.center+plot.front*(yard*.5f),plot.front,plot.right,
            plot.width+.48f,plot.depth+yard};
        const float margin=std::hypot(lot.width,lot.depth)*.5f;
        if (lots.occupied(lot) || city.highway().reserves(lot.center,margin+1.6f) ||
            city.occupiesService(lot.center,margin+1.1f) || !fits(plot)) return false;
        for (float x:{-.5f,.5f}) for (float z:{-.5f,.5f}) {
            const auto corner=lot.at(x*lot.width,z*lot.depth);
            if (city.insideBeltway(corner) || city.sidewalkClearance(corner)<.18f ||
                city.waterDistance(corner.x,corner.z)<9.f || (pocket && city.landUse(corner)!=LandUse::Meadow))
                return false;
        }
        const auto district=districtDesign(city,plot.center,road.kind==StreetKind::Avenue);
        const bool depot=!ridge && !pocket && district.character==BuildingCharacter::Foundry && seed%4u==0u;
        const bool market=!ridge && !pocket && !depot && road.kind!=StreetKind::Orchard && seed%14u==0u;
        const auto kind=depot?BuildingKind::Workshop:market?BuildingKind::Shop:BuildingKind::House;
        const auto yards=kind==BuildingKind::House?fitYards(plot,setback,seed):std::nullopt;
        if (kind==BuildingKind::House && !yards) return false;
        const int levels=villa?2:1+int(!depot && !pocket && random01(seed+8101u)<(ridge?.71f:rf::mix(.66f,.11f,spread)));
        const auto color=districtPaint(colored(homePaint[seed/17u%homePaint.size()],
            rf::mix(.88f,1.04f,random01(seed+5323u))),district.palette);
        BuildingDesign design{kind,color,levels,
            depot?4.13f:market?3.46f:villa?3.29f:rf::mix(2.83f,3.06f,random01(seed+4831u)),1.f,TowerStyle::Standard,{}};
        design.character=district.character;
        if (!prepareFoundation(plot,design)) return false;
        const auto access=accessFor(plot,road,width*(seed%2u==0u?.18f:-.18f));
        if (!access || (design.residential() && !fitsResidentialApproach(city,a.pavingGrid,*access,plot.front))) return false;
        design.roof=planRoof(kind,width,depth,seed,!ridge);
        if (ridge) {
            // Reserve enough run for the street stair and a level doorstep.
            const float rise=access->line.door.y-access->line.sidewalk.y;
            if (rise>(access->walk.depth-1.42f)*.51f || rise<-.55f) return false;
            design.character=BuildingCharacter::Terrace;
            design.roof.form=villa?(seed%3u?RoofForm::Terrace:RoofForm::Flat):
                std::array{RoofForm::Flat,RoofForm::Shed,RoofForm::Terrace,
                RoofForm::RaisedRidge,RoofForm::Flat}[seed/271u%5u];
        }
        elevations.assign(design,seed,false);
        // Share compact roof and wall meshes across suburban blocks and stream
        // the entrances separately, just as on the established urban frontage.
        const auto buildingLod=a.buildingTile(plot.center);
        neighborhoodModels.place(plot,design,seed,buildingLod,false,true);
        dressFrontage(plot,design,seed,buildingLod);
        recordBuilding(yards?yards->property:lot,{plot,{}},design,*access,seed,street,buildingLod,true);
        if (yards) {
            landscapeYards(plot,*yards,*access,design,seed);
            a.art.mapBuildings.back().suburbanHouse=true;
        }
        ++a.art.refinedFronts;
        return true;
    };
    // Establish the regular lots before fitting narrower cottages into any
    // dry frontage between them. Green reserves can keep the smaller gaps.
    for (const bool pocket:{false,true}) {
        for (unsigned i=0;i<city.streets().size();++i) {
            const auto& road=city.streets()[i];
            sweep(i,"Placing suburban homes",pocket?.62f:.54f,.08f);
            if (!road.outskirts || road.rampDirection || road.kind==StreetKind::Bridge ||
                road.kind==StreetKind::Drag || road.circuit!=CircuitSection::None) continue;
            if (a.deferred && i%32u==0u) a.finishClusters();
            const float first=city.junctions()[road.junctions[0]].radius+(pocket?5.8f:7.8f);
            const float last=road.length-city.junctions()[road.junctions[1]].radius-(pocket?6.2f:8.2f);
            if (last-first<7.f) continue;
            const auto middle=road.at((first+last)*.5f);
            const float spread=smooth((std::hypot(middle.x,middle.z)-2050.f)/2690.f);
            const float spacing=pocket?rf::mix(7.8f,10.2f,spread):rf::mix(13.9f,22.7f,spread);
            const auto slots=std::max(1u,unsigned(std::lround((last-first)/spacing)));
            const float slotWidth=(last-first)/float(slots);
            for (unsigned slot=0;slot<slots;++slot) for (float side:{-1.f,1.f}) {
                const unsigned seed=i*23081u+slot*3359u+(side>0.f?14251u:3191u)+(pocket?47017u:0u);
                const float along=first+(float(slot)+rf::mix(.39f,.61f,random01(seed)))*slotWidth;
                for (const float shift:{0.f,slotWidth*.27f,-slotWidth*.27f}) {
                    const float position=along+shift;
                    if (position<first || position>last) continue;
                    const auto curb=road.at(position,side*(road.halfWidth+road.vergeWidth(position,side)));
                    if (city.insideBeltway(curb) || city.occupiesService(curb,2.2f) ||
                        (pocket && city.landUse(curb)!=LandUse::Meadow)) continue;
                    if (placeOuterLot(road,i,position,side,seed,spread,slotWidth,pocket)) break;
                }
            }
        }
    }

    // Drain the building batches before making parks. The park search can
    // populate many small blocks and should not retain all of their meshes at once.
    a.finishClusters();
    const auto recreation=[&](const Parcel& plot,const Frontage& access,unsigned seed,unsigned street,bool urban) {
        lots.insert(plot);
        paveAccess(access,ParkGravel,false);
        a.art.mapRecreation.push_back({plot.center,plot.front,plot.right,plot.width*.5f,plot.depth*.5f,
            access.line,street});
        if (a.deferred) {
            recreationPark(a,city,plot,seed,urban,false,true);
            a.deferred->add(plot.center,[&a,&city,plot,seed,urban] {
                recreationPark(a,city,plot,seed,urban,true,false);
            });
        } else {
            recreationPark(a,city,plot,seed,urban,true,true);
        }
        if (a.art.mapRecreation.size()%96u==0u) a.finishClusters();
    };
    // Take the largest remaining street-connected plots first, then fit
    // pocket parks into gaps. Keep civic grounds, orchards and race verges.
    constexpr std::array parkSizes{
        std::array{24.f,30.f},std::array{18.f,22.f},std::array{10.8f,13.4f}
    };
    const auto recreationStreet=[](const CityStreet& road) {
        return !road.rampDirection && road.kind!=StreetKind::Bridge && road.kind!=StreetKind::Drag &&
            road.circuit==CircuitSection::None;
    };
    // Each street station tries multiple depths and setbacks. Reuse its
    // tangent frame, keeping the circle-specific radius calculation in at().
    const auto parkRow=[](const CityStreet& road,float distance,float side) {
        const auto axis=road.lateral(distance);
        const auto center=road.at(distance);
        const auto front=axis*(-side);
        const auto right=rf::cross({0,1,0},front);
        const float verge=road.halfWidth+road.vergeWidth(distance,side);
        return [=,&road](float width,float depth,float setback) {
            const float offset=side*(verge+setback+depth*.5f);
            const auto point=road.circleRadius>0.f?road.at(distance,offset):center+axis*offset;
            return Parcel{point,front,right,width,depth};
        };
    };
    // Infill tests millions of candidates along already developed streets.
    // Reject occupied footprints in the horizontal parcel index before sampling
    // terrain. Reject blocked paths before surveying nine points and four corners.
    const auto parkAccess=[&](Parcel& plot,LandUse use,const CityStreet& road,float maxLength,
                              float halfWidth) -> std::optional<Frontage> {
        if (lots.occupied(plot) || city.landUse(plot.center)!=use) return {};
        survey(plot);
        const auto approach=projectAccess(plot,road,0.f,maxLength,halfWidth);
        if (!approach || !clearance(plot)) return {};
        for (const float x:{-1.f,1.f}) for (const float z:{-1.f,1.f}) {
            const auto corner=plot.at(x*plot.width*.5f,z*plot.depth*.5f);
            if (city.landUse(corner)!=use ||
                std::abs(city.elevation(corner.x,corner.z)-plot.center.y)>3.75f) return {};
        }
        return finishAccess(plot,*approach);
    };
    for (unsigned i=0;i<city.streets().size();++i) {
        const auto& road=city.streets()[i];
        sweep(i,"Laying out parks",.70f,.06f);
        if (!recreationStreet(road)) continue;
        const float first=city.junctions()[road.junctions[0]].radius+6.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-6.f;
        if (last-first<11.f) continue;
        const float slotSpacing=road.outskirts?117.f:59.f;
        const auto count=std::max(1u,unsigned(std::ceil((last-first)/slotSpacing)));
        const float width=(last-first)/float(count);
        for (unsigned slot=0;slot<count;++slot) for (const float side:{-1.f,1.f}) {
            const unsigned seed=i*37591u+slot*12739u+(side>0.f?2909u:4703u);
            const float along=first+(float(slot)+rf::mix(.34f,.66f,random01(seed)))*width;
            const auto use=city.landUse(road.at(along,side*(road.halfWidth+8.f)));
            if (use==LandUse::Civic || use==LandUse::Orchard || use==LandUse::Airport) continue;
            const auto parkPlot=[&]() -> std::optional<std::pair<Parcel,Frontage>> {
                for (const auto& size:parkSizes) {
                    if (size[0]>width+1.f) continue;
                    for (const float shift:{0.f,-.20f,.20f}) for (const float setback:{2.2f,9.1f,20.2f}) {
                        const float station=std::clamp(along+shift*width,first,last);
                        auto plot=streetFootprint(road,station,side,size[0],size[1],setback);
                        if (const auto access=parkAccess(plot,use,road,25.f,.96f))
                            return std::pair{plot,*access};
                    }
                }
                return {};
            };
            const auto park=parkPlot();
            if (park) recreation(park->first,park->second,seed,i,use==LandUse::City);
        }
    }
    // Sample the remaining frontage on a short interval. Expand the first
    // unobstructed pocket to the largest green that still owns a clear path.
    constexpr std::array pocketSizes{
        std::array{12.2f,17.1f},std::array{9.5f,12.4f},
        std::array{7.3f,9.1f},std::array{5.7f,7.2f}
    };
    for (unsigned i=0;i<city.streets().size();++i) {
        const auto& road=city.streets()[i];
        sweep(i,"Fitting neighbourhood parks",.76f,.11f);
        if (!recreationStreet(road)) continue;
        const float first=city.junctions()[road.junctions[0]].radius+4.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-4.f;
        for (const float side:{-1.f,1.f}) {
            for (float station=first;station<=last;station+=4.65f) {
                const auto curb=road.at(station,side*(road.halfWidth+road.vergeWidth(station,side)+.25f));
                const auto use=city.landUse(curb);
                if ((use!=LandUse::City && use!=LandUse::Meadow) || city.waterDistance(curb.x,curb.z)<8.f)
                    continue;
                const auto pocket=[&]() -> std::optional<std::pair<Parcel,Frontage>> {
                    const auto candidate=parkRow(road,station,side);
                    for (const float setback:{1.86f,8.7f,15.2f,22.3f}) {
                        for (const auto& size:pocketSizes) {
                            auto plot=candidate(size[0],size[1],setback);
                            if (const auto access=parkAccess(plot,use,road,24.f,.72f))
                                return std::pair{plot,*access};
                        }
                    }
                    return {};
                }();
                if (!pocket) continue;
                const unsigned seed=i*33791u+unsigned(station*97.f)+(side>0.f?6307u:1987u);
                recreation(pocket->first,pocket->second,seed,i,use==LandUse::City);
            }
        }
    }
    // Close street-front gaps left between the larger parks. Include meadow
    // frontages along farm roads, while leaving designated orchards intact.
    std::vector<std::vector<std::pair<float,float>>> fronts(city.streets().size()*2u);
    const auto occupyFront=[&](unsigned street,V3 face,V3 right,float width) {
        const auto& road=city.streets()[street];
        const auto l=road.project(face-right*width*.5f).along;
        const auto r=road.project(face+right*width*.5f).along;
        const bool rightSide=road.project(face).offset>=0.f;
        fronts[street*2u+unsigned(rightSide)].emplace_back(std::min(l,r)-1.f,std::max(l,r)+1.f);
    };
    for (const auto& building:a.art.mapBuildings)
        if (building.sourceStreet)
            occupyFront(*building.sourceStreet,building.center+building.front*building.halfDepth,
                building.right,building.halfWidth*2.f);
    for (const auto& park:a.art.mapRecreation)
        occupyFront(park.sourceStreet,park.center+park.front*park.halfDepth,park.right,park.halfWidth*2.f);
    for (unsigned i=0;i<city.streets().size();++i) {
        const auto& road=city.streets()[i];
        sweep(i,"Finishing street frontages",.87f,.12f);
        if (!recreationStreet(road)) continue;
        const float first=city.junctions()[road.junctions[0]].radius+5.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-5.f;
        for (const float side:{-1.f,1.f}) {
            const auto& developed=fronts[i*2u+unsigned(side>0.f)];
            for (float station=first;station<last;station+=4.f) {
                if (std::ranges::any_of(developed,[&](const auto& piece) {
                    return station>=piece.first && station<=piece.second;
                })) continue;
                const auto curb=road.at(station,side*(road.halfWidth+road.vergeWidth(station,side)+.25f));
                const auto use=city.landUse(curb);
                if ((use!=LandUse::City && use!=LandUse::Meadow) || city.waterDistance(curb.x,curb.z)<8.f)
                    continue;
                const auto pocket=[&]() -> std::optional<std::pair<Parcel,Frontage>> {
                    for (const float shift:{0.f,-2.1f,2.1f}) {
                        const auto candidate=parkRow(road,std::clamp(station+shift,first,last),side);
                        for (const float setback:{2.2f,9.1f,14.4f,22.3f}) {
                            auto plot=candidate(5.7f,7.2f,setback);
                            if (const auto access=parkAccess(plot,use,road,24.f,.72f))
                                return std::pair{plot,*access};
                        }
                    }
                    return {};
                }();
                if (!pocket) continue;
                const auto& park=pocket->first;
                occupyFront(i,park.at(0.f,park.depth*.5f),park.right,park.width);
                const unsigned seed=i*19543u+unsigned(station*83.f)+(side>0.f?173u:981u);
                recreation(park,pocket->second,seed,i,use==LandUse::City);
            }
        }
    }

    if (progress) progress("Adding rooftop signs and trees",.99f);
    std::vector<V3> screens;
    const auto separated=[&](V3 point,float spacing) {
        return std::none_of(screens.begin(),screens.end(),[&](V3 other) {
            return rf::flatDistance(point,other)<spacing;
        });
    };
    const auto erect=[&](const Rooftop& site,unsigned campaign) {
        place(site.plot,SceneryLayer::Advertising,[&] {
            rooftopAdvertisement(a,site.plot.width,site.plot.depth,site.height,campaign);
        });
        screens.push_back(site.plot.center);
    };
    // Give each main corridor a readable board near its own approach.
    struct Corridor { unsigned from,to,campaign; float station; };
    constexpr std::array districts{
        Corridor{12,277,0,.48f},Corridor{83,279,2,.55f},Corridor{89,280,11,.48f},
        Corridor{282,285,1,.55f},Corridor{4,5,4,.45f},Corridor{58,102,5,.54f},
        Corridor{48,49,6,.48f},Corridor{241,242,7,.53f},Corridor{257,258,9,.46f},
        Corridor{13,14,3,.49f},Corridor{164,156,1,.53f},Corridor{182,183,8,.55f}
    };
    for (const auto& site:districts) {
        const auto& street=city.streetBetween(site.from,site.to);
        const auto aim=street.at(street.length*site.station);
        const Rooftop* best=nullptr;
        float score=93.f;
        for (const auto& roof:advertisingRoofs) {
            const auto face=roof.plot.at(0.f,roof.plot.depth*.50f);
            const float distance=rf::flatDistance(aim,face);
            const float rank=distance+1.65f*std::max(0.f,roof.height-8.f);
            if (rank>=score || rf::dot(roof.plot.front,aim-face)<distance*.41f ||
                !separated(roof.plot.center,44.f)) continue;
            best=&roof;
            score=rank;
        }
        if (best) erect(*best,site.campaign);
    }
    for (const auto& site:advertisingRoofs) {
        if (screens.size()>=32u) break;
        if (site.seed%11u!=0u || !separated(site.plot.center,81.f)) continue;
        erect(site,(site.seed/11u)%adAtlas.size());
    }

    for (unsigned k=0;k<city.junctions().size();++k) {
        const auto& node=city.junctions()[k];
        if (k%3u==1u || city.landUse(node.position)!=LandUse::City) continue;
        const bool planned=std::ranges::all_of(node.streets,[&](unsigned street) {
            return city.streets()[street].plannedNeighborhood;
        });
        if (planned && k%5u!=0u) continue;
        for (int corner=0;corner<5;++corner) {
            const auto seed=k*89171u+unsigned(corner)*1237u;
            const float theta=rf::pi*.4f*float(corner)+6.28f*random01(k*2371u);
            const float offset=node.radius+3.6f+2.9f*random01(seed+3u);
            auto p=node.position+V3{std::cos(theta)*offset,0,std::sin(theta)*offset};
            if (city.roadClearance(p)<2.4f || city.waterDistance(p.x,p.z)<5.f) continue;
            const Parcel patch{p,{0,0,1},{1,0,0},5.0f,4.6f};
            if (lots.occupied(patch) || northstar::reserved(p,4.f)) continue;
            p.y=city.elevation(p.x,p.z)-.13f;
            tree(a,p,4.7f+random01(seed+11u)*3.5f,random01(seed+23u));
            a.flush(SceneryLayer::Clutter);
            break;
        }
    }
    return lots;
}

} // namespace relay::scenery
