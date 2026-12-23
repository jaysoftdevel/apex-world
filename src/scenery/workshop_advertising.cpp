#include "workshop_advertising.hpp"
#include "workshop_exterior.hpp"
#include "mesh_lettering.hpp"

#include <cmath>

namespace relay::scenery {
namespace {

void paint(std::vector<unsigned char>& page,std::size_t offset,Color color,float coverage=1.f) {
    const std::array channels{color.r,color.g,color.b};
    for (unsigned i=0;i<channels.size();++i)
        page[offset+i]=static_cast<unsigned char>(std::lround(rf::mix(float(page[offset+i]),
            rf::clamp(channels[i])*255.f,coverage)));
}

void paintWorkshopAtlas(Art& a,const SignAtlas& atlas,const CityLayout& city) {
    const unsigned cellWidth=atlas.width+2u*signAtlasPad,cellHeight=atlas.height+2u*signAtlasPad;
    const unsigned width=cellWidth*signAtlasColumns,height=cellHeight*atlas.rows;
    const bool marquee=atlas.firstFinish==WorkshopMarquee;
    const bool poster=atlas.firstFinish==WorkshopPoster;
    for (unsigned page=0;page<atlas.pages;++page) {
        // Spare cells must stay dark in the coarsest mips.
        std::vector<unsigned char> color(std::size_t(width)*height*4u,0u);
        for (std::size_t i=3;i<color.size();i+=4) color[i]=255u;
        auto emission=color;
        std::vector<float> coverage(cellWidth*cellHeight);
        for (const auto& site:city.garages()) {
            const auto branch=site.workshopBranch();
            if (branch==WorkshopBranch::Count || unsigned(branch)/atlas.cellsPerPage()!=page) continue;
            const auto& shop=workshopExterior(branch);
            const unsigned cell=unsigned(branch)%atlas.cellsPerPage();
            const unsigned pixelX=cell%signAtlasColumns*cellWidth,pixelY=cell/signAtlasColumns*cellHeight;
            const auto offset=[&](unsigned x,unsigned y) { return (std::size_t(pixelY+y)*width+pixelX+x)*4u; };
            const float w=float(atlas.width),h=float(atlas.height);
            const float pad=float(signAtlasPad);
            for (unsigned y=0;y<cellHeight;++y) for (unsigned x=0;x<cellWidth;++x) {
                const float u=rf::clamp((float(x)-pad+.5f)/w);
                const float v=rf::clamp((float(y)-pad+.5f)/h);
                const auto p=offset(x,y);
                const float stroke=(u-.16f)+(v-.75f)*.38f;
                const bool stripe=!marquee && v>.71f && v<.895f && stroke<0.f &&
                    stroke>-.114f && std::fmod(-stroke,.037f)<.024f;
                const bool border=u>.026f && u<.974f && ((v>.062f && v<.083f) || (v>.906f && v<.931f));
                const float shade=.185f+.15f*(1.f-u)*v;
                const Color background{.057f+shop.accent.r*shade,.073f+shop.accent.g*shade,.094f+shop.accent.b*shade,1};
                paint(color,p,stripe || border?shop.accent:background);
                paint(emission,p,colored(shop.accent,border?.46f:stripe?.26f:.036f));
            }
            const auto text=[&](std::string_view label,float middle,float targetHeight,float light,Color ink) {
                const float advance=relay::art::signWidth(label);
                if (advance<=0.f) return;
                const float scale=std::min(h*targetHeight/7.f,(w*.89f)/advance);
                std::fill(coverage.begin(),coverage.end(),0.f);
                const float xCenter=pad+w*.5f,yCenter=pad+h*middle;
                relay::art::signSpans(label,[&](float l0,float r0,float l1,float r1,float lower,float upper) {
                    const float top=yCenter-upper*scale,bottom=yCenter-lower*scale;
                    if (bottom<=top) return;
                    for (int y=std::max(int(signAtlasPad),int(std::floor(top)));
                         y<std::min(int(cellHeight-signAtlasPad),int(std::ceil(bottom)));++y) {
                        const float y0=std::max(float(y),top),y1=std::min(float(y+1),bottom);
                        const float t=((y0+y1)*.5f-top)/(bottom-top);
                        const float left=xCenter+rf::mix(l1,l0,t)*scale,right=xCenter+rf::mix(r1,r0,t)*scale;
                        for (int x=std::max(int(signAtlasPad),int(std::floor(left)));
                             x<std::min(int(cellWidth-signAtlasPad),int(std::ceil(right)));++x) {
                            const float edge=std::min(float(x+1),right)-std::max(float(x),left);
                            const float area=rf::clamp(edge*(y1-y0));
                            // Several disjoint glyph spans can share one pixel.
                            coverage[unsigned(y)*cellWidth+unsigned(x)]+=area;
                        }
                    }
                });
                for (unsigned y=signAtlasPad;y<cellHeight-signAtlasPad;++y)
                    for (unsigned x=signAtlasPad;x<cellWidth-signAtlasPad;++x) {
                        const float area=rf::clamp(coverage[y*cellWidth+x]);
                        if (area<=0.f) continue;
                        const auto p=offset(x,y);
                        paint(color,p,ink,area);
                        paint(emission,p,{light,light,light,1.f},area);
                    }
            };
            if (marquee) text(site.label(),.50f,.65f,.96f,{.98f,.97f,.92f,1});
            else {
                text("GLASSPORT AUTO",.198f,poster?.071f:.109f,.73f,shop.accent);
                text(site.label(),.418f,poster?.139f:.251f,.98f,{.98f,.97f,.92f,1});
                text(shop.service,.641f,poster?.074f:.125f,.84f,{.87f,.91f,.92f,1});
            }
        }
        const auto finish=Finish(unsigned(atlas.firstFinish)+page);
        a.material(finish,{.93f,.96f,.98f,1},.53f,false);
        auto& surface=a.finish[finish];
        surface.emissive=marquee?Color{1.62f,1.52f,1.39f,1}:Color{1.49f,1.43f,1.34f,1};
        surface.castLocalShadow=false;
        surface.filterDistantEmission=true;
        surface.albedoTexture=a.uploadToRenderer([&](auto& renderer) {
            return renderer.createTexture(width,height,color,true);
        });
        surface.emissiveTexture=a.uploadToRenderer([&](auto& renderer) {
            return renderer.createTexture(width,height,emission,true);
        });
        a.art.preparedTextures.push_back(surface.albedoTexture);
        a.art.preparedTextures.push_back(surface.emissiveTexture);
    }
}

} // namespace

void prepareWorkshopAdvertising(Art& a,const CityLayout& city) {
    for (const auto& atlas:{workshopBoardAtlas,workshopPosterAtlas,workshopMarqueeAtlas})
        paintWorkshopAtlas(a,atlas,city);
}

} // namespace relay::scenery
