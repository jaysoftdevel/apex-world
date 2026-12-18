#pragma once

#include "art.hpp"

namespace relay::scenery {

inline constexpr unsigned signAtlasColumns=2,signAtlasPad=8;
struct SignAtlas {
    Finish firstFinish;
    const char* name;
    unsigned width, height, rows, pages;
    constexpr unsigned cellsPerPage() const { return signAtlasColumns*rows; }
    constexpr unsigned size() const { return cellsPerPage()*pages; }
};
inline constexpr SignAtlas shopAtlas{ShopLed,"shops",496,88,4,6};
inline constexpr SignAtlas adAtlas{AdLed,"ads",496,248,2,3};
inline constexpr SignAtlas printAtlas{PrintedAd,adAtlas.name,adAtlas.width,adAtlas.height,adAtlas.rows,adAtlas.pages};
inline constexpr SignAtlas billboardAtlas{BillboardLed,adAtlas.name,adAtlas.width,adAtlas.height,adAtlas.rows,adAtlas.pages};
void signMaterials(Art& a,const std::filesystem::path& directory);
void atlasSignFace(Art& a,const SignAtlas& atlas,unsigned cell,CitySignType type,V3 center,V3 normal,
                   float width,float height);
void ledCabinet(Art& a,const SignAtlas& atlas,unsigned cell,CitySignType type,V3 center,V3 normal,
                float width,float height,float depth,bool bothSides=false);
void plazaDisplay(Art& a,V3 center,V3 normal,float width,unsigned campaign,bool station);
void rooftopAdvertisement(Art& a,float width,float depth,float roof,unsigned campaign);

} // namespace relay::scenery
