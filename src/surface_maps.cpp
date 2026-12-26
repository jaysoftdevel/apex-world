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

V3 decodedNormal(const unsigned char* sample) {
    constexpr float scale=2.f/255.f;
    return {float(sample[0])*scale-1.f,float(sample[1])*scale-1.f,float(sample[2])*scale-1.f};
}

std::vector<unsigned char> lowerLevel(std::span<const unsigned char> input,int width,int height,
                                     SurfaceMapChannel channel) {
    const int w=std::max(1,width/2),h=std::max(1,height/2);
    std::vector<unsigned char> result(std::size_t(w)*h*4);
    const bool cutout=channel==SurfaceMapChannel::Cutout;
    const bool packed=channel==SurfaceMapChannel::Orm;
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
                total[c]+=packed && c==1?value*value:value*sampleWeight;
            }
            total[3]+=alpha;
            weight+=sampleWeight;
        }
        auto* pixel=result.data()+(std::size_t(y)*w+x)*4u;
        for (unsigned c=0;c<3;++c) {
            const float mean=total[c]/std::max(weight,.00001f);
            pixel[c]=cutout?srgbByte(mean):surfaceByte(packed && c==1?std::sqrt(mean):mean);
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

void softenSurfaceWrap(jsd::Image& image,SurfaceMapChannel channel) {
    const auto& srgb=srgbValues();
    const auto blend=[&](unsigned char* a,unsigned char* b,float weight) {
        for (unsigned c=0;c<3u;++c) {
            if (channel==SurfaceMapChannel::Albedo) {
                const float left=srgb[a[c]],right=srgb[b[c]];
                a[c]=srgbByte(rf::mix(left,right,weight));
                b[c]=srgbByte(rf::mix(right,left,weight));
            } else {
                const float left=float(a[c]),right=float(b[c]);
                a[c]=static_cast<unsigned char>(std::lround(rf::mix(left,right,weight)));
                b[c]=static_cast<unsigned char>(std::lround(rf::mix(right,left,weight)));
            }
        }
    };
    const auto width=std::size_t(image.width);
    const auto height=std::size_t(image.height);
    const auto pixel=[&](std::size_t x,std::size_t y) { return image.rgba.data()+(y*width+x)*4u; };
    // Fuse the opposing edge colors over a short band before making the mip chain.
    // The scan's main field, joints and packed water masks retain their original values.
    const auto band=[](std::size_t size) { return std::min({size/2u,std::size_t(16),size/48u+1u}); };
    const auto weight=[](std::size_t distance,std::size_t reach) {
        const float t=1.f-float(distance)/float(reach);
        return .5f*t*t*(3.f-2.f*t);
    };
    const auto horizontal=band(width),vertical=band(height);
    for (std::size_t x=0;x<horizontal;++x) {
        const auto w=weight(x,horizontal);
        for (std::size_t y=0;y<height;++y) blend(pixel(x,y),pixel(width-1u-x,y),w);
    }
    for (std::size_t y=0;y<vertical;++y) {
        const auto w=weight(y,vertical);
        for (std::size_t x=0;x<width;++x) blend(pixel(x,y),pixel(x,height-1u-y),w);
    }
}

void preserveCompressedNormalRoughness(gfx::PreparedMipChain& orm,const gfx::PreparedMipChain& normal,int edge) {
    if (normal.size()<2u) return;
    std::vector<float> variance;
    for (std::size_t level=1;level<orm.size();++level) {
        const auto& parent=normal[level-1u];
        const auto& current=normal[level];
        const auto size=std::size_t(edge/2);
        if (variance.empty()) variance.resize(size*size);
        for (std::size_t y=0;y<size;++y) for (std::size_t x=0;x<size;++x) {
            const auto upper=y*2u*std::size_t(edge)+x*2u;
            const std::array positions{upper,upper+1u,upper+std::size_t(edge),upper+std::size_t(edge)+1u};
            V3 mean{};
            float energy=0.f;
            float prior=0.f;
            for (const auto i:positions) {
                const auto n=decodedNormal(parent.data()+i*4u);
                mean+=n*.25f;
                energy+=rf::dot(n,n)*.25f;
                if (level>1u) prior+=variance[i]*.25f;
            }
            const auto pixel=y*size+x;
            const auto n=decodedNormal(current.data()+pixel*4u);
            // Some source mip chains normalize at each level, while others retain the
            // shortened vector. Preserve the larger authored or accumulated spread.
            const float spread=std::max(prior+std::max(0.f,energy-rf::dot(mean,mean)),1.f-rf::dot(n,n));
            variance[pixel]=spread;
            // BC5 reconstructs Z and removes the length signal. Fold a bounded
            // part of this subpixel relief into squared perceptual roughness.
            const float correction=std::clamp((spread-.008f)*.24f,0.f,.08f);
            if (correction>0.f) {
                auto& value=orm[level][pixel*4u+1u];
                const float base=float(value)/255.f;
                value=surfaceByte(std::sqrt(base*base+correction));
            }
        }
        edge/=2;
    }
}

SurfaceReliefMips prepareSurfaceRelief(jsd::Image normal,jsd::Image orm) {
    // BC5 reconstructs unit normals. Carry the lost slope variance in the
    // roughness mip at the same scale before the two maps stream separately.
    const int edge=normal.width;
    if (edge<=0 || edge>4096 || (edge&(edge-1)) || normal.height!=edge ||
        orm.width!=edge || orm.height!=edge || normal.rgba.size()!=std::size_t(edge)*edge*4 ||
        orm.rgba.size()!=normal.rgba.size())
        throw std::invalid_argument("Surface relief requires matched square power-of-two RGBA maps");
    SurfaceReliefMips mips;
    mips.normal.push_back(std::move(normal.rgba));
    mips.orm.push_back(std::move(orm.rgba));
    for (int size=edge;size>1;size/=2) {
        mips.normal.push_back(lowerLevel(mips.normal.back(),size,size,SurfaceMapChannel::Normal));
        mips.orm.push_back(lowerLevel(mips.orm.back(),size,size,SurfaceMapChannel::Orm));
    }
    preserveCompressedNormalRoughness(mips.orm,mips.normal,edge);
    return mips;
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
            const V3 sample=decodedNormal(p);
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
    // Keep slope and curvature continuous across wrapped lattice cells.
    // Both are visible in grazing reflections on procedural height fields.
    const auto fade=[](float q) { return q*q*q*(q*(6.f*q-15.f)+10.f); };
    const float s=fade(a),t=fade(b);
    return rf::mix(rf::mix(sample(i,j),sample(i+1,j),s),rf::mix(sample(i,j+1),sample(i+1,j+1),s),t);
}

BakedSurface shadeSurface(int size,float bump,const SurfaceSampler& shade,const std::function<void()>& heartbeat) {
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
            // Wrapped Scharr derivatives suppress directional bias on bevels.
            const float nw=heights[pixel(x-1,y-1)],ne=heights[pixel(x+1,y-1)];
            const float sw=heights[pixel(x-1,y+1)],se=heights[pixel(x+1,y+1)];
            const float dx=10.f*(heights[pixel(x-1,y)]-heights[pixel(x+1,y)])+3.f*(nw-ne+sw-se);
            const float dy=10.f*(heights[pixel(x,y-1)]-heights[pixel(x,y+1)])+3.f*(nw-sw+ne-se);
            const V3 n=rf::normalized({dx*(bump/16.f),dy*(bump/16.f),1.f});
            normal[i]=surfaceByte(n.x*.5f+.5f);normal[i+1]=surfaceByte(n.y*.5f+.5f);
            normal[i+2]=surfaceByte(n.z*.5f+.5f);normal[i+3]=255;
        }
    }
    return {size,std::move(albedo),std::move(normal),std::move(roughness)};
}

SurfaceMaps bakeSurfaceMaps(gfx::Renderer& renderer,int size,float bump,const SurfaceSampler& shade,bool stream,
                            const std::function<void()>& heartbeat) {
    return shadeSurface(size,bump,shade,heartbeat).upload(renderer,stream);
}

SurfaceMaps BakedSurface::upload(gfx::Renderer& renderer,bool stream) && {
    // Match the prepared PBR strips. Average squared perceptual roughness before taking the root.
    const auto orm=stageSurfaceMap(renderer,{size,size,4,std::move(roughness)},SurfaceMapChannel::Orm,stream?256:size);
    if (stream)
        return {renderer.stageTexture(size,size,albedo),renderer.stageTexture(size,size,normal,false,false),orm};
    return {renderer.createTexture(size,size,albedo),renderer.createTexture(size,size,normal,false),orm};
}
}
