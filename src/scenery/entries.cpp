#include "entries.hpp"
#include "city_queue.hpp"
#include "mesh_lettering.hpp"
#include "signs.hpp"

#include <charconv>

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr Color warm{1.f,.82f,.62f,1};
constexpr unsigned columns=32,rows=32,tileWidth=32,tileHeight=16;
constexpr unsigned atlasWidth=columns*tileWidth,atlasHeight=rows*tileHeight;

void addressAtlas(Art& art) {
    std::vector<unsigned char> image(std::size_t(atlasWidth)*atlasHeight*4u,255u);
    for (unsigned y=0;y<atlasHeight;++y) for (unsigned x=0;x<atlasWidth;++x) {
        const auto offset=(std::size_t(y)*atlasWidth+x)*4u;
        const bool border=x%tileWidth==1u || x%tileWidth==tileWidth-2u ||
            y%tileHeight==1u || y%tileHeight==tileHeight-2u;
        image[offset]=border?104:25;
        image[offset+1u]=border?149:58;
        image[offset+2u]=border?173:92;
    }
    for (unsigned address=1;address<columns*rows;++address) {
        std::array<char,5> digits{};
        const auto number=std::to_chars(digits.data(),digits.data()+digits.size(),address);
        const std::string_view text{digits.data(),std::size_t(number.ptr-digits.data())};
        const unsigned x0=(address%columns)*tileWidth,y0=(address/columns)*tileHeight;
        const float scale=std::min(1.43f,27.f/relay::art::signWidth(text));
        relay::art::signSpans(text,[&](float a,float b,float c,float d,float low,float high) {
            const float top=8.f-high*scale,bottom=8.f-low*scale;
            for (int row=std::max(2,int(std::floor(top)));row<std::min(14,int(std::ceil(bottom)));++row) {
                const float y1=std::max(float(row),top),y2=std::min(float(row+1),bottom);
                const float step=((y1+y2)*.5f-top)/(bottom-top);
                const float left=16.f+rf::mix(c,a,step)*scale,right=16.f+rf::mix(d,b,step)*scale;
                for (int x=std::max(2,int(std::floor(left)));x<std::min(30,int(std::ceil(right)));++x) {
                    const float horizontal=std::min(float(x+1),right)-std::max(float(x),left);
                    const auto pixel=(std::size_t(y0+unsigned(row))*atlasWidth+x0+unsigned(x))*4u;
                    const float alpha=rf::clamp(horizontal*(y2-y1));
                    for (unsigned channel=0;channel<3u;++channel)
                        image[pixel+channel]=static_cast<unsigned char>(rf::mix(float(image[pixel+channel]),245.f,alpha));
                }
            }
        });
    }
    const auto texture=art.uploadToRenderer([&](auto& renderer) {
        return renderer.createTexture(atlasWidth,atlasHeight,image,true);
    });
    art.art.preparedTextures.push_back(texture);
    art.material(EntryPlaque,{1,1,1,1},.56f,false);
    auto& material=art.finish[EntryPlaque];
    material.albedoTexture=material.emissiveTexture=texture;
    material.emissive={.11f,.11f,.11f,1.f};
}

void entryLight(Art& art,V3 position,V3 face,float lumens,float range,float kelvin) {
    auto light=gfx::spotLightLumens(position,rf::normalized(face*.24f-up),lumens,range,.48f,.94f,
        gfx::lightColorTemperature(kelvin));
    light.sourceRadiusMetres=.12f;
    light.stableDirectLighting=true;
    art.art.entryLights.push_back(unsigned(art.art.lights.size()));
    art.art.lights.push_back(light);
}

void doorFixture(Art& art,V3 door,V3 face,unsigned address) {
    const auto right=rf::cross(up,face);
    const float yaw=std::atan2(face.x,face.z);
    const auto lamp=door+up*2.18f+face*.14f+right*.83f;
    art.cube(AnodizedTrim,lamp,{.19f,.16f,.19f},{.42f,.44f,.45f,1},yaw);
    const auto bulb=lamp-up*.085f;
    art.bucket[WarmDiffuser].quad(bulb-right*.077f-face*.074f,bulb+right*.077f-face*.074f,
        bulb+right*.077f+face*.088f,bulb-right*.077f+face*.088f,warm,up*-1.f);
    const auto plate=door+up*1.52f+right*.88f+face*.07f;
    const float u=float((address%columns)*tileWidth),v=float((address/columns)*tileHeight);
    const auto vertex=[&](float x,float y,float s,float t) {
        return gfx::Vertex{plate+right*x+up*y,face,{},
            (u+rf::mix(.5f,float(tileWidth)-.5f,s))/atlasWidth,(v+rf::mix(.5f,float(tileHeight)-.5f,t))/atlasHeight};
    };
    art.bucket[EntryPlaque].smoothQuad(vertex(-.19f,-.095f,0,1),vertex(.19f,-.095f,1,1),
        vertex(.19f,.095f,1,0),vertex(-.19f,.095f,0,0));
    art.flush(SceneryLayer::ArchitectureDetail);
}
}

void parkingEntry(Art& art,V3 foot,V3 normal,std::string_view label) {
    normal=rf::normalized(V3{normal.x,0.f,normal.z});
    const auto panel=foot+up*2.23f;
    const auto side=rf::cross(up,normal)*.78f;
    if (!art.fixtureFits(foot,.19f,2.52f) || !art.spanFits(panel-side,panel+side,.54f)) return;
    art.reserveFixture(foot,.19f,2.52f);
    art.reserveSpan(panel-side,panel+side,.54f);
    const float yaw=std::atan2(normal.x,normal.z);
    const auto sign=roadPanel(art,foot+up*2.17f,normal,1.58f,.78f,RouteBlue,SignWhite);
    signText(art,sign,"P",-.52f,.025f,.46f);
    signText(art,sign,label,.22f,-.027f,.137f);
    art.cyl(Galvanized,foot+up*1.21f-normal*.12f,{.087f,2.42f,.087f});
    // Post sleeve, double reflector and two rear clamps within the
    // existing sign reservation, shared by public and private car parks.
    const auto pole=foot-normal*.12f;
    art.cube(AnodizedTrim,pole+up*.335f,{.137f,.67f,.128f},{},yaw);
    for (float h:{.41f,.56f})
        art.cube(SignWhite,pole+up*h,{.14f,.065f,.132f},{},yaw);
    for (float h:{1.95f,2.39f})
        art.cube(AnodizedTrim,pole+up*h,{1.28f,.054f,.097f},{},yaw);
    const auto emitter=foot+up*2.62f+normal*.23f;
    art.cube(AnodizedTrim,emitter+up*.039f,{.83f,.104f,.26f},{},yaw);
    art.cube(NeutralDiffuser,emitter-up*.019f,{.69f,.026f,.16f},{},yaw);
    entryLight(art,emitter-up*.075f,normal,470.f,9.f,4140.f);
    ++art.art.parkingEntrySigns;
    art.flush(SceneryLayer::Infrastructure);
}

void buildingEntries(Art& art,const CityLayout& city) {
    addressAtlas(art);
    for (const auto& building:art.art.mapBuildings) {
        if (!building.streetAccess || !building.sourceStreet || building.landmark) continue;
        const auto& road=city.streets()[*building.sourceStreet];
        const V3 door=building.streetAccess->door;
        const V3 normal=rf::normalized(V3{building.front.x,0.f,building.front.z});
        const auto location=road.project(door);
        const unsigned block=unsigned(std::max(0.f,location.along)/5.5f);
        const unsigned address=(block%499u)*2u+(location.offset<0.f?1u:2u);
        // Keep homes separate from parking, viaduct and central business
        // district lamps. IDs follow the insertion order of entryLights.
        const auto zone=city.landUse(building.center);
        if (building.suburbanHouse || ((zone==LandUse::Meadow || zone==LandUse::Orchard) &&
            !building.commercial && !building.industrial && building.roofHeight<17.f))
            art.art.houseLights.push_back(unsigned(art.art.lights.size()));
        entryLight(art,door+rf::cross(up,normal)*.83f+up*2.09f+normal*.27f,normal,155.f,6.1f,2920.f);
        ++art.art.buildingEntryLights;
        if (art.deferred) {
            art.deferred->add(door,[&art,door,normal,address] { doorFixture(art,door,normal,address); });
        } else doorFixture(art,door,normal,address);
    }
    const auto& home=city.facility(Facility::Safehouse);
    const V3 door=home.at(GarageSite::cottageX,GarageSite::cottageZ+GarageSite::cottageHalfDepth+.04f);
    doorFixture(art,door,home.outward,17u);
    art.art.houseLights.push_back(unsigned(art.art.lights.size()));
    entryLight(art,door+up*2.07f+home.outward*.24f,home.outward,180.f,7.f,2820.f);
    ++art.art.buildingEntryLights;
}
}
