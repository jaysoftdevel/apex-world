#include "furniture.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace relay::scenery {
namespace {

constexpr V3 up{0,1,0},right{1,0,0},front{0,0,1};
constexpr Color graphite{.26f,.32f,.34f,1},ivory{.95f,.89f,.75f,1},oak{.83f,.65f,.43f,1};

// Author each variation once in local space. The coarse bin, rigid body and
// fine parts share the same roadside ID when a driver knocks it over.
struct Furnishing {
    std::vector<StaticBatch> parts;

    void place(Art& a,V3 foot,float yaw,unsigned owner=~0u) const {
        const auto pose=objectBasis(foot,yaw);
        const float cosine=std::abs(std::cos(yaw)),sine=std::abs(std::sin(yaw));
        for (auto batch:parts) {
            batch.model=pose;
            batch.center=rf::transformPoint(pose,batch.center);
            const auto e=batch.halfExtent;
            batch.halfExtent={e.x*cosine+e.z*sine,e.y,e.x*sine+e.z*cosine};
            batch.roadsideSign=owner;
            batch.detailRange=batch.layer==SceneryLayer::CloseDetail?50.f:155.f;
            a.art.batches.push_back(std::move(batch));
        }
    }
};

template<class Build>
Furnishing model(Art& a,Build build) {
    const auto first=a.art.batches.size();
    build();
    a.flushRoadside(~0u,SceneryLayer::CloseDetail);
    Furnishing result;
    result.parts.assign(a.art.batches.begin()+first,a.art.batches.end());
    a.art.batches.resize(first);
    return result;
}

void hydrant(Art& a,bool yellow) {
    const Color enamel=yellow?Color{.99f,.55f,.041f,1}:Color{.94f,.054f,.027f,1};
    const Color cap=yellow?graphite:Color{.85f,.81f,.71f,1};
    constexpr Quat across{0,0,.70710678f,.70710678f};
    constexpr Quat horizontal{.70710678f,0,0,.70710678f};
    a.cyl(CastIron,up*.031f,{.334f,.105f,.334f},graphite);
    a.cyl(Steel,up*.372f,{.235f,.589f,.235f},enamel);
    for (float y:{.131f,.606f}) a.cyl(Steel,up*y,{.287f,.052f,.287f},enamel);
    a.bucket[Steel].add(a.crown,rf::compose(up*.643f,{},{.252f,.207f,.252f}),enamel);
    a.cyl(CastIron,up*.75f,{.080f,.075f,.080f},cap);
    for (int port=-1;port<=1;++port) {
        const V3 axis=port?right*float(port):front;
        const auto rotation=port?across:horizontal;
        const V3 center=up*(port?.45f:.374f);
        const float size=port?.128f:.179f;
        const auto outlet=[&](float offset,float diameter,float depth,Color paint) {
            a.bucket[Steel].add(a.cylinder,rf::compose(center+axis*offset,rotation,{diameter,depth,diameter}),paint);
        };
        outlet(.132f,size,.143f,enamel);
        outlet(.195f,size+.024f,.043f,cap);
        outlet(.221f,.056f,.048f,graphite);
    }
    a.flushRoadside(~0u);
    a.cyl(White,up*.557f,{.24f,.024f,.24f},ivory);
    for (unsigned i=0;i<6;++i) {
        const auto p=rf::rotate({0,.094f,.137f},float(i)*rf::pi/3.f);
        a.cyl(Steel,p,{.032f,.024f,.032f},cap);
    }
    for (float side:{-1.f,1.f}) {
        const std::array<V3,5> tether{{{side*.185f,.39f,0},{side*.193f,.29f,.04f},
            {side*.157f,.23f,.128f},{side*.091f,.246f,.185f},{side*.061f,.324f,.20f}}};
        a.pipe(CastIron,tether,.006f,graphite);
    }
}

void sortingBin(Art& a,bool timber) {
    a.cube(Charcoal,{0,.056f,0},{1.05f,.152f,.421f},graphite);
    a.rounded(PressedSteel,{0,.479f,0},{1.144f,.757f,.485f},timber?graphite:ivory);
    a.rounded(Charcoal,{0,.87f,0},{1.151f,.164f,.496f});
    a.rounded(Steel,{0,1.005f,0},{1.191f,.102f,.533f},graphite);
    for (float side:{-1.f,1.f}) {
        const float x=side*.276f;
        const Color paint=side<0.f?Color{.045f,.45f,.79f,1}:Color{.048f,.55f,.29f,1};
        a.cube(Steel,{x,.774f,.246f},{.525f,.145f,.018f},paint);
        a.cube(Charcoal,{x,.893f,.248f},{.384f,.112f,.014f},{.08f,.09f,.10f,1});
        a.cube(Steel,{x,.927f,.259f},{.384f,.031f,.036f},paint);
    }
    a.flushRoadside(~0u);
    for (float side:{-1.f,1.f}) {
        const float x=side*.276f;
        a.cube(PressedSteel,{x,.431f,.246f},{.521f,.53f,.021f},graphite);
        if (timber) for (int slat=-3;slat<=3;++slat)
            a.cube(Timber,{x+.071f*float(slat),.431f,.263f},{.058f,.502f,.023f},oak);
        else for (unsigned row=0;row<5;++row)
            a.cube(Charcoal,{x,.233f+float(row)*.051f,.259f},{.346f,.016f,.009f},graphite);
        a.cube(AnodizedTrim,{x,.622f,.281f},{.12f,.023f,.019f},ivory);
        lettering(a,SignWhite,side<0.f?"PAPER":"CANS",V3{x,.769f,.259f},right,up,.0124f);
    }
}

// A fixed-height street kitchen sits behind two tables with an open centre aisle.
struct Menu { std::string_view name,first,second; Color paint; };
constexpr std::array menus{
    Menu{"QUAY COFFEE","ESPRESSO","FLAT WHITE",{.042f,.393f,.36f,1}},
    Menu{"CITRUS BAR","MANGO","SQUEEZED LIME",{.96f,.37f,.071f,1}},
    Menu{"LOOP TACOS","BAJA FISH","CHIPOTLE",{.74f,.088f,.061f,1}}
};

void parasol(Art& a,V3 table,Color paint) {
    a.cyl(Steel,table+up*1.31f,{.057f,2.62f,.057f},graphite);
    constexpr unsigned ribs=10;
    const auto point=[&](unsigned i,float height,float radius) {
        return table+rf::rotate({0,height,radius},2.f*rf::pi*float(i)/float(ribs));
    };
    for (unsigned i=0;i<ribs;++i) {
        const Color canvas=i%2u?paint:ivory;
        const auto hub=table+up*2.67f;
        const V3 l=point(i,2.25f,1.03f),r=point(i+1u,2.25f,1.03f);
        auto& fabric=a.bucket[Steel];
        fabric.triangle(l,r,hub,canvas,up);
        fabric.triangle(l-up*.012f,hub-up*.012f,r-up*.012f,colored(canvas,.70f),up*(-1.f));
        fabric.quad(l,r,r-up*.092f,l-up*.092f,canvas,l-table-up*2.25f);
        a.beam(Charcoal,hub-up*.035f,l-up*.023f,.022f,.017f,graphite);
    }
    a.cyl(Steel,table+up*2.67f,{.111f,.076f,.111f},graphite);
}

void kitchen(Art& a,const Menu& menu) {
    constexpr float counter=-.483f;
    a.cube(PressedSteel,{0,1.28f,-2.14f},{3.62f,2.56f,.154f},graphite);
    a.cube(Timber,{0,.496f,counter},{3.64f,.992f,.565f},oak);
    a.cube(Steel,{0,1.028f,counter},{3.79f,.076f,.748f},ivory);
    a.cube(Charcoal,{0,.054f,counter},{3.67f,.108f,.586f});
    a.cube(PressedSteel,{0,2.669f,-1.074f},{3.97f,.147f,2.415f},graphite);
    a.cube(Steel,{0,2.42f,-.21f},{3.764f,.446f,.123f},menu.paint);
    lettering(a,BacklitSign,menu.name,{0,2.42f,-.139f},right,up,.039f,ivory);
    for (float side:{-1.f,1.f}) {
        a.cube(PaintedCladding,{side*1.756f,1.293f,-1.805f},{.116f,2.586f,.602f},menu.paint);
        a.cube(Charcoal,{side*1.753f,1.808f,counter},{.093f,1.566f,.095f});
        const V3 table{side*2.65f,0,.86f};
        parasol(a,table,menu.paint);
        a.cyl(Charcoal,table+up*.37f,{.112f,.74f,.112f});
        a.cyl(Charcoal,table+up*.04f,{.40f,.08f,.40f});
        a.cyl(Timber,table+up*.763f,{.925f,.055f,.925f},oak);
        for (float seat:{-.771f,.771f}) {
            const auto base=table+right*seat;
            a.cyl(Steel,base+up*.219f,{.08f,.438f,.08f},graphite);
            a.cyl(Steel,base+up*.031f,{.312f,.062f,.312f},graphite);
            a.cyl(Timber,base+up*.462f,{.377f,.071f,.377f},oak);
        }
    }
    a.flushRoadside(~0u);
    a.cube(WarmDiffuser,{0,2.558f,-.588f},{3.21f,.052f,.089f},ivory);
    a.cube(Timber,{0,1.28f,-1.92f},{3.286f,.07f,.31f},oak);
    a.cube(Charcoal,{0,1.919f,-2.036f},{1.782f,.944f,.081f});
    lettering(a,SignWhite,menu.first,{0,2.056f,-1.982f},right,up,.020f);
    lettering(a,SignWhite,menu.second,{0,1.781f,-1.982f},right,up,.020f);
    for (int i=-11;i<=11;++i)
        a.cube(Timber,{float(i)*.152f,.549f,-.183f},{.126f,.837f,.042f},
            colored(oak,.76f+.17f*random01(unsigned(i+11)*97u)));
    for (int i=0;i<4;++i) {
        const float x=.73f+.167f*float(i);
        const auto cup=V3{x,1.066f,counter};
        a.cyl(White,cup+up*.081f,{.108f,.162f,.108f},ivory);
        a.cyl(Steel,cup+up*.164f,{.119f,.023f,.119f},menu.paint);
        for (float side:{-1.f,1.f}) {
            const auto flask=V3{side*(1.042f+float(i)*.16f),1.316f,-1.91f};
            a.cyl(Steel,flask+up*.147f,{.125f,.294f,.125f},i%2u?ivory:menu.paint);
            a.cyl(Charcoal,flask+up*.316f,{.084f,.044f,.084f});
        }
    }
    a.cube(Charcoal,{-1.18f,1.172f,counter},{.316f,.212f,.209f});
    a.cube(InteriorCool,{-1.18f,1.193f,counter+.108f},{.265f,.141f,.017f});
}

constexpr float setback=2.57f,halfWidth=3.9f;
bool plaza(Art& a,const CityLayout& city,V3 center,V3 outward,float verge,Furnishing& kit,const Menu& menu) {
    const auto across=rf::cross(up,outward);
    const auto at=[&](float x,float z) { return center+across*x+outward*z; };
    if (city.landUse(center)!=LandUse::City || city.waterDistance(center.x,center.z)<9.f ||
        std::ranges::any_of(a.art.foodCourts,[&](const auto& other) {
            return rf::flatDistance(other.center,center)<123.f;
        })) return false;

    // Three overlapping discs enclose the entire apron, including its corners.
    // Keep an open approach all the way across the existing public sidewalk.
    for (float x:{0.f,-2.6f,2.6f}) {
        auto check=at(x,0);
        check.y=a.pavingGrid.elevation(city,check);
        if (!streetFixtureFits(a,city,check,2.98f) || !a.fixtureFits(check,2.98f,3.15f)) return false;
    }
    // Test the whole route to the kerb, including wide waterfront promenades.
    // Reserve it only after the plot and terrain checks have succeeded.
    std::vector<V3> approach;
    const float end=std::max(.94f,verge-1.08f);
    for (float z=.94f;;z=std::min(end,z+.90f)) {
        auto p=at(0,setback+z);
        p.y=a.pavingGrid.elevation(city,p);
        if ((approach.empty() && !streetFixtureFits(a,city,p,1.08f)) ||
            city.occupiesService(p,1.93f) || !a.clearOfStreetWalks(p,1.08f) ||
            !a.fixtureFits(p,1.08f,2.1f)) return false;
        approach.push_back(p);
        if (z>=end) break;
    }
    float low=1.e6f,high=-1.e6f;
    for (int i=-4;i<=4;++i) for (int j=-3;j<=3;++j) {
        const auto p=at(float(i)*halfWidth/4.f,float(j)*setback/3.f);
        if (city.sidewalkClearance(p)<-.12f || city.roadClearance(p)<2.06f) return false;
        const float h=a.pavingGrid.elevation(city,p);
        low=std::min(low,h);
        high=std::max(high,h);
        if (high-low>.174f) return false;
    }
    center.y=high+.038f;
    const float yaw=std::atan2(outward.x,outward.z);
    const float depth=high-low+.14f;
    a.cube(PlazaTerrazzo,center-up*(depth*.5f)-outward*.27f,{halfWidth*2.f,depth,4.59f},ivory,yaw);
    // A flared edge follows the pavers, even when the terrain is not quite level.
    const auto curb=[&](float x) {
        auto p=at(x,setback+.07f);
        p.y=a.pavingGrid.elevation(city,p)+.011f;
        return p;
    };
    for (int i=-4;i<4;++i) {
        const float l=halfWidth*float(i)*.25f,r=halfWidth*float(i+1)*.25f;
        a.bucket[PlazaTerrazzo].quad(at(l,2.025f),curb(l),curb(r),at(r,2.025f),ivory,up);
    }
    for (float side:{-1.f,1.f}) {
        const auto back=at(side*halfWidth,2.025f),edge=curb(side*halfWidth);
        a.bucket[PlazaTerrazzo].triangle(back,edge,back-up*depth,ivory,across*side);
    }
    a.flush(SceneryLayer::PublicSpace);
    if (kit.parts.empty()) kit=model(a,[&]{kitchen(a,menu);});
    kit.place(a,center,yaw);
    a.art.foodCourts.push_back({center,outward});
    for (float x:{0.f,-2.6f,2.6f}) a.reserveFixture(at(x,0)-up*depth,2.98f,3.15f);
    for (const auto& p:approach) a.reserveFixture(p,1.08f,2.1f);
    a.obstacle(at(0,-1.24f)+up*1.345f,{3.68f,2.69f,2.01f},yaw);
    a.art.rainCover.addRoof(at(0,-1.074f)+up*2.744f,outward*1.208f,across*1.985f);
    for (float side:{-1.f,1.f}) {
        const auto table=at(2.65f*side,.86f);
        a.obstacle(table+up*.385f,{1.99f,.77f,.95f},yaw);
        // An inscribed square beneath the centre of each canopy.
        a.art.rainCover.addRoof(table+up*2.40f,outward*.68f,across*.68f);
    }
    a.art.lights.push_back(stripLight(at(0,-.588f)+up*2.493f,outward*.20f-up,across*1.55f,.054f,
        565.f,7.7f,.51f,1.23f,gfx::lightColorTemperature(3300.f)));
    return true;
}

bool publicStreet(const CityStreet& road) {
    return (road.kind==StreetKind::Avenue || road.kind==StreetKind::Local) &&
        !road.rampDirection && !road.dividedParkway() && !road.airportAccess &&
        road.access==CityStreet::AirportAccess::Public && !road.plannedNeighborhood;
}

void foodCourts(Art& a,const CityLayout& city) {
    std::array<Furnishing,menus.size()> kitchens;
    const auto& roads=city.streets();
    std::vector<unsigned> candidates;
    for (unsigned i=0;i<roads.size();++i) {
        const auto& road=roads[i];
        if (publicStreet(road) && road.sidewalk>=2.4f &&
            city.urbanDensity(road.at(road.length*.5f))>.30f) candidates.push_back(i);
    }
    // Prefer streets with tall buildings, then look for gaps outside the core.
    std::vector<unsigned> priority(roads.size());
    for (const auto& b:a.art.mapBuildings) if (b.sourceStreet && *b.sourceStreet<roads.size())
        priority[*b.sourceStreet]+=unsigned(b.tower)*32u+unsigned(b.commercial)*2u;
    std::stable_sort(candidates.begin(),candidates.end(),[&](unsigned i,unsigned j) {
        return priority[i]>priority[j];
    });
    for (const auto index:candidates) {
        const auto& road=roads[index];
        const float first=city.junctions()[road.junctions[0]].radius+14.f;
        const float end=road.length-city.junctions()[road.junctions[1]].radius-14.f;
        bool placed=false;
        for (float s=first+random01(index*643u)*6.f;s<end && !placed;s+=6.f) {
            if (road.circuitWeight(s)>.01f) continue;
            for (float side:{-1.f,1.f}) {
                const auto center=road.at(s,side*(road.halfWidth+road.vergeWidth(s,side)+setback));
                const auto style=(index*13u+unsigned(s))%menus.size();
                if (plaza(a,city,center,road.lateral(s)*(-side),road.vergeWidth(s,side),kitchens[style],menus[style])) {
                    placed=true;
                    break;
                }
            }
        }
        if (a.art.foodCourts.size()>=48) break;
    }
}

} // namespace

void marketFurniture(Art& a,const CityLayout& city) {
    a.flush();
    foodCourts(a,city);
    std::array<Furnishing,2> sorting,water;
    const auto& roads=city.streets();
    for (unsigned index=0;index<roads.size();++index) {
        const auto& road=roads[index];
        if (!publicStreet(road) || road.sidewalk<2.57f) continue;
        const bool avenue=road.kind==StreetKind::Avenue;
        const float first=city.junctions()[road.junctions[0]].radius+7.f;
        const float end=road.length-city.junctions()[road.junctions[1]].radius-7.f;
        const auto seed=index*5113u+3473u;
        // Hydrants alternate sides of each block. Sorting pairs face the pedestrian corridor.
        for (unsigned slot=0;first+float(slot)*64.f<end;++slot) {
            const unsigned key=seed+slot*1777u;
            for (bool bins:{false,true}) {
                if (bins && !avenue && key%3u!=0u) continue;
                const float anchor=first+float(slot)*64.f+(bins?23.f:1.f)+random01(key)*8.f;
                const float radius=bins?.69f:.29f,height=bins?1.08f:.81f;
                const float inset=bins?.41f:.35f;
                for (unsigned attempt=0;attempt<6;++attempt) {
                    const float side=(key+attempt+unsigned(bins))%2u?1.f:-1.f;
                    const float s=anchor+float(attempt/2u)*3.25f;
                    if (s>=end || road.circuitWeight(s)>.01f) break;
                    auto p=road.at(s,side*(road.halfWidth+road.vergeWidth(s,side)-inset));
                    if (city.landUse(p)!=LandUse::City || city.nearestRoad(p).street!=index ||
                        city.sidewalkClearance(p)>-.31f || city.roadClearance(p)<1.9f ||
                        !streetFixtureFits(a,city,p,radius)) continue;
                    p.y=a.pavingGrid.elevation(city,p);
                    const auto inward=road.lateral(s)*(-side);
                    const auto along=rf::cross(up,inward);
                    const float yaw=std::atan2(inward.x,inward.z);
                    if (std::abs(a.pavingGrid.elevation(city,p-along*radius)-p.y)>.019f ||
                        std::abs(a.pavingGrid.elevation(city,p+along*radius)-p.y)>.019f) continue;
                    a.reserveFixture(p,radius,height);
                    const bool warm=districtAt(city,p)==District::Foundry;
                    if (bins) {
                        auto& kit=sorting[warm];
                        if (kit.parts.empty()) kit=model(a,[&]{sortingBin(a,warm);});
                        const unsigned owner=a.roadsideProp(p+up*.53f,{1.19f,1.06f,.54f},yaw,RoadsideKind::TrashBin);
                        kit.place(a,p,yaw,owner);
                        ++a.art.recyclingStations;
                        ++a.art.wasteBins;
                    } else {
                        auto& kit=water[warm];
                        if (kit.parts.empty()) kit=model(a,[&]{hydrant(a,warm);});
                        kit.place(a,p,yaw);
                        a.obstacle(p+up*.395f,{.489f,.79f,.489f},yaw);
                        ++a.art.hydrants;
                    }
                    ++a.art.streetFixtures;
                    break;
                }
            }
        }
    }
}

} // namespace relay::scenery
