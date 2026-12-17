#include "waterfront.hpp"
#include "coastal_landscape.hpp"
#include "props.hpp"
#include "vegetation.hpp"
#include "roads.hpp"
#include "signs.hpp"

#include <cstdio>

namespace relay::scenery {

void promenadePaving(Art& a,Finish material,gfx::Vertex p,gfx::Vertex q,gfx::Vertex r,gfx::Vertex s) {
    a.bucket[material].smoothQuad(p,q,r,s);
    a.art.promenade.addQuad(p.p,q.p,r.p,s.p);
}

void lifebuoy(Art& a,V3 center,V3 inward) {
    const V3 up{0,1,0},right=rf::cross(up,inward);
    const float yaw=std::atan2(inward.x,inward.z);
    a.cube(Steel,center-inward*.045f,{.25f,.43f,.031f},{.66f,.72f,.74f,1},yaw);
    a.cube(Charcoal,center+up*.294f,{.50f,.110f,.050f},{.64f,.64f,.59f,1},yaw);
    lettering(a,White,"RESCUE",center+up*.295f+inward*.036f,right,up,.011f,{.93f,.92f,.82f,1});
    for (int quarter=0;quarter<4;++quarter) {
        const float start=float(quarter)*rf::pi*.5f;
        const auto arc=[&](float begin,float end,Finish slot,Color tint) {
            std::array<V3,8> curve;
            for (unsigned point=0;point<curve.size();++point) {
                const float angle=start+rf::mix(begin,end,float(point)/float(curve.size()-1))*rf::pi*.5f;
                curve[point]=center+right*(.212f*std::cos(angle))+up*(.212f*std::sin(angle));
            }
            a.pipe(slot,curve,.043f,tint);
        };
        arc(0.f,.76f,Vermilion,{1.1f,1.f,.83f,1});
        arc(.76f,1.f,White,{.93f,.87f,.69f,1});
    }
    for (float sign:{-1.f,1.f})
        a.beam(WeatheredMetal,center+right*(sign*.092f)-inward*.063f+up*.073f,
            center+right*(sign*.158f)-inward*.018f-up*.158f,.019f,.026f);
}

void floatingLanding(Art& a,V3 pier,V3 wall,V3 along,V3 land,Color metal,Color wood) {
    const V3 up{0,1,0};
    const float yaw=std::atan2(land.x,land.z);
    const auto at=[&](float x,float y,float z) { return pier+along*x+up*y+land*z; };
    constexpr Color floatCoat{.64f,.70f,.68f,1},rubber{.71f,.75f,.78f,1};
    for (float floatSide:{-.93f,.93f}) {
        a.rounded(Charcoal,at(0,-.253f,floatSide),{3.73f,.43f,.51f},floatCoat,yaw);
        a.cube(WeatheredMetal,at(0,-.023f,floatSide),{3.71f,.16f,.29f},metal,yaw);
    }
    for (int plank=-6;plank<=6;++plank) {
        const float shade=.89f+float((plank+6)%5)*.045f;
        a.cube(Boardwalk,at(float(plank)*.28f,.033f,0),{.273f,.11f,2.74f},colored(wood,shade),yaw);
    }
    for (float edge:{-1.36f,1.36f})
        a.beam(WeatheredMetal,at(-1.84f,.010f,edge),at(1.84f,.010f,edge),.074f,.18f,metal);
    for (float x:{-1.52f,.0f,1.52f}) {
        a.rounded(Rubber,at(x,-.067f,-1.43f),{.24f,.47f,.16f},rubber,yaw);
        a.cube(WeatheredMetal,at(x,.107f,-1.46f),{.16f,.043f,.12f},metal,yaw);
    }
    for (float x:{-1.48f,1.48f}) {
        const auto guide=at(x,0,-1.15f);
        a.cyl(CastIron,guide-up*.20f,{.181f,1.96f,.181f},metal);
        a.cyl(FoundryStone,guide+up*.799f,{.215f,.079f,.215f},{.88f,.91f,.84f,1});
        a.cyl(Vermilion,guide+up*.726f,{.184f,.105f,.184f},{.96f,.77f,.61f,1});
        a.rounded(Steel,guide+up*.204f,{.29f,.081f,.28f},metal,yaw);
        a.beam(Steel,guide+up*.197f+land*.16f,guide+land*.42f,.075f,.068f,metal);

        const auto cleat=at(x,.098f,.87f);
        a.rounded(WeatheredMetal,cleat,{.30f,.034f,.127f},metal,yaw);
        for (float foot:{-.075f,.075f})
            a.beam(CastIron,cleat+along*foot,cleat+along*foot+up*.111f,.060f,.043f,metal);
        a.beam(CastIron,cleat-along*.153f+up*.126f,cleat+along*.153f+up*.126f,.057f,.050f,metal);
    }
    const auto rampEnd=at(0,.102f,1.07f);
    a.beam(WeatheredMetal,wall+land*.38f,wall,.98f,.135f,metal);
    a.bucket[CastIron].quad(wall-along*.405f,rampEnd-along*.405f,
        rampEnd+along*.405f,wall+along*.405f,{.66f,.70f,.69f,1},up);
    for (float offset:{-.431f,.431f}) {
        const auto start=wall+along*offset,end=rampEnd+along*offset;
        a.beam(WeatheredMetal,start,end,.092f,.146f,metal);
        for (const V3 p:{start,rf::mix(start,end,.5f),end})
            a.beam(Steel,p,p+up*.83f,.045f,.043f,metal);
        a.beam(MarineSteel,start+up*.82f,end+up*.82f,.055f,.047f,metal);
    }
    for (float mix:{.07f,.22f,.37f,.52f,.67f,.82f,.97f}) {
        const auto step=rf::mix(wall,rampEnd,mix)+up*.017f;
        a.beam(Steel,step-along*.388f,step+along*.388f,.026f,.026f,{.66f,.72f,.72f,1});
    }
}

void riverPromenade(Art& a,const CityLayout& city,const Parcels& lots) {
    const auto& river=city.river();
    constexpr float deckEdge=-.32f,deckBack=6.60f;
    const Color stone{.72f,.76f,.75f,1}, paving{.82f,.82f,.78f,1},
        metal{.58f,.69f,.70f,1}, oak{.78f,.65f,.46f,1}, green{.60f,.76f,.52f,1};
    const auto lightColor=gfx::lightColorTemperature(3380.f);
    struct Bank {
        V3 rim,along,land;
        float height, station;
        V3 at(float across,float lift=0.f) const { return rim+land*across+V3{0,height+lift,0}; }
        gfx::Vertex tile(float across,float lift,Color shade) const {
            return {at(across,lift),{0,1,0},shade,station*.48f,across*.48f};
        }
    };
    for (float sign:{-1.f,1.f}) {
        std::vector<Bank> bank;
        bank.reserve(river.size());
        for (std::size_t i=0;i<river.size();++i) {
            const auto direction=rf::normalized(river[std::min(i+1,river.size()-1)].position-river[i?i-1:0].position);
            const V3 land=river[i].bankNormal*sign;
            V3 rim=city.riverBank(i,sign);
            rim.y=0;
            const auto back=rim+land*(deckBack+.35f);
            const float deck=std::max(CityLayout::waterLevel+1.14f,city.landElevation(back.x,back.z)+.078f);
            const float distance=bank.empty()?0.f:bank.back().station+rf::flatDistance(bank.back().rim,rim);
            bank.push_back({rim,direction,land,deck,distance});
        }
        const auto allowed=[&](V3 p) {
            return city.roadClearance(p)>1.10f && !city.occupiesService(p,2.f);
        };
        std::vector<bool> open(bank.size()-1);
        for (std::size_t i=0;i<open.size();++i) {
            const auto& s=bank[i];
            const auto& t=bank[i+1];
            const V3 nearStreet=rf::mix(s.at(deckBack),t.at(deckBack),.5f);
            const auto zoning=city.landUse(nearStreet);
            if ((zoning!=LandUse::City && zoning!=LandUse::Civic) || city.roadClearance(nearStreet)>67.f)
                continue;
            open[i]=true;
            for (float across:{-1.8f,2.6f,deckBack+.8f}) {
                const auto start=s.at(across),finish=t.at(across);
                for (float fraction:{0.f,.25f,.5f,.75f,1.f}) {
                    const V3 position=rf::mix(start,finish,fraction);
                    if (!allowed(position)) open[i]=false;
                }
            }
        }
        unsigned roomIndex=0;
        for (std::size_t begin=0;begin<open.size();) {
            if (!open[begin]) { ++begin; continue; }
            const auto end=std::size_t(std::find(open.begin()+begin,open.end(),false)-open.begin());
            if (end-begin<3) { begin=end; continue; }
            for (std::size_t i=begin;i<end;++i) {
                const Bank& s=bank[i];
                const Bank& t=bank[i+1];
                const auto n=i-begin;
                const V3 along=rf::normalized(t.rim-s.rim);
                const V3 land=rf::normalized(s.land+t.land),waterward=land*-1.f;
                const float yaw=std::atan2(land.x,land.z);
                const auto at=[&](float across,float y=0.f) { return rf::mix(s.at(across,y),t.at(across,y),.5f); };
                const auto ribbon=[&](Finish material,float inset,float outset,float y,Color tone) {
                    promenadePaving(a,material,s.tile(inset,y,tone),t.tile(inset,y,tone),
                        t.tile(outset,y,tone),s.tile(outset,y,tone));
                };
                a.art.riverWalkMetres+=rf::flatDistance(s.rim,t.rim);
                ribbon(PromenadeSetts,deckEdge,.56f,0.f,stone);
                ribbon(PromenadeFlags,.56f,4.96f,0.f,paving);
                ribbon(TactilePaving,4.96f,5.40f,0.f,{.57f,.64f,.57f,1});
                ribbon(PromenadeSetts,5.40f,deckBack,0.f,stone);

                const V3 faceStart=s.at(deckEdge,-.046f),faceEnd=t.at(deckEdge,-.046f);
                const auto masonry=[&](const Bank& bank,V3 point,float height,Color tint) {
                    point.y=height;
                    return gfx::Vertex{point,bank.land*-1.f,tint,bank.station,height-CityLayout::waterLevel};
                };
                const auto face=[&](float start,float finish,Color tint) {
                    return std::array{masonry(s,faceStart,start,tint),masonry(t,faceEnd,finish,tint)};
                };
                const auto course=[&](float height,Color tint) { return face(height,height,tint); };
                const std::array wall{
                    course(CityLayout::waterLevel-.40f,{.39f,.48f,.44f,1}),
                    course(CityLayout::waterLevel+.19f,{.51f,.60f,.53f,1}),
                    course(CityLayout::waterLevel+.67f,{.76f,.76f,.66f,1}),
                    face(faceStart.y,faceEnd.y,{.94f,.94f,.88f,1})};
                for (std::size_t row=1;row<wall.size();++row) {
                    const auto& low=wall[row-1u];
                    const auto& high=wall[row];
                    a.bucket[TidalGranite].smoothQuad(low[0],low[1],high[1],high[0]);
                }
                a.beam(Cement,faceStart,faceEnd,.32f,.17f,stone);
                const auto span=rf::flatDistance(faceStart,faceEnd);
                if (span>4.5f && n%5u==2u) {
                    const V3 gauge=rf::mix(faceStart,faceEnd,.5f)+waterward*.036f;
                    const auto atLevel=[&](float height) {
                        return V3{gauge.x,CityLayout::waterLevel+height,gauge.z};
                    };
                    // Set this tide staff into the water-facing wall. The scaled bars stop under its coping.
                    const float staffTop=std::min(.90f,gauge.y-CityLayout::waterLevel-.10f);
                    const auto staff=atLevel((staffTop-.25f)*.5f);
                    a.cube(AnodizedTrim,staff,{.274f,staffTop+.25f,.052f},metal,yaw);
                    for (int tick=0;tick<6;++tick) {
                        const float height=rf::mix(-.17f,staffTop-.058f,float(tick)/5.f);
                        const auto marker=atLevel(height)+waterward*.033f;
                        a.cube(tick%2?Vermilion:White,marker,{tick%2?.164f:.215f,.048f,.018f},
                            {.85f,.88f,.76f,1},yaw);
                    }
                    const auto lamp=atLevel(staffTop+.025f)+waterward*.058f;
                    a.rounded(MarineSteel,lamp,{.37f,.087f,.131f},metal,yaw);
                    a.cube(Glow,lamp+waterward*.068f-V3{0,.027f,0},{.252f,.035f,.023f},
                        {.34f,.78f,.93f,1},yaw);
                    auto wash=stripLight(lamp+waterward*.155f-V3{0,.044f,0},waterward*.32f+V3{0,-1,0},
                        along*.13f,.043f,87.f,5.6f,.37f,.87f,{.42f,.80f,.94f,1});
                    wash.contactShadowReach=0.f;
                    wash.stableDirectLighting=true;
                    a.art.lights.push_back(wash);
                }
                constexpr float apron=deckBack+1.8f;
                if (allowed(s.at(apron)) && allowed(at(apron)) && allowed(t.at(apron))) {
                    auto start=s.at(apron),end=t.at(apron);
                    start.y=a.pavingGrid.elevation(city,start)+.012f;
                    end.y=a.pavingGrid.elevation(city,end)+.012f;
                    auto outerStart=s.tile(apron,0.f,stone),outerEnd=t.tile(apron,0.f,stone);
                    outerStart.p=start;
                    outerEnd.p=end;
                    promenadePaving(a,PromenadeSetts,s.tile(deckBack,0.f,stone),t.tile(deckBack,0.f,stone),outerEnd,outerStart);
                }
                const V3 p=at(4.92f,.032f);
                a.beam(FoundryStone,p-along*.13f-land*.44f,p+along*.13f+land*.44f,.039f,.032f,metal);

                const bool terraces=n%10u==4u || n%10u==5u;
                if (terraces) {
                    constexpr std::array levels{.10f,.37f,.64f};
                    for (unsigned step=0;step<levels.size();++step) {
                        const float inner=deckEdge-.54f*float(step),outer=inner-.54f;
                        const float lower=-levels[step];
                        ribbon(step==0?PromenadeSetts:Timber,outer,inner,lower,step==0?stone:oak);
                        const float below=step+1==levels.size()?-.98f:-levels[step+1];
                        a.bucket[Cement].quad(s.at(outer,below),t.at(outer,below),
                            t.at(outer,lower),s.at(outer,lower),stone,waterward);
                    }
                }
                const V3 railStart=s.at(deckEdge+.36f),railEnd=t.at(deckEdge+.36f);
                const int bays=std::max(1,int(std::ceil(rf::flatDistance(railStart,railEnd)/2.70f)));
                a.beam(FoundryStone,railStart+V3{0,.16f,0},railEnd+V3{0,.16f,0},.43f,.32f,stone);
                for (float height:{.50f,.81f,1.16f})
                    a.beam(height>1.1f?Timber:Steel,railStart+V3{0,height,0},railEnd+V3{0,height,0},
                        height>1.1f?.113f:.052f,height>1.1f?.082f:.046f,height>1.1f?oak:metal);
                for (int post=0;post<bays;++post) {
                    const V3 foot=rf::mix(railStart,railEnd,float(post)/float(bays));
                    const V3 next=rf::mix(railStart,railEnd,float(post+1)/float(bays));
                    a.cube(CastIron,foot+V3{0,.72f,0},{.091f,.94f,.093f},metal,yaw);
                    a.cube(WeatheredMetal,foot+V3{0,.338f,0},{.20f,.058f,.20f},metal,yaw);
                    guardCollision(a,foot,next,.40f,1.18f);
                }
                if (i+1==end) a.cube(CastIron,railEnd+V3{0,.72f,0},{.091f,.94f,.093f},metal,yaw);

                if (n%3u==1u) {
                    const auto lamp=at(.90f);
                    a.flush();
                    const auto appearance=a.roadsideProp(lamp+V3{0,.35f,0},{.166f,.70f,.187f},yaw,
                        RoadsideKind::StreetLight);
                    a.rounded(CastIron,lamp+V3{0,.35f,0},{.165f,.70f,.185f},metal,yaw);
                    a.cube(WarmDiffuser,lamp-land*.097f+V3{0,.58f,0},{.115f,.073f,.024f},{.92f,.87f,.68f,1},yaw);
                    a.roadsideLight(stripLight(lamp-land*.12f+V3{0,.54f,0},waterward*.5f+V3{0,-.91f,0},along*.052f,
                        .062f,184.f,6.8f,.43f,1.09f,lightColor),appearance);
                    a.flushRoadside(appearance);
                }
                if (n%4u==1u) {
                    const auto bench=at(5.59f,.024f);
                    roadsideBench(a,bench,yaw,oak);
                    const auto planter=bench+along*1.96f;
                    a.rounded(FoundryStone,planter+V3{0,.19f,0},{1.22f,.40f,.85f},stone,yaw);
                    a.obstacle(planter+V3{0,.19f,0},{1.22f,.40f,.85f},yaw);
                    a.cube(BankGrass,planter+V3{0,.397f,0},{1.06f,.042f,.70f},green,yaw);
                    foliageCluster(a,planter+V3{0,.56f,0},.39f,unsigned(i*3613+17),green);
                    for (const float border:{-.27f,.27f})
                        plantedFlowers(a,planter+land*border+V3{0,.417f,0},along,.94f,.10f,
                            unsigned(i*1283)+unsigned(border>0.f),9);
                }
                if (n%10u==3u) {
                    const auto curb=at(5.73f);
                    a.rounded(FoundryStone,curb+V3{0,.20f,0},{1.77f,.41f,1.25f},stone,yaw);
                    a.obstacle(curb+V3{0,.205f,0},{1.77f,.41f,1.25f},yaw);
                    a.obstacle(curb+V3{0,1.12f,0},{.32f,1.48f,.32f},yaw);
                    a.cube(BankGrass,curb+V3{0,.403f,0},{1.60f,.049f,1.12f},green,yaw);
                    const auto seed=unsigned(i)*22937u+unsigned(sign>0.f)*1879u;
                    const auto root=curb+V3{0,.42f,0};
                    const float height=4.75f+random01(seed)*1.45f;
                    if (roomIndex%4u==2u || !coastalPalm(a,root,height,seed))
                        tree(a,root,height,random01(seed+4391u));
                }
                if (n%13u==10u && rf::flatDistance(s.rim,t.rim)>7.f) {
                    const V3 patio=at(4.27f,.021f);
                    const Color shade{.64f,.72f,.64f,1};
                    for (float across:{-.95f,.93f}) for (float alongAxis:{-2.58f,2.58f}) {
                        const auto column=patio+land*across+along*alongAxis;
                        a.rounded(Steel,column+V3{0,1.40f,0},{.102f,2.80f,.106f},metal,yaw);
                        a.cube(FoundryStone,column+V3{0,.087f,0},{.278f,.174f,.281f},stone,yaw);
                        a.obstacle(column+V3{0,1.40f,0},{.144f,2.80f,.149f},yaw);
                    }
                    for (float across:{-1.11f,1.09f})
                        a.beam(WeatheredMetal,patio-along*2.74f+land*across+V3{0,2.77f,0},
                            patio+along*2.74f+land*across+V3{0,2.77f,0},.142f,.119f,metal);
                    for (int slat=-8;slat<=8;++slat)
                        a.beam(Timber,patio+along*(float(slat)*.302f)-land*1.16f+V3{0,2.86f,0},
                            patio+along*(float(slat)*.302f)+land*1.16f+V3{0,2.89f,0},.136f,.107f,shade);
                    for (float alongAxis:{-1.28f,1.28f}) {
                        const V3 seat=patio+along*alongAxis+land*.89f;
                        roadsideBench(a,seat,yaw,oak);
                    }
                    a.art.lights.push_back(stripLight(patio+V3{0,2.70f,0},{0,-1,0},along*1.60f,.051f,
                        418.f,8.1f,.41f,1.08f,lightColor));
                }
                if (n%10u==6u && rf::flatDistance(s.rim,t.rim)>5.f) {
                    const auto clear=[&](float x,float z) { return allowed(at(z)+along*x); };
                    if (clear(-2.f,-5.21f) && clear(2.f,-5.21f) && clear(-2.f,-.58f) && clear(2.f,-.58f)) {
                        auto pier=at(-3.74f);
                        pier.y=CityLayout::waterLevel+.44f;
                        floatingLanding(a,pier,at(-.62f,-.31f),along,land,metal,oak);
                        auto access=at(-.52f,.07f)+along*1.17f;
                        for (float post:{-.37f,.37f}) {
                            const auto foot=access+along*post;
                            a.beam(Steel,foot+V3{0,.40f,0},foot+V3{0,-1.09f,0},.033f,.033f,metal);
                        }
                        for (int rung=0;rung<6;++rung) {
                            const auto foot=access+V3{0,.10f-float(rung)*.217f,0};
                            a.beam(Steel,foot-along*.37f,foot+along*.37f,.026f,.027f,metal);
                        }
                    }
                }
                if (n%11u==8u) {
                    const auto signBase=at(5.9f,.04f);
                    a.flush();
                    a.cube(CastIron,signBase+V3{0,.91f,0},{.080f,1.79f,.080f},metal,yaw);
                    a.obstacle(signBase+V3{0,.91f,0},{.080f,1.79f,.080f},yaw);
                    a.rounded(WeatheredMetal,signBase+V3{0,1.55f,0},{1.46f,.455f,.075f},{.32f,.52f,.52f,1},yaw);
                    lettering(a,White,roomIndex%2==0?"RIVER WALK":"PUBLIC QUAY",
                        signBase-land*.047f+V3{0,1.58f,0},rf::cross({0,1,0},waterward),{0,1,0},.019f,stone);
                    a.registerRoadsideSign();
                    ++roomIndex;
                }
                const auto a0=s.at(2.96f,.026f), b0=t.at(2.96f,.026f);
                if (i+2<end && n%5u==0) {
                    const auto p1=bank[i+2].at(2.96f,.026f);
                    if (rf::flatDistance(b0,rf::mix(a0,p1,.5f))<.78f)
                        a.art.sidewalkWalks.push_back({a0,p1,unsigned(i*11579u+unsigned(sign>0)*537u),true});
                }
                a.flush();

                // A secondary path and planted park spaces sit between the quay and the city blocks.
                constexpr float parkPathOffset=12.5f,parkPathHalfWidth=1.32f;
                const auto ground=[&](V3 p,float lift=.087f) {
                    p.y=city.elevation(p.x,p.z)+lift;
                    return p;
                };
                const auto freeSite=[&](V3 p,float length,float width) {
                    const float radius=std::hypot(length,width)*.5f;
                    return city.sidewalkClearance(p)>radius+.55f && city.waterDistance(p.x,p.z)>4.f+radius &&
                        !city.occupiesService(p,radius) && !lots.occupied({p,land,along,length,width});
                };
                const auto pathPoint=[&](float progress,float across) {
                    return surfaceVertex(ground(rf::mix(s.at(parkPathOffset+across),t.at(parkPathOffset+across),progress)),
                        {.77f,.79f,.72f,1},.38f);
                };
                const float segmentLength=rf::flatDistance(s.rim,t.rim);
                if (freeSite(at(parkPathOffset),segmentLength+.24f,2.f*parkPathHalfWidth)) {
                    auto& path=a.bucket[ParkGravel];
                    for (int piece=0;piece<4;++piece) {
                        const float first=float(piece)*.25f,last=first+.25f;
                        path.smoothQuad(pathPoint(first,-parkPathHalfWidth),pathPoint(last,-parkPathHalfWidth),
                            pathPoint(last,parkPathHalfWidth),pathPoint(first,parkPathHalfWidth));
                    }
                    if (n%6u==2u && segmentLength>3.4f && freeSite(at(9.1f),2.38f,4.9f)) {
                        const float first=.5f-1.08f/segmentLength,last=.5f+1.08f/segmentLength;
                        const auto join=[&](float progress,float ramp) {
                            const V3 quay=rf::mix(s.at(deckBack,.01f),t.at(deckBack,.01f),progress);
                            constexpr float pathEdge=parkPathOffset-parkPathHalfWidth;
                            const V3 landing=ground(rf::mix(s.at(pathEdge),t.at(pathEdge),progress));
                            V3 point=rf::mix(quay,landing,ramp);
                            point.y=std::max(point.y,ground(point,.070f).y);
                            return surfaceVertex(point,{.79f,.80f,.72f,1},.38f);
                        };
                        for (int piece=0;piece<3;++piece) {
                            const float start=float(piece)/3.f,finish=float(piece+1)/3.f;
                            promenadePaving(a,ParkGravel,join(first,start),join(last,start),join(last,finish),join(first,finish));
                        }
                    }
                    a.flush();
                    if (n%6u==0u && freeSite(at(9.4f),3.10f,1.44f)) {
                        const auto bed=ground(at(9.4f),.02f);
                        a.rounded(FoundryStone,bed+V3{0,.19f,0},{3.06f,.38f,1.40f},stone,yaw);
                        a.obstacle(bed+V3{0,.19f,0},{3.06f,.38f,1.40f},yaw);
                        a.cube(BankGrass,bed+V3{0,.375f,0},{2.94f,.04f,1.28f},green,yaw);
                        for (const float shift:{-1.08f,-.39f,.36f,1.10f})
                            foliageCluster(a,bed+along*shift+V3{0,.54f,0},.36f,unsigned(i*3613u+(shift+2.f)*1137.f),green);
                        for (const float border:{-.48f,.48f})
                            plantedFlowers(a,bed+land*border+V3{0,.392f,0},along,2.72f,.22f,
                                unsigned(i*5219)+unsigned(border>0.f),27);
                    }
                    if (n%8u==5u && freeSite(at(parkPathOffset+2.1f),2.6f,1.1f)) {
                        const auto seat=ground(at(parkPathOffset+2.1f),0.f);
                        roadsideBench(a,seat,yaw,oak);
                    }
                }
                if (n%3u==1u) {
                    const unsigned seed=unsigned(i)*22651u+unsigned(sign>0.f)*517u;
                    for (const float across:{18.0f,32.f,49.f}) {
                        if (across>40.f && n%9u!=4u) continue;
                        const unsigned key=seed+unsigned(across)*471u;
                        const auto root=ground(at(across+(random01(key+9u)-.5f)*4.5f)+along*(random01(key+3u)-.5f)*3.1f,-.08f);
                        const float height=4.6f+random01(key+71u)*3.1f;
                        if (!freeSite(root,height*1.04f,height*1.04f)) continue;
                        tree(a,root,height,random01(key));
                        ++a.art.riverParkTrees;
                    }
                }
                a.flush(SceneryLayer::ArchitectureDetail);
                if (n%10u==4u && segmentLength>3.4f) {
                    lifebuoy(a,at(deckEdge+.36f,.834f)+land*.121f,land);
                    a.flush(SceneryLayer::CloseDetail);
                }
            }
            for (const auto finish:{begin,end}) {
                const auto& landing=bank[finish];
                const float direction=finish==begin?-1.f:1.f;
                const V3 head=landing.at(deckBack);
                auto rampEnd=head+landing.along*(2.6f*direction)+landing.land*1.8f;
                rampEnd.y=city.elevation(rampEnd.x,rampEnd.z)+.045f;
                V3 outer=rampEnd-landing.land*3.60f;
                outer.y=city.elevation(outer.x,outer.z)+.045f;
                if (allowed(rampEnd) && allowed(outer)) {
                    promenadePaving(a,FoundryPaving,surfaceVertex(landing.at(3.0f),paving),
                        surfaceVertex(head,paving),surfaceVertex(rampEnd,paving),
                        surfaceVertex(outer,paving));
                }
            }
            a.flush();
            begin=end;
        }
    }
}

void shorelineGuards(Art& a,const CityLayout& city) {
    const Color metal{.56f,.65f,.67f,1}, post{.64f,.67f,.66f,1};
    constexpr float bankInset=2.08f;
    const auto usable=[&](V3 p) {
        const auto& limits=city.bounds();
        return p.x>limits.lo.x-20.f && p.x<limits.hi.x+20.f && p.z>limits.lo.z-20.f && p.z<limits.hi.z+20.f &&
            city.sidewalkClearance(p)>.24f && !city.occupiesService(p,1.4f) && !a.art.promenade.top(p.x,p.z);
    };
    const auto guard=[&](V3 start,V3 end,V3 startLand,V3 endLand) {
        start+=startLand*bankInset;
        end+=endLand*bankInset;
        const int count=std::max(1,int(std::ceil(rf::flatDistance(start,end)/3.7f)));
        for (int i=0;i<count;++i) {
            const float first=float(i)/count,last=float(i+1)/count;
            V3 p=rf::mix(start,end,first),q=rf::mix(start,end,last),mid=(p+q)*.5f;
            if (!usable(p) || !usable(mid) || !usable(q)) continue;
            p.y=city.elevation(p.x,p.z);
            q.y=city.elevation(q.x,q.z);
            const auto coping=[&](V3 foot,float t) {
                const V3 approach=foot+rf::normalized(rf::mix(startLand,endLand,t))*2.65f;
                foot.y=std::max(foot.y,city.elevation(approach.x,approach.z));
                return foot;
            };
            const V3 plinthStart=coping(p,first),plinthEnd=coping(q,last);
            const float rise=std::max(plinthStart.y-p.y,plinthEnd.y-q.y);
            if (rise>.15f) {
                const V3 lower{0,.14f,0};
                V3 face=rf::normalized(rf::mix(startLand,endLand,.5f))*(-.16f);
                for (float side:{1.f,-1.f}) {
                    const auto edge=face*side;
                    a.bucket[FoundryStone].quad(p+edge-lower,q+edge-lower,plinthEnd+edge,plinthStart+edge,post,face*side);
                }
                a.beam(Cement,plinthStart,plinthEnd,.32f,.125f,post);
            }
            const bool urban=city.landUse(mid)==LandUse::City || city.landUse(mid)==LandUse::Civic;
            const float top=urban?1.17f:1.08f;
            const float yaw=std::atan2(q.x-p.x,q.z-p.z);
            a.rounded(urban?FoundryStone:WeatheredMetal,plinthStart+V3{0,top*.5f,0},
                {urban?.29f:.17f,top,urban?.31f:.19f},post,yaw);
            a.beam(WeatheredMetal,plinthStart+V3{0,top-.07f,0},plinthEnd+V3{0,top-.07f,0},.18f,.16f,metal);
            a.beam(Steel,plinthStart+V3{0,.48f,0},plinthEnd+V3{0,.48f,0},.074f,.092f,metal);
            guardCollision(a,p,q,.28f,std::max(plinthStart.y,plinthEnd.y)-std::max(p.y,q.y)+top);
            if (!usable(q+(q-p)*.18f))
                a.rounded(urban?FoundryStone:WeatheredMetal,plinthEnd+V3{0,top*.5f,0},
                    {urban?.29f:.17f,top,urban?.31f:.19f},post,yaw);
        }
        a.flush();
    };
    for (const float side:{-1.f,1.f}) {
        for (std::size_t i=1;i<city.river().size();++i) {
            const auto from=city.riverBank(i-1,side),to=city.riverBank(i,side);
            if (from.z>city.bounds().hi.z || to.z<city.bounds().lo.z) continue;
            guard(from,to,city.river()[i-1].bankNormal*side,city.river()[i].bankNormal*side);
        }
    }
    const auto& lake=city.lake();
    const auto lakeLand=[&](std::size_t i) {
        const V3 tangent=rf::normalized(lake[(i+1)%lake.size()]-lake[(i+lake.size()-1)%lake.size()]);
        const V3 side=rf::cross({0,1,0},tangent);
        const V3 probe=lake[i]+side*1.14f;
        return side*(city.waterAt(probe.x,probe.z)?-1.f:1.f);
    };
    for (std::size_t i=0;i<lake.size();++i) {
        const auto j=(i+1)%lake.size();
        guard(lake[i],lake[j],lakeLand(i),lakeLand(j));
    }
}

} // namespace relay::scenery
