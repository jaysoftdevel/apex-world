#include "art.hpp"
#include "mesh_lettering.hpp"

#include <algorithm>
#include <cmath>

namespace relay::scenery {
namespace {

constexpr int columns=16,rows=6,cellWidth=64,cellHeight=56;
constexpr int width=columns*cellWidth,height=rows*cellHeight;
constexpr float pixelsPerUnit=5.f,pad=3.f;

struct GlyphImage {
    float x0{},y0{},x1{},y1{};
    gfx::ImageRegion uv;
};

struct LetterImages {
    std::array<GlyphImage,95> glyphs{};
    std::vector<unsigned char> rgba;

    LetterImages():rgba(std::size_t(width)*height*4u,255u) {
        for (std::size_t i=3;i<rgba.size();i+=4) rgba[i]=0;
        for (unsigned index=0;index<glyphs.size();++index) {
            const char ch=static_cast<char>(index+32u);
            const std::string_view letter(&ch,1);
            const float advance=relay::art::signWidth(letter);
            const auto code=static_cast<unsigned char>(ch);
            if (!relay::art::signGlyph(code).count) continue;
            const float cx=float((index%columns)*cellWidth),cy=float((index/columns)*cellHeight);
            constexpr float originY=cellHeight*.5f;
            const float originX=cellWidth*.5f;
            float left=float(cellWidth),top=float(cellHeight),right=0.f,bottom=0.f;
            relay::art::signSpans(letter,[&](float l0,float r0,float l1,float r1,float low,float high) {
                const float y0=originY-high*pixelsPerUnit,y1=originY-low*pixelsPerUnit;
                left=std::min(left,originX+std::min(l0,l1)*pixelsPerUnit);
                right=std::max(right,originX+std::max(r0,r1)*pixelsPerUnit);
                top=std::min(top,y0);
                bottom=std::max(bottom,y1);
                for (int row=std::max(1,int(std::floor(y0)));row<std::min(cellHeight-1,int(std::ceil(y1)));++row) {
                    const float yBegin=std::max(float(row),y0),yEnd=std::min(float(row+1),y1);
                    const float t=((yBegin+yEnd)*.5f-y0)/(y1-y0);
                    const float l=originX+rf::mix(l1,l0,t)*pixelsPerUnit;
                    const float r=originX+rf::mix(r1,r0,t)*pixelsPerUnit;
                    for (int x=std::max(1,int(std::floor(l)));x<std::min(cellWidth-1,int(std::ceil(r)));++x) {
                        auto& alpha=rgba[(std::size_t(int(cy)+row)*width+int(cx)+x)*4u+3u];
                        const float area=(std::min(float(x+1),r)-std::max(float(x),l))*(yEnd-yBegin);
                        alpha=static_cast<unsigned char>(std::min(255.f,float(alpha)+255.f*rf::clamp(area)));
                    }
                }
            });
            left=std::max(.5f,std::floor(left)-pad);
            right=std::min(float(cellWidth)-.5f,std::ceil(right)+pad);
            top=std::max(.5f,std::floor(top)-pad);
            bottom=std::min(float(cellHeight)-.5f,std::ceil(bottom)+pad);
            glyphs[index]={
                (left-originX)/pixelsPerUnit+advance*.5f,(originY-bottom)/pixelsPerUnit,
                (right-originX)/pixelsPerUnit+advance*.5f,(originY-top)/pixelsPerUnit,
                {(cx+left)/width,(cy+top)/height,(cx+right)/width,(cy+bottom)/height}
            };
        }
    }
};

} // namespace

void lettering(Art& a,Finish slot,std::string_view text,V3 center,V3 right,V3 up,float size,Color col) {
    if (text.empty() || size<=0.f) return;
    static const LetterImages letters;
    if (!a.worldLetterAtlas.value) {
        a.worldLetterAtlas=a.uploadToRenderer([&](auto& renderer) {
            return renderer.createTexture(width,height,letters.rgba,false);
        });
        a.art.preparedTextures.push_back(a.worldLetterAtlas);
    }
    const auto ink=std::find(letterInks.begin(),letterInks.end(),slot);
    const auto finish=Finish(LetterWhite+(ink==letterInks.end()?0u:unsigned(ink-letterInks.begin())));
    auto& material=a.finish[finish];
    material=a.finish[slot];
    material.albedoTexture=a.worldLetterAtlas;
    material.normalTexture=material.ormTexture=material.emissiveTexture={};
    material.virtualTexture={};
    material.surface=gfx::SurfaceKind::Textured;
    material.projection=gfx::TextureProjection::UV;
    material.textureScale=1.f;
    material.detail={};
    material.alphaMode=gfx::AlphaMode::Mask;
    material.alphaCutoff=.41f;
    material.castShadow=material.castLocalShadow=false;
    right=rf::normalized(right)*size;
    up=rf::normalized(up)*size;
    const V3 normal=rf::normalized(rf::cross(right,up));
    float pen=-relay::art::signWidth(text)*.5f;
    const auto at=[&](float x,float y,float u,float v) {
        return gfx::Vertex{center+right*(pen+x)+up*y,normal,col,u,v};
    };
    for (const unsigned char ch:text) {
        if ((ch&0xc0u)==0x80u) continue;
        const auto& shape=relay::art::signGlyph(ch);
        const auto& image=letters.glyphs[ch>=32 && ch<=126?ch-32u:0u];
        if (shape.count)
            a.bucket[finish].smoothQuad(at(image.x0,image.y0,image.uv.u0,image.uv.v1),
                at(image.x1,image.y0,image.uv.u1,image.uv.v1),at(image.x1,image.y1,image.uv.u1,image.uv.v0),
                at(image.x0,image.y1,image.uv.u0,image.uv.v0));
        pen+=float(shape.advance)*relay::art::signFontX+relay::art::signTracking;
    }
}

} // namespace relay::scenery
