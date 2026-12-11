#include "facilities.hpp"
#include "roads.hpp"
#include "props.hpp"
#include "architecture.hpp"

#include <cstdio>

namespace relay::scenery {

void orchardPitBuilding(Art& a,float width,float depth,bool detail) {
    constexpr Color cream{.92f,.91f,.84f,1},steel{.68f,.78f,.80f,1},jade{.30f,.77f,.64f,1};
    constexpr unsigned bays=8;
    const float front=depth*.5f,spacing=width/bays;
    if (detail) {
        for (unsigned bay=0;bay<bays;++bay) {
            const float x=(float(bay)+.5f)*spacing-width*.5f;
            for (int slat=0;slat<10;++slat) {
                const float y=.47f+.242f*float(slat);
                a.cube(CorrugatedMetal,{x,y,front-.13f},{spacing-.83f,.041f,.045f},steel);
            }
            const char number=char('1'+bay);
            lettering(a,White,std::string_view(&number,1),{x,3.27f,front+.255f},{1,0,0},{0,1,0},.10f,cream);
            a.cube(NeutralDiffuser,{x,3.05f,front+.32f},{2.40f,.068f,.177f},cream);
        }
        for (float x=-width*.22f;x<width*.22f;x+=2.84f)
            a.cube(AnodizedTrim,{x,5.32f,front-1.15f},{.085f,1.56f,.11f},steel);
        for (float x:{-width*.40f,width*.40f}) {
            a.cube(BridgeSteel,{x,1.8f,front+.33f},{1.03f,.87f,.18f},jade);
            a.cube(White,{x,1.8f,front+.428f},{.66f,.10f,.012f},cream);
        }
        return;
    }
    a.cube(Cement,{0,-1.03f,0},{width+.35f,2.08f,depth+.48f},cream);
    a.cube(Stucco,{0,1.76f,-.25f},{width,3.62f,depth-.42f},cream);
    a.obstacle({0,1.30f,-.13f},{width,4.77f,depth-.20f});
    for (unsigned bay=0;bay<bays;++bay) {
        const float x=(float(bay)+.5f)*spacing-width*.5f;
        a.cube(Charcoal,{x,1.56f,front-.149f},{spacing-.56f,2.93f,.26f},steel);
        a.cube(CorrugatedMetal,{x,1.53f,front+.005f},{spacing-.88f,2.73f,.052f},steel);
        a.cube(Stucco,{x-spacing*.50f,1.60f,front+.06f},{.41f,3.26f,.61f},cream);
        a.cube(BridgeSteel,{x,3.28f,front+.194f},{spacing-.75f,.42f,.087f},jade);
    }
    a.cube(Roof,{0,3.78f,.41f},{width+.72f,.34f,depth+1.28f},steel);
    a.cube(BridgeSteel,{0,3.81f,front+1.000f},{width+.79f,.29f,.19f},jade);
    a.cube(Stucco,{0,5.04f,-.48f},{width*.48f,2.56f,depth-2.19f},cream);
    a.cube(CurtainGlass,{0,5.30f,front-1.35f},{width*.44f,1.62f,.10f},steel);
    a.cube(Charcoal,{0,5.29f,front-1.46f},{width*.44f,1.73f,.096f},steel);
    a.cube(AnodizedTrim,{0,4.47f,front-1.17f},{width*.46f,.17f,.37f},steel);
    a.cube(Roof,{0,6.39f,-.20f},{width*.51f,.27f,depth-1.04f},steel);
    a.cube(BridgeSteel,{0,6.26f,front-1.07f},{width*.52f,.64f,.19f},jade);
    lettering(a,White,"ORCHARD RUN",{0,6.25f,front-.961f},{1,0,0},{0,1,0},.104f,cream);
}

void orchardGrandstand(Art& a,float width,float depth,bool detail) {
    constexpr Color zinc{.80f,.84f,.83f,1},teal{.29f,.72f,.64f,1},ochre{.95f,.66f,.28f,1};
    const float front=depth*.5f;
    constexpr unsigned rows=8;
    if (detail) {
        const float bay=width/4.f;
        for (unsigned row=0;row<rows;++row) {
            const float y=.60f+.44f*float(row),z=front-.74f-.86f*float(row);
            for (unsigned section=0;section<4;++section) {
                const float middle=(float(section)+.5f)*bay-width*.5f;
                const auto tone=section==1 || section==2?teal:ochre;
                a.cube(BridgeSteel,{middle,y+.205f,z},{bay-1.58f,.083f,.34f},tone);
                a.cube(BridgeSteel,{middle,y+.318f,z-.19f},{bay-1.58f,.249f,.068f},tone);
                a.cube(AnodizedTrim,{middle-bay*.5f,y+.009f,z+.24f},{1.13f,.030f,.075f},zinc);
            }
        }
        for (float x:{-width*.49f,-width*.25f,0.f,width*.25f,width*.49f}) {
            a.beam(WeatheredMetal,{x,.99f,front-.27f},{x,4.09f,front-6.27f},.071f,.070f,zinc);
            for (unsigned rail=0;rail<4;++rail) {
                const float y=.51f+.88f*float(rail),z=front-.34f-1.72f*float(rail);
                a.beam(WeatheredMetal,{x,y,z},{x,y+.89f,z},.053f,.054f,zinc);
            }
        }
        return;
    }
    a.cube(Cement,{0,-.93f,0},{width+.34f,1.97f,depth+.45f},zinc);
    for (unsigned row=0;row<rows;++row) {
        const float y=.56f+.44f*float(row),z=front-.46f-.86f*float(row);
        a.cube(Cement,{0,(y-.01f)*.5f,z},{width,y+.08f,.878f},zinc);
        a.cube(AnodizedTrim,{0,y-.023f,z+.417f},{width,.071f,.046f},zinc);
    }
    a.obstacle({0,1.70f,-.25f},{width,3.45f,depth-.70f});
    a.cube(Roof,{0,5.68f,-.017f},{width+1.32f,.194f,depth+1.47f},zinc);
    a.cube(BridgeSteel,{0,5.63f,front+.75f},{width+1.40f,.24f,.13f},teal);
    for (float x:{-width*.47f,-width*.235f,0.f,width*.235f,width*.47f}) {
        const V3 back{x,5.53f,-front+.42f},nose{x,5.52f,front+.70f};
        a.beam(BridgeSteel,{x,.02f,-front+.44f},back,.242f,.251f,teal);
        a.beam(BridgeSteel,back,nose,.202f,.159f,teal);
        a.beam(BridgeSteel,back-V3{0,1.39f,0},nose,.148f,.139f,teal);
    }
    lettering(a,White,"ORCHARD GRANDSTAND",{0,5.64f,front+.826f},{1,0,0},{0,1,0},.066f,zinc);
}

void orchardCircuit(Art& a,const CityLayout& city,const Track& track) {
    constexpr Color teal{.23f,.72f,.61f,1},sand{.97f,.74f,.38f,1},chalk{.88f,.90f,.87f,1};
    constexpr Color zinc{.65f,.73f,.74f,1},concrete{.93f,.91f,.85f,1};
    const V3 up{0,1,0};
    // One filtered mesh texture is shared by all fence panels and disappears naturally at distance.
    constexpr int edge=96;
    std::array<unsigned char,edge*edge*4> pixels{};
    for (int y=0;y<edge;++y) for (int x=0;x<edge;++x) {
        const auto interval=[](int p) {return std::min(p%edge,(edge-p%edge)%edge);};
        const auto i=4u*unsigned(y*edge+x);
        pixels[i]=pixels[i+1]=pixels[i+2]=255;
        pixels[i+3]=std::min(interval(x+y),interval(x-y+edge))<=4?255:0;
    }
    auto& fence=a.finish[Fence];
    fence.albedoTexture=a.uploadToRenderer([&](auto& renderer) {
        return renderer.createTexture(edge,edge,pixels);
    });
    fence.alphaMode=gfx::AlphaMode::Mask;
    fence.alphaCutoff=.43f;
    fence.temporalReactive=true;

    for (const auto* street:{&city.streetBetween(182,183),&city.streetBetween(183,184)}) {
        const bool paddock=street->circuit==CircuitSection::PaddockStraight;
        const auto point=[&](float along,float offset,float lift=0.f) {
            auto p=street->at(along,offset);
            p.y=a.pavingGrid.elevation(city,p)+lift;
            return p;
        };
        const auto ribbon=[&](Finish finish,float start,float end,float near,float far,Color color,float lift) {
            auto& mesh=a.bucket[finish];
            const auto vertex=[&](float s,float x) {return surfaceVertex(point(s,x,lift),color,.83f);};
            const int steps=std::max(1,int(std::ceil((end-start)/.68f)));
            const int lanes=std::max(1,int(std::ceil(std::abs(far-near)/1.05f)));
            for (int i=0;i<steps;++i) {
                const float s=rf::mix(start,end,float(i)/steps),t=rf::mix(start,end,float(i+1)/steps);
                for (int j=0;j<lanes;++j) {
                    const float left=rf::mix(near,far,float(j)/lanes),right=rf::mix(near,far,float(j+1)/lanes);
                    mesh.smoothQuad(vertex(s,left),vertex(t,left),vertex(t,right),vertex(s,right));
                }
            }
        };
        const float finish=paddock?street->project(track.at(0.f).position).along:0.f;
        const float stripStart=paddock?54.f:37.f,stripEnd=street->length-(paddock?48.f:37.f);
        for (float side:{-1.f,1.f}) {
            const float width=street->halfWidth;
            ribbon(RoadPaint,stripStart,stripEnd,side*(width-.228f),side*(width-.081f),chalk,.043f);
            if (!paddock) {
                for (float s=stripStart;s<stripEnd;s+=1.35f) {
                    const float distance=std::min(s+1.35f,stripEnd);
                    const auto paint=(int((s-stripStart)/1.35f+.05f)%2)?teal:chalk;
                    constexpr std::array ledges{.012f,.25f,.51f,.74f,CityStreet::circuitKerbWidth};
                    for (unsigned i=1;i<ledges.size();++i) {
                        const auto color=colored(paint,1.f-.09f*float(i-1u));
                        ribbon(RoadPaint,s,distance,side*(width+ledges[i-1]),side*(width+ledges[i]),color,.052f);
                    }
                }
                ribbon(RoadPaint,stripStart+3.f,stripEnd-3.f,side*(width+1.22f),side*(width+1.62f),teal,.039f);
                ribbon(RoadPaint,stripStart+6.f,stripEnd-6.f,side*(width+1.80f),side*(width+2.16f),sand,.039f);
            }
        }
        if (paddock) {
            for (float side:{-1.f,1.f}) {
                for (unsigned row=0;row<4;++row) {
                    const float s=finish-8.f-float(row)*8.f,x=side*2.17f;
                    ribbon(RoadPaint,s+2.08f,s+2.21f,x-1.02f,x+1.02f,chalk,paintLift);
                    for (float rail:{-1.f,1.f})
                        ribbon(RoadPaint,s-1.27f,s+2.08f,x+rail*.94f,x+rail*1.03f,chalk,paintLift);
                }
            }
            const float across=(street->halfWidth-.25f)*2.f/24.f;
            for (unsigned column=0;column<24;++column) {
                const float x=(float(column)-12.f)*across;
                for (unsigned row=0;row<2;++row) {
                    const float s=finish+(float(row)-1.f)*across;
                    if ((row+column)%2u)
                        ribbon(RoadPaint,s,s+across,x,x+across,chalk,paintLift);
                }
            }
            ribbon(RoadPaint,86.f,198.f,street->halfWidth+7.04f,street->halfWidth+7.18f,sand,.041f);
            for (unsigned bay=0;bay<8;++bay) {
                const float s=145.f+(float(bay)-3.5f)*8.25f;
                ribbon(RoadPaint,s,s+.109f,street->halfWidth+8.05f,street->halfWidth+11.92f,chalk,.038f);
            }
        }
        a.flush();
        for (float side:{-1.f,1.f}) {
            const float offset=side*(street->halfWidth+(paddock && side>0?2.95f:paddock?5.63f:5.12f));
            const float from=paddock?83.f:45.f,to=paddock?(side>0?200.f:161.f):street->length-43.f;
            const int bays=std::max(1,int(std::ceil((to-from)/4.8f)));
            const auto buildPanel=[&](float s,float t,int number) {
                const auto p=point(s,offset),q=point(t,offset);
                const auto tangent=rf::normalized(V3{q.x-p.x,0.f,q.z-p.z});
                const V3 front=rf::cross(up,tangent)*side;
                const auto center=(p+q)*.5f;
                const float width=rf::flatDistance(p,q);
                const float yaw=std::atan2(tangent.x,tangent.z);
                const auto wall=[&](Finish finish,float low,float high,float offset,V3 normal,Color color) {
                    const auto a0=p+front*offset,b0=q+front*offset;
                    a.bucket[finish].quad(a0+up*low,b0+up*low,b0+up*high,a0+up*high,color,normal);
                };
                wall(Cement,-.17f,.73f,.229f,front,concrete);
                wall(Cement,-.17f,.73f,-.229f,front*-1.f,concrete);
                a.bucket[FoundryStone].quad(p+up*.73f+front*.229f,q+up*.73f+front*.229f,
                    q+up*.73f-front*.229f,p+up*.73f-front*.229f,concrete,up);
                const std::pair<V3,V3> panelEnds[]={{p,tangent*-1.f},{q,tangent}};
                for (const auto& [endpoint,normal]:panelEnds)
                    a.bucket[Cement].quad(endpoint-up*.17f-front*.229f,endpoint-up*.17f+front*.229f,
                        endpoint+up*.73f+front*.229f,endpoint+up*.73f-front*.229f,concrete,normal);
                wall(BridgeSteel,.31f,.55f,.236f,front,number%5?teal:concrete);
                a.obstacle(center+up*.32f,{.49f,.93f,width+.10f},yaw);
                const auto mast=p+up*2.75f,top=q+up*2.75f;
                a.beam(WeatheredMetal,p+up*.63f,mast,.079f,.079f,zinc);
                a.beam(WeatheredMetal,mast,top,.047f,.047f,zinc);
                a.beam(WeatheredMetal,p+up*1.03f,q+up*1.03f,.038f,.038f,zinc);
                constexpr V3 out{0,0,0};
                const float tiles=width/.26f;
                a.bucket[Fence].smoothQuad({p+up*.79f,out,zinc,0,0},{q+up*.79f,out,zinc,tiles,0},
                    {top,out,zinc,tiles,7.54f},{mast,out,zinc,0,7.54f});
            };
            for (int bay=0;bay<bays;++bay) {
                const float s=rf::mix(from,to,float(bay)/bays),t=rf::mix(from,to,float(bay+1)/bays);
                if (!paddock && side>0 && (bay<3 || bay>=bays-2)) continue;
                if (city.roadClearance(point((s+t)*.5f,offset))<2.55f) continue;
                constexpr float gateStart=orchardGrandstandAccess-.81f;
                constexpr float gateEnd=orchardGrandstandAccess+.81f;
                if (paddock && side<0.f && s<gateEnd && t>gateStart) {
                    if (s<gateStart-.06f) buildPanel(s,gateStart,bay);
                    if (t>gateEnd+.06f) buildPanel(gateEnd,t,bay);
                } else {
                    buildPanel(s,t,bay);
                }
            }
        }
        a.flush();
        if (paddock) {
            const auto direction=street->heading(finish,true)*-1.f;
            const auto right=rf::cross(up,direction);
            const float yaw=std::atan2(direction.x,direction.z);
            const float height=point(finish,0.f).y+5.48f;
            const auto first=point(finish,-street->halfWidth-5.63f),last=point(finish,street->halfWidth+2.95f);
            const V3 left{first.x,height,first.z},rightEnd{last.x,height,last.z};
            const float span=rf::flatDistance(left,rightEnd);
            const std::pair<V3,V3> uprights[]={{first,left},{last,rightEnd}};
            for (const auto& [base,head]:uprights) {
                a.cube(Cement,base+up*.28f,{.70f,.68f,.72f},concrete,yaw);
                a.beam(BridgeSteel,base+up*.34f,head+up*.61f,.232f,.225f,zinc);
                a.obstacle(base+up*((height-base.y+.61f)*.5f),{.47f,height-base.y+.61f,.51f},yaw);
            }
            a.beam(WeatheredMetal,left+up*.38f,rightEnd+up*.38f,.201f,.213f,zinc);
            a.beam(WeatheredMetal,left-up*.15f,rightEnd-up*.15f,.203f,.221f,zinc);
            for (int panel=0;panel<12;++panel) {
                const auto a0=rf::mix(left,rightEnd,float(panel)/12.f),b0=rf::mix(left,rightEnd,float(panel+1)/12.f);
                const float sign=panel%2?.25f:-.25f;
                a.beam(WeatheredMetal,a0+up*sign,b0-up*sign,.063f,.065f,zinc);
            }
            const V3 center=(left+rightEnd)*.5f;
            a.cube(BridgeSteel,center+up*.155f,{span*.61f,.743f,.249f},teal,yaw);
            lettering(a,White,"ORCHARD RUN",center+up*.18f+direction*.149f,right,up,.090f,chalk);
            for (float lamp:{-1.46f,-.73f,0.f,.73f,1.46f})
                a.cube(SignHousing,center-up*.39f+right*lamp,{.42f,.31f,.29f},{.36f,.38f,.36f,1},yaw);

            const auto brakeBoards=[&](float s,std::string_view number) {
                const float offset=-street->halfWidth-6.12f;
                const auto base=point(s,offset),at=base+up*1.66f;
                const auto direction=street->heading(s,true)*-1.f;
                const auto right=rf::cross(up,direction);
                const float yaw=std::atan2(direction.x,direction.z);
                a.cube(WeatheredMetal,base+up*.82f,{.09f,1.65f,.09f},zinc,yaw);
                a.cube(White,at,{.91f,.51f,.070f},concrete,yaw);
                lettering(a,Charcoal,number,at+direction*.038f,right,up,.053f,{.22f,.22f,.23f,1});
            };
            brakeBoards(street->length-100.f,"100");
            brakeBoards(street->length-50.f,"50");
            a.flush();
        }
    }
}

} // namespace relay::scenery
