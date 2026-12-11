#include "surface_maps.hpp"

#include <stdexcept>

namespace relay {
unsigned char surfaceByte(float x) { return static_cast<unsigned char>(std::lround(rf::clamp(x)*255.f)); }

namespace {
const auto& srgbValues() {
    static const auto values=[] {
        std::array<float,256> result{};
        for (unsigned i=0;i<result.size();++i) {
            const float s=float(i)/255.f;
            result[i]=s<=.04045f?s/12.92f:std::pow((s+.055f)/1.055f,2.4f);
        }
        return result;
    }();
    return values;
}

unsigned char srgbByte(float linear) {
    return surfaceByte(linear<=.0031308f?linear*12.92f:1.055f*std::pow(linear,1.f/2.4f)-.055f);
}

std::vector<unsigned char> lowerLevel(std::span<const unsigned char> input,int width,int height,
                                     SurfaceMapChannel channel) {
    const int w=std::max(1,width/2),h=std::max(1,height/2);
    std::vector<unsigned char> result(std::size_t(w)*h*4);
    const bool cutout=channel==SurfaceMapChannel::Cutout;
    const auto& srgb=srgbValues();
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        const int left=x*width/w,right=(x+1)*width/w,top=y*height/h,bottom=(y+1)*height/h;
        const float count=float((right-left)*(bottom-top));
        float weight=0.f;
        std::array<float,4> total{};
        for (int sy=top;sy<bottom;++sy) for (int sx=left;sx<right;++sx) {
            const auto* pixel=input.data()+(std::size_t(sy)*width+sx)*4u;
            const float alpha=float(pixel[3])/255.f;
            const float sampleWeight=cutout?alpha:1.f;
            for (unsigned c=0;c<3;++c) {
                const float value=cutout?srgb[pixel[c]]:float(pixel[c])/255.f;
                total[c]+=!cutout && c==1?value*value:value*sampleWeight;
            }
            total[3]+=alpha;
            weight+=sampleWeight;
        }
        auto* pixel=result.data()+(std::size_t(y)*w+x)*4u;
        for (unsigned c=0;c<3;++c) {
            const float mean=total[c]/std::max(weight,.00001f);
            pixel[c]=cutout?srgbByte(mean):surfaceByte(c==1?std::sqrt(mean):mean);
        }
        pixel[3]=surfaceByte(total[3]/count);
    }
    return result;
}

void preserveCoverage(gfx::PreparedMipChain& levels,unsigned cutoff) {
    const auto coverage=[cutoff](const auto& pixels) {
        std::size_t covered=0;
        for (std::size_t i=3;i<pixels.size();i+=4) covered+=pixels[i]>=cutoff;
        return float(covered)/float(pixels.size()/4);
    };
    const float baseCoverage=coverage(levels.front());
    for (std::size_t level=1;level<levels.size();++level) {
        auto& pixels=levels[level];
        if (pixels.size()<64u*4u) break;
        std::array<unsigned,256> counts{};
        for (std::size_t i=3;i<pixels.size();i+=4) ++counts[pixels[i]];
        const auto target=unsigned(std::lround(baseCoverage*float(pixels.size()/4)));
        unsigned value=255,covered=counts.back();
        while (value>1u && covered<target) covered+=counts[--value];
        const float scale=rf::clamp(float(cutoff)/float(value),.58f,2.12f);
        for (std::size_t i=3;i<pixels.size();i+=4)
            pixels[i]=surfaceByte(float(pixels[i])*scale/255.f);
    }
}
}

gfx::TextureId stageSurfaceMap(gfx::Renderer& renderer,jsd::Image image,SurfaceMapChannel channel,
                               int coarseEdge,float alphaCutoff) {
    if (image.width<=0 || image.height<=0 || image.width>4096 || image.height>4096 ||
        std::size_t(image.width)*image.height*4u!=image.rgba.size())
        throw std::invalid_argument("Invalid surface map dimensions");
    if (channel==SurfaceMapChannel::Albedo)
        return renderer.stageTexture(image.width,image.height,image.rgba,true,true,coarseEdge);
    if (channel==SurfaceMapChannel::Normal) {
        for (std::size_t i=0;i<image.rgba.size();i+=4) {
            auto* p=image.rgba.data()+i;
            const V3 sample{float(p[0])*(2.f/255.f)-1.f,float(p[1])*(2.f/255.f)-1.f,float(p[2])*(2.f/255.f)-1.f};
            const auto n=rf::dot(sample,sample)>.01f?rf::normalized(sample):V3{0,0,1};
            p[0]=surfaceByte(n.x*.5f+.5f);p[1]=surfaceByte(n.y*.5f+.5f);p[2]=surfaceByte(n.z*.5f+.5f);
        }
        return renderer.stageTexture(image.width,image.height,image.rgba,false,false,coarseEdge);
    }
    gfx::PreparedMipChain levels;
    levels.push_back(std::move(image.rgba));
    for (int width=image.width,height=image.height;width>1 || height>1;) {
        levels.push_back(lowerLevel(levels.back(),width,height,channel));
        width=std::max(1,width/2);
        height=std::max(1,height/2);
    }
    const bool cutout=channel==SurfaceMapChannel::Cutout;
    if (cutout) preserveCoverage(levels,unsigned(std::ceil(rf::clamp(alphaCutoff)*255.f)));
    return renderer.stageTextureMips(image.width,image.height,std::move(levels),cutout,false,coarseEdge);
}

float tileNoise(float u,float v,int columns,int rows,uint32_t seed) {
    const float x=u*float(columns),y=v*float(rows);
    const int i=int(std::floor(x)),j=int(std::floor(y));
    const auto sample=[&](int a,int b) {
        a=(a%columns+columns)%columns;
        b=(b%rows+rows)%rows;
        return random01(seed+uint32_t(a)*713381u+uint32_t(b)*1281691u);
    };
    const float a=x-float(i),b=y-float(j);
    const float s=a*a*(3.f-2.f*a),t=b*b*(3.f-2.f*b);
    return rf::mix(rf::mix(sample(i,j),sample(i+1,j),s),rf::mix(sample(i,j+1),sample(i+1,j+1),s),t);
}

SurfaceMaps bakeSurfaceMaps(gfx::Renderer& renderer,int size,float bump,const SurfaceSampler& shade,bool stream,
                            const std::function<void()>& heartbeat) {
    const auto pixel=[=](int x,int y) { return std::size_t(((y+size)%size)*size+(x+size)%size); };
    std::vector<float> heights(std::size_t(size)*size);
    std::vector<unsigned char> albedo(heights.size()*4), normal(albedo.size()), roughness(albedo.size());
    for (int y=0;y<size;++y) {
        if (heartbeat && y%16==0) heartbeat();
        for (int x=0;x<size;++x) {
            const auto i=pixel(x,y);
            const auto p=shade(float(x)/size,float(y)/size,uint32_t(i));
            heights[i]=p.height;
            albedo[i*4]=surfaceByte(p.color.x);albedo[i*4+1]=surfaceByte(p.color.y);albedo[i*4+2]=surfaceByte(p.color.z);albedo[i*4+3]=255;
            roughness[i*4]=surfaceByte(p.occlusion);roughness[i*4+1]=surfaceByte(p.roughness);
            roughness[i*4+2]=surfaceByte(p.metalness);roughness[i*4+3]=surfaceByte(p.waterRetention);
        }
    }
    for (int y=0;y<size;++y) {
        if (heartbeat && y%16==0) heartbeat();
        for (int x=0;x<size;++x) {
            const auto i=pixel(x,y)*4;
            const V3 n=rf::normalized({(heights[pixel(x-1,y)]-heights[pixel(x+1,y)])*bump,
                (heights[pixel(x,y-1)]-heights[pixel(x,y+1)])*bump,1});
            normal[i]=surfaceByte(n.x*.5f+.5f);normal[i+1]=surfaceByte(n.y*.5f+.5f);
            normal[i+2]=surfaceByte(n.z*.5f+.5f);normal[i+3]=255;
        }
    }
    // Match the prepared PBR strips. Average squared perceptual roughness before taking the root.
    const auto orm=stageSurfaceMap(renderer,{size,size,4,std::move(roughness)},SurfaceMapChannel::Orm,stream?256:size);
    if (stream)
        return {renderer.stageTexture(size,size,albedo),renderer.stageTexture(size,size,normal,false,false),orm};
    return {renderer.createTexture(size,size,albedo),renderer.createTexture(size,size,normal,false),orm};
}
}
