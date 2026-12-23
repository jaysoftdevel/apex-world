#include "sign_atlas.hpp"

#include <jsd/assets.hpp>

namespace relay::scenery {

namespace {
// Bake a light guide into the existing emission page. Keep all sampling
// inside one padded cell, including the edge of a cropped blade sign.
void preparePage(jsd::Image& image,const SignAtlas& atlas,unsigned page,bool emission) {
    constexpr std::array<std::array<float,3>,4> tube{{
        {.16f,1.f,.88f},{1.f,.16f,.46f},{.28f,.58f,1.f},{1.f,.67f,.18f}
    }};
    const unsigned w=atlas.width,h=atlas.height;
    for (unsigned i=0;i<atlas.cellsPerPage();++i) {
        const unsigned id=page*atlas.cellsPerPage()+i;
        const auto& tint=tube[id%4];
        const unsigned x0=(i%signAtlasColumns)*(w+signAtlasPad*2)+signAtlasPad;
        const unsigned y0=(i/signAtlasColumns)*(h+signAtlasPad*2)+signAtlasPad;
        const bool shop=atlas.firstFinish==ShopLed;
        if (emission) for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
            unsigned char* rgb=image.rgba.data()+4u*((y+y0)*unsigned(image.width)+x+x0);
            const float edge=float(std::min({x,y,w-1-x,h-1-y}));
            const float d=std::abs(edge-(shop?3.f:5.f));
            const bool corner=(x<34u || x>w-35u || y==h-4u);
            const float strip=(shop?.78f:.49f)*(id%3u==0 || corner?1.f:.34f)/(1.f+d*d*.48f);
            // The dark baffle between diodes is filtered into the atlas mips.
            const float aperture=((x+1u)%4u==0u || (y+1u)%4u==0u)?.946f:1.f;
            const float floor=float(std::min({rgb[0],rgb[1],rgb[2]}))*.062f;
            for (unsigned c=0;c<3u;++c) {
                const float source=std::max(0.f,float(rgb[c])*1.055f-floor);
                const float halo=tint[c]*strip;
                rgb[c]=static_cast<unsigned char>(std::min(255.f,source*aperture*(1.f-.52f*halo)+255.f*halo)+.5f);
            }
        }
        // Extend the new edge colour into the guard texels before mip generation.
        constexpr int pad=int(signAtlasPad);
        for (int y=-pad;y<int(h)+pad;++y) for (int x=-pad;x<int(w)+pad;++x) {
            if (x>=0 && x<int(w) && y>=0 && y<int(h)) continue;
            const auto idx=[&](int u,int v){ return 4*((int(y0)+v)*image.width+int(x0)+u); };
            std::copy_n(image.rgba.data()+idx(std::clamp(x,0,int(w)-1),std::clamp(y,0,int(h)-1)),4,
                        image.rgba.data()+idx(x,y));
        }
    }
}
} // namespace

void signMaterials(Art& a,const std::filesystem::path& directory) {
    for (const auto& atlas:{shopAtlas,adAtlas}) {
        for (unsigned page=0;page<atlas.pages;++page) {
            const auto finish=Finish(unsigned(atlas.firstFinish)+page);
            a.material(finish,{.88f,.92f,.94f,1},.395f,false);
            auto& material=a.finish[finish];
            material.filterDistantEmission=true;
            material.clearcoat=.18f;
            material.clearcoatRoughness=.187f;
            const float light=atlas.firstFinish==ShopLed && page>=3?3.67f:2.55f;
            material.emissive={light,light,light,1.f};
            for (const auto& [suffix,slot]:std::array{
                std::pair{"-color.png",&gfx::Material::albedoTexture},
                std::pair{"-emission.png",&gfx::Material::emissiveTexture}}) {
                auto image=jsd::loadImage(directory/(std::string(atlas.name)+"-"+std::to_string(page)+suffix));
                const auto width=(atlas.width+2u*signAtlasPad)*signAtlasColumns;
                const auto height=(atlas.height+2u*signAtlasPad)*atlas.rows;
                if (unsigned(image.width)!=width || unsigned(image.height)!=height)
                    throw std::runtime_error("Unexpected Glassport sign atlas dimensions");
                preparePage(image,atlas,page,slot==&gfx::Material::emissiveTexture);
                // One-pixel type and logos must survive on the lowest preset.
                // Keep both maps resident so a coarse emission page can never
                // cover sharp lettering while driving past the sign.
                material.*slot=a.uploadToRenderer([&](auto& renderer) {
                    return renderer.createTexture(image.width,image.height,image.rgba,true);
                });
                a.art.preparedTextures.push_back(material.*slot);
            }
            if (atlas.firstFinish==adAtlas.firstFinish) {
                auto& print=a.finish[unsigned(printAtlas.firstFinish)+page];
                print=material;
                print.emissive={0,0,0,1};
                print.emissiveTexture={};
                print.clearcoat=.08f;
                print.roughness=.73f;
                auto& display=a.finish[unsigned(billboardAtlas.firstFinish)+page];
                display=material;
                display.emissive={4.25f,4.25f,4.25f,1.f};
                display.roughness=.48f;
            }
        }
    }
}

void atlasSignFace(Art& a,const SignAtlas& atlas,unsigned cell,CitySignType type,V3 center,V3 normal,
                   float width,float height) {
    const unsigned pitchX=atlas.width+2u*signAtlasPad,pitchY=atlas.height+2u*signAtlasPad;
    cell%=atlas.size();
    const auto finish=Finish(unsigned(atlas.firstFinish)+cell/atlas.cellsPerPage());
    cell%=atlas.cellsPerPage();
    const float x=float(cell%signAtlasColumns*pitchX+signAtlasPad);
    const float y=float(cell/signAtlasColumns*pitchY+signAtlasPad);
    const float aw=float(pitchX*signAtlasColumns),ah=float(pitchY*atlas.rows);
    const float u0=(x+.5f)/aw;
    const float u1=(x+(type==CitySignType::Blade?85.f:float(atlas.width))-.5f)/aw;
    const float v0=(y+.5f)/ah,v1=(y+float(atlas.height)-.5f)/ah;
    const V3 up{0,1,0},right=rf::cross(up,normal);
    const auto at=[&](float horizontal,float vertical,float u,float v) {
        return gfx::Vertex{center+right*(width*horizontal)+up*(height*vertical),normal,{},u,v};
    };
    a.bucket[finish].smoothQuad(at(-.5f,-.5f,u0,v1),at(.5f,-.5f,u1,v1),
        at(.5f,.5f,u1,v0),at(-.5f,.5f,u0,v0));
}

void ledCabinet(Art& a,const SignAtlas& atlas,unsigned cell,CitySignType type,V3 center,V3 normal,
                float width,float height,float depth,bool bothSides) {
    const auto yaw=std::atan2(normal.x,normal.z);
    const auto right=rf::cross({0,1,0},normal);
    const float edge=type==CitySignType::Rooftop?.077f:.034f;
    const auto housing=type==CitySignType::Rooftop?BridgeSteel:SignHousing;
    a.cube(housing,center,{width+edge*2.f,height+edge*2.f,depth},{.61f,.70f,.73f,1},yaw);
    for (float side:{-1.f,1.f}) {
        const auto rail=center+V3{0,side*(height*.5f+edge*.58f),0}+normal*(depth*.5f+.013f);
        a.cube(AnodizedTrim,rail,{width+edge*1.52f,edge*.73f,.037f},{.58f,.67f,.70f,1},yaw);
    }
    const float standOff=type==CitySignType::Rooftop?.042f:.021f;
    const auto face=center+normal*(depth*.50f+standOff);
    atlasSignFace(a,atlas,cell,type,face,normal,width,height);
    if (type==CitySignType::Rooftop || type==CitySignType::Blade || cell%3u==0) {
        // Turn illuminated end caps out toward approaching traffic. The
        // narrow return is visible even when the face is edge-on.
        for (float side:{-1.f,1.f}) {
            const auto end=center+right*(side*(width*.50f+edge*.60f));
            a.cube(neon(cell),end,{edge*1.14f,height*.91f,depth+.045f},{},yaw);
        }
    }
    if (bothSides) atlasSignFace(a,atlas,cell,type,center-normal*(depth*.50f+standOff),normal*-1.f,width,height);
    a.art.signs.push_back({face,normal,width,height,type,cell});
    if (type!=CitySignType::Rooftop) return;
    for (float side:{-1.f,1.f}) {
        const auto end=center+right*(side*(width*.50f+edge*.50f));
        for (float y:{-.406f,.406f})
            a.cube(CastIron,end+V3{0,y*height,0}+normal*(depth*.50f+.009f),{.057f,.062f,.021f},{},yaw);
    }
}

void plazaDisplay(Art& a,V3 center,V3 normal,float width,unsigned campaign,bool station) {
    // Suspended lightboxes in the station, two readable faces in the square.
    const V3 up{0,1,0};
    const auto right=rf::cross(up,normal);
    const float yaw=std::atan2(normal.x,normal.z),height=width*.50f;
    const Color metal{.64f,.67f,.65f,1};
    a.cube(SignHousing,center,{width+.16f,height+.16f,.24f},metal,yaw);
    atlasSignFace(a,billboardAtlas,campaign,CitySignType::Shelter,center+normal*.176f,normal,width,height);
    if (!station) atlasSignFace(a,billboardAtlas,campaign,CitySignType::Shelter,center-normal*.176f,normal*-1.f,width,height);
    for (float side:{-1.f,1.f}) {
        const auto post=center+right*(side*(width*.5f+.09f));
        a.cube(ChampagneAlloy,post,{.075f,height+.23f,.27f},metal,yaw);
        if (!station) a.cube(BridgeSteel,post-up*(height*.5f+.58f),{.13f,1.3f,.21f},metal,yaw);
    }
    const auto strip=center-up*(height*.5f+.11f);
    a.cube(CoolDiffuser,strip,{width*.91f,.062f,.13f},{},yaw);
    if (!station) a.obstacle(center-up*.57f,{width+.28f,height+1.23f,.32f},yaw);
    auto spill=gfx::spotLightLumens(strip-up*.07f,rf::normalized(normal*.36f-up),station?510.f:240.f,
        station?9.f:5.f,.51f,1.08f,gfx::lightColorTemperature(5000.f));
    spill.stableDirectLighting=true;
    a.art.plazaLights.push_back(unsigned(a.art.lights.size()));
    a.art.lights.push_back(spill);
    a.art.plazaScreens.push_back({center,normal,station});
}

void rooftopAdvertisement(Art& a,float width,float depth,float roof,unsigned campaign) {
    const float w=std::clamp(width*.68f,5.8f,9.25f),h=w*.5f;
    const float z=depth*.50f-.48f,y=roof+.71f+h*.50f;
    const Color steel{.69f,.71f,.73f,1},housing{.45f,.53f,.56f,1};
    const V3 front{0,0,1};
    ledCabinet(a,adAtlas,campaign,CitySignType::Rooftop,{0,y,z},front,w,h,.236f);
    for (float x:{-w*.35f,w*.35f}) {
        a.cube(SignHousing,{x,roof+.116f,z-.30f},{.59f,.13f,.71f},housing);
        a.cube(SignHousing,{x,roof+.122f,z-1.49f},{.51f,.13f,.57f},housing);
        a.beam(BridgeSteel,{x,roof+.13f,z-.21f},{x,y+h*.43f,z-.205f},.124f,.149f,steel);
        a.beam(BridgeSteel,{x,roof+.19f,z-1.44f},{x,y+h*.22f,z-.24f},.107f,.107f,steel);
        a.cube(SignHousing,{x,y-.17f,z-.232f},{.431f,.504f,.186f},housing);
    }
    a.beam(SignHousing,{-w*.41f,y-h*.40f,z-.17f},{w*.41f,y-h*.40f,z-.17f},.095f,.11f,housing);

}

} // namespace relay::scenery
