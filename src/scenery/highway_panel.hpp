#pragma once

#include "signs.hpp"

namespace relay::scenery {

// Bake the sheeting, border and legends onto one mipmapped face.
class HighwayPanel {
public:
    HighwayPanel(Art&,V3 center,V3 normal,float width,float height,Finish color=RouteBlue,Finish border=SignWhite);
    const RoadPanel& face() const { return face_; }
    void rectangle(Finish,float x,float y,float width,float height);
    void text(std::string_view,float x,float y,float height,Finish ink=SignWhite);
    void arrow(float x,float y,V3 direction,float length,Finish ink=SignWhite);
    void motorway(float x,float y,float height);
    void publish(unsigned owner=~0u);

private:
    void pixel(int x,int y,Finish,float coverage);
    Art& art_;
    RoadPanel face_;
    int width_,height_;
    std::vector<unsigned char> image_;
};

void lightHighwaySign(Art&,const RoadPanel&,bool overhead,unsigned owner=~0u,float output=1.f);

} // namespace relay::scenery
