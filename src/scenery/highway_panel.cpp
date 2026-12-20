#include "highway_panel.hpp"
#include "mesh_lettering.hpp"

#include <cmath>

namespace relay::scenery {
namespace {
std::array<unsigned char,3> sheeting(Finish finish) {
    switch (finish) {
    case SignWhite: return {239,245,236};
    case SignBlack: return {23,28,25};
    case SignYellow: return {250,195,46};
    case Vermilion: return {187,38,31};
    case RouteBlue: return {31,87,156};
    case TouristBrown: return {120,76,51};
    default: return {36,110,77};
    }
}
}

HighwayPanel::HighwayPanel(Art& art,V3 center,V3 normal,float width,float height,Finish color,Finish border)
    : art_(art),face_{center+normal*.065f,normal,rf::cross(V3{0,1,0},normal),width,height},
      width_(width>5.f?512:width>2.f?256:128),height_(height>1.3f?128:height>.7f?64:32),image_(std::size_t(width_)*height_*4u,255u) {
    const float yaw=std::atan2(normal.x,normal.z);
    art_.rounded(Galvanized,center,{width+.04f,height+.04f,.092f},{.70f,.76f,.79f,1},yaw);
    rectangle(color,0.f,0.f,width,height);
    const float line=std::min(.048f,height*.045f);
    for (const float side:{-1.f,1.f}) {
        rectangle(border,0.f,side*(height*.5f-2.f*line),width-4.f*line,line);
        rectangle(border,side*(width*.5f-2.f*line),0.f,line,height-4.f*line);
    }
}

void HighwayPanel::pixel(int x,int y,Finish ink,float coverage) {
    const auto rgb=sheeting(ink);
    const auto i=(std::size_t(y)*width_+x)*4u;
    for (unsigned c=0;c<rgb.size();++c) {
        image_[i+c]=static_cast<unsigned char>(std::lround(rf::mix(float(image_[i+c]),float(rgb[c]),coverage)));
    }
}

void HighwayPanel::rectangle(Finish ink,float x,float y,float width,float height) {
    const float u=float(width_)/face_.width,v=float(height_)/face_.height;
    const float l=u*(x-width*.5f)+float(width_)*.5f,r=l+u*width;
    const float t=v*(-y-height*.5f)+float(height_)*.5f,b=t+v*height;
    for (int j=std::max(0,int(std::floor(t)));j<std::min(height_,int(std::ceil(b)));++j)
        for (int i=std::max(0,int(std::floor(l)));i<std::min(width_,int(std::ceil(r)));++i) {
            const float dx=std::min(float(i+1),r)-std::max(float(i),l);
            const float dy=std::min(float(j+1),b)-std::max(float(j),t);
            pixel(i,j,ink,rf::clamp(dx*dy));
        }
}

void HighwayPanel::text(std::string_view text,float x,float y,float height,Finish ink) {
    const float advance=relay::art::signWidth(text);
    if (advance<=0.f) return;
    const float size=std::min(height/7.f,(face_.width-.18f-2.f*std::abs(x))/advance);
    if (size<=0.f) return;
    const float u=float(width_)/face_.width,v=float(height_)/face_.height;
    const auto px=[&](float coordinate) { return (x+coordinate*size)*u+float(width_)*.5f; };
    const auto py=[&](float coordinate) { return (-y-coordinate*size)*v+float(height_)*.5f; };
    std::vector<float> coverage(std::size_t(width_)*std::size_t(height_));
    relay::art::signSpans(text,[&](float leftBottom,float rightBottom,float leftTop,float rightTop,float bottom,float top) {
        const float y0=py(top),y1=py(bottom);
        for (int row=std::max(0,int(std::floor(y0)));row<std::min(height_,int(std::ceil(y1)));++row) {
            const float low=std::max(float(row),y0),high=std::min(float(row+1),y1);
            for (float sample:{.25f,.75f}) {
                const float along=(rf::mix(low,high,sample)-y0)/(y1-y0);
                const float l=px(rf::mix(leftTop,leftBottom,along)),r=px(rf::mix(rightTop,rightBottom,along));
                for (int column=std::max(0,int(std::floor(l)));column<std::min(width_,int(std::ceil(r)));++column) {
                    const float overlap=std::min(float(column+1),r)-std::max(float(column),l);
                    coverage[std::size_t(row)*std::size_t(width_)+std::size_t(column)]+=(high-low)*overlap*.5f;
                }
            }
        }
    });
    for (int row=0;row<height_;++row)
        for (int column=0;column<width_;++column) {
            const float alpha=coverage[std::size_t(row)*std::size_t(width_)+std::size_t(column)];
            if (alpha>0.f) pixel(column,row,ink,rf::clamp(alpha));
        }
}

void HighwayPanel::arrow(float x,float y,V3 direction,float length,Finish ink) {
    const float sx=rf::dot(direction,face_.right),sy=direction.y;
    const float metresX=face_.width/float(width_),metresY=face_.height/float(height_);
    const float feather=.7f*std::max(metresX,metresY);
    for (int j=0;j<height_;++j) for (int i=0;i<width_;++i) {
        const float dx=(float(i)+.5f)*metresX-face_.width*.5f-x;
        const float dy=face_.height*.5f-(float(j)+.5f)*metresY-y;
        const float forward=dx*sx+dy*sy,side=std::abs(dx*sy-dy*sx);
        const float tail=std::min({forward+length*.50f,length*.13f-forward,length*.109f-side});
        const float head=std::min(forward-length*.105f,(length*.50f-forward)*.79f-side);
        const float coverage=rf::clamp(.5f+std::max(tail,head)/feather);
        if (coverage>0.f) pixel(i,j,ink,coverage);
    }
}

void HighwayPanel::motorway(float x,float y,float height) {
    const float mx=face_.width/float(width_),my=face_.height/float(height_);
    const int firstX=std::max(0,int(std::floor((x-height*.49f+face_.width*.5f)/mx)));
    const int lastX=std::min(width_,int(std::ceil((x+height*.49f+face_.width*.5f)/mx)));
    const int firstY=std::max(0,int(std::floor((face_.height*.5f-y-height*.52f)/my)));
    const int lastY=std::min(height_,int(std::ceil((face_.height*.5f-y+height*.52f)/my)));
    const float feather=.73f*std::max(mx,my)/height;
    for (int j=firstY;j<lastY;++j) for (int i=firstX;i<lastX;++i) {
        const float lateral=std::abs(((float(i)+.5f)*mx-face_.width*.5f-x)/height);
        const float vertical=(face_.height*.5f-(float(j)+.5f)*my-y)/height;
        const float road=std::min(.48f-std::abs(vertical),.049f-std::abs(lateral-(.20f-.25f*vertical)));
        const float bridge=std::min(.40f-lateral,.054f-std::abs(vertical-.185f));
        const float coverage=rf::clamp(.5f+std::max(road,bridge)/feather);
        if (coverage>0.f) pixel(i,j,SignWhite,coverage);
    }
}

void HighwayPanel::publish(unsigned owner) {
    const auto texture=art_.uploadToRenderer([&](auto& renderer) {
        return renderer.createTexture(width_,height_,image_,true);
    });
    const auto vertex=[&](float x,float y,float u,float v) {
        return gfx::Vertex{face_.at(x*face_.width,y*face_.height),face_.normal,{},u,v};
    };
    MeshBuilder surface;
    surface.smoothQuad(vertex(-.5f,-.5f,0.f,1.f),vertex(.5f,-.5f,1.f,1.f),
        vertex(.5f,.5f,1.f,0.f),vertex(-.5f,.5f,0.f,0.f));
    const auto mesh=art_.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(surface.vertices); });
    gfx::Material material;
    material.albedoTexture=material.emissiveTexture=texture;
    material.roughness=.69f;
    material.castShadow=material.castLocalShadow=false;
    const auto [low,high]=Art::limits(surface.vertices);
    art_.art.batches.push_back({mesh,material,(low+high)*.5f,(high-low)*.5f});
    auto& batch=art_.art.batches.back();
    batch.roadsideSign=owner;
    batch.highwayPanel=true;
    if (owner!=~0u) art_.art.roadsideSigns[owner].supportsHighwayPanel=true;
}

} // namespace relay::scenery
