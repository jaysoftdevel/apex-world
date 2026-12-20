#pragma once

#include "airport.hpp"
#include "art.hpp"

namespace relay::scenery {

void buildAirport(Art&,const CityLayout&);
void airportTerminals(Art&);
void airportAircraft(Art&);
void airportParking(Art&);
void airportBusinesses(Art&);
void airportLandmarks(Art&);
void airportRunways(Art&);
void airportWayfinding(Art&,const CityLayout&);

namespace airfield {

inline constexpr V3 up{0,1,0},east{1,0,0},north{0,0,1};
inline constexpr Color concrete{.79f,.81f,.81f,1}, steel{.48f,.64f,.69f,1},
    dark{.32f,.42f,.47f,1}, blue{.27f,.55f,.81f,1}, warm{1.f,.82f,.62f,1},
    white{.91f,.93f,.90f,1}, yellow{.99f,.69f,.19f,1};
inline constexpr float pavementLift=airport::pavementLift;

inline V3 point(float x,float z,float lift=0.f) { return {x,airport::grade+lift,z}; }

// Airport batches rotate as a group later. Rain cover is indexed directly
// in world coordinates, so transform its corners at registration time.
inline void roofQuad(Art& a,V3 p,V3 q,V3 r,V3 s) {
    a.art.rainCover.addQuad(airport::toWorld(p),airport::toWorld(q),airport::toWorld(r),airport::toWorld(s));
}
inline void coverRoof(Art& a,V3 center,float width,float depth) {
    a.art.rainCover.addRoof(airport::toWorld(center),airport::worldDirection(east)*(.5f*width),
                            airport::worldDirection(north)*(.5f*depth));
}

void surface(Art&,Finish,airport::Rectangle,float y,Color);
void stripe(Art&,float x,float z,float w,float d,Color,float y=airport::grade+pavementLift+.025f);
void boxWithCollision(Art&,Finish,V3 center,V3 size,Color color={});
void sign(Art&,std::string_view,V3 center,float width,float height,float textSize,bool facingSouth=true);
void downlight(Art&,V3 position,float span,float lumens,float reach,float kelvin);
void scenicSpot(Art&,V3 position,V3 target,float lumens,float reach,float kelvin);

} // namespace airfield
} // namespace relay::scenery
