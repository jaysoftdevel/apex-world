#include "airport_art.hpp"
#include "airport/air_traffic.hpp"

namespace relay::scenery {
namespace {

using namespace airfield;
using airport::Rectangle;

struct Terminal {
    Rectangle shell;
    std::string_view title,code;
    float crown;
    bool sawtooth;
};

constexpr std::array terminals{
    Terminal{airport::terminalA,"TERMINAL 1   /   ARRIVALS","TERMINAL 1",14.7f,false},
    Terminal{airport::terminalB,"TERMINAL 2   /   DEPARTURES","TERMINAL 2",13.1f,true}
};

constexpr bool entranceBay(unsigned index) { return index%8u==3u || index%8u==4u; }

float roofRise(const Terminal& terminal,float x,float depth) {
    const float along=(x-terminal.shell.west)/terminal.shell.width();
    const float wave=std::sin(2.f*rf::pi*along)*1.23f+std::sin(4.f*rf::pi*along+.63f)*.38f;
    const float vault=std::sin(rf::pi*depth);
    const float crown=terminal.sawtooth?std::pow(std::max(0.f,vault),1.48f):vault;
    return 10.1f+(terminal.crown-10.1f+wave)*crown;
}

void roof(Art& a,const Terminal& terminal) {
    const auto area=terminal.shell;
    constexpr unsigned subdivisions=12;
    const auto profile=[&](float x,float t) {
        return point(x,rf::mix(area.south-1.6f,area.north+1.6f,t),roofRise(terminal,x,t));
    };
    std::vector<float> stations{area.west-2.1f,area.west};
    for (float x=area.west+10.4f;x<area.east-2.f;x+=10.4f) stations.push_back(x);
    stations.insert(stations.end(),{area.east,area.east+2.1f});
    for (unsigned band=0;band+1u<stations.size();++band) {
        const float x=stations[band],end=stations[band+1u];
        for (unsigned i=0;i<subdivisions;++i) {
            const float u=float(i)/float(subdivisions),v=float(i+1u)/float(subdivisions);
            const auto p=profile(x,u),q=profile(x,v),r=profile(end,v),s=profile(end,u);
            const bool skylight=i==5u && band%3u==1u && band+2u<stations.size();
            roofQuad(a,p,q,r,s);
            a.bucket[skylight?SatinGlass:StandingSeamRoof].quad(p,q,r,s,terminal.sawtooth?steel:concrete);
            if (!skylight) a.bucket[AirportCeiling].quad(s-up*.19f,r-up*.19f,q-up*.19f,p-up*.19f,white);
            a.beam(AnodizedTrim,p+up*.08f,q+up*.08f,.067f,.060f,steel);
            const auto lower=up*.50f;
            if (band>0u && band+2u<stations.size()) {
                a.beam(Galvanized,p-lower,q-lower,.21f,.23f,steel);
                a.beam(Galvanized,p-lower,s-lower,.14f,.17f,steel);
                if ((band+i)%2u) a.beam(BridgeSteel,p-lower,r-lower,.16f,.18f,steel);
                else a.beam(BridgeSteel,q-lower,s-lower,.16f,.18f,steel);
            }
        }
        if (band%4u==3u || end>=area.east+2.1f) a.flush(SceneryLayer::Buildings);
    }
    for (const float side:{-1.f,1.f}) {
        const float edge=side<0.f?area.west:area.east;
        for (unsigned i=0;i<subdivisions;++i) {
            const float u=float(i)/float(subdivisions),v=float(i+1u)/float(subdivisions);
            const auto p=profile(edge,u),q=profile(edge,v);
            const auto trim=east*(side*2.1f);
            const auto outerP=profile(edge+trim.x,u),outerQ=profile(edge+trim.x,v);
            a.bucket[AnodizedTrim].quad(outerP,outerQ,outerQ-up*.19f,outerP-up*.19f,dark,east*side);
            const float south=std::max(p.z,area.south),north=std::min(q.z,area.north);
            if (south>=north) continue;
            const auto low=rf::mix(p,q,(south-p.z)/(q.z-p.z))-up*.032f;
            const auto high=rf::mix(p,q,(north-p.z)/(q.z-p.z))-up*.032f;
            a.bucket[DisplayGlass].quad(low,high,point(edge,north,10.02f),point(edge,south,10.02f),
                steel,east*side);
            a.beam(AnodizedTrim,low,high,.19f,.17f,dark);
            a.beam(AnodizedTrim,point(edge,south,10.03f),low,.064f,.078f,steel);
        }
    }
    for (float z:{area.south-1.56f,area.north+1.56f})
        a.beam(AnodizedTrim,point(area.west-2.1f,z,10.1f),
            point(area.east+2.1f,z,10.1f),.24f,.43f,steel);
    for (float z:{area.south,area.north}) {
        for (unsigned i=1;i+1u<stations.size();++i) {
            const float x=stations[i],end=stations[i+1u];
            const float t=z==area.south?0.f:1.f;
            const float dx=1.f/float(subdivisions)*(z==area.south?1.f:-1.f);
            const auto inner=[&](float at) {
                return rf::mix(profile(at,t),profile(at,t+dx),1.6f/((area.depth()+3.2f)*std::abs(dx)));
            };
            const auto p=inner(x),q=inner(end);
            a.bucket[AnodizedTrim].quad(p,q,point(end,z,10.025f),point(x,z,10.025f),steel,
                north*(z==area.south?-1.f:1.f));
        }
    }
    a.flush(SceneryLayer::Buildings);
}

void glassWall(Art& a,V3 from,V3 to,V3 exterior,float h,bool entrance=false) {
    const V3 across=rf::normalized(to-from);
    const float length=rf::flatDistance(from,to);
    const float yaw=std::atan2(across.x,across.z);
    const auto count=static_cast<unsigned>(std::ceil(length/7.6f));
    const auto pane=[&](V3 p,V3 q,float bottom,float top,Finish finish,Color tint) {
        a.bucket[finish].quad(p+up*bottom,q+up*bottom,q+up*top,p+up*top,tint,exterior,1.f,top-bottom);
    };
    for (unsigned index=0;index<count;++index) {
        const auto p=rf::mix(from,to,float(index)/float(count));
        const auto q=rf::mix(from,to,float(index+1u)/float(count));
        const auto center=(p+q)*.5f;
        const float span=rf::flatDistance(p,q);
        const bool doors=entrance && entranceBay(index);
        if (!doors) {
            a.cube(BoardConcrete,center+up*.34f,{.52f,.68f,span},concrete,yaw);
            pane(p,q,.66f,h-.28f,DisplayGlass,{.78f,.91f,1.f,.67f});
        } else {
            const auto jamb=across*(span*.34f);
            pane(p,center-jamb,.07f,h-.28f,DisplayGlass,white);
            pane(center+jamb,q,.07f,h-.28f,DisplayGlass,white);
            pane(center-jamb,center+jamb,3.15f,h-.28f,DisplayGlass,white);
            pane(center-jamb,center+jamb,.11f,3.15f,DisplayGlass,{.82f,.91f,.95f,.61f});
            for (float slide:{-1.f,-.5f,0.f,.5f,1.f}) {
                const auto edge=center+jamb*slide+exterior*.065f;
                a.beam(AnodizedTrim,edge+up*.10f,edge+up*3.16f,.059f,.077f,dark);
            }
            a.beam(Galvanized,center-jamb+up*.125f,center+jamb+up*.125f,.17f,.075f,steel);
            a.beam(AnodizedTrim,center-jamb+up*3.17f,center+jamb+up*3.17f,.17f,.14f,steel);
            a.cube(NeutralDiffuser,center+exterior*.137f+up*3.19f,{.31f,.095f,.18f},white,yaw);
            // Sliding-door belt bands, floor guides and motion sensor.
            for (float side:{-1.f,1.f}) {
                const auto leaf=center+jamb*(.5f*side)+exterior*.041f;
                a.cube(AnodizedTrim,leaf+up*.24f,{.063f,.16f,span*.33f},steel,yaw);
                for (float y:{1.41f,1.54f})
                    a.cube(White,leaf+up*y,{.022f,.051f,span*.33f},y>1.5f?white:blue,yaw);
                a.cube(White,center+jamb*side+exterior*.128f+up*1.8f,{.088f,2.64f,.114f},blue,yaw);
            }
            const auto header=center+exterior*.15f+up*3.48f;
            a.cube(AnodizedTrim,header,{.28f,.38f,span*.75f},dark,yaw);
            a.cube(Galvanized,header+exterior*.168f,{.18f,.29f,.6f},steel,yaw);
            a.cube(Glass,header+exterior*.27f-up*.041f,{.064f,.14f,.38f},blue,yaw);
            for (float dx:{-.56f,.56f})
                a.rounded(AnodizedTrim,center+across*dx+exterior*.10f+up*1.12f,{.12f,.29f,.07f},steel,yaw);
        }
        a.beam(AnodizedTrim,p,p+up*h,.135f,.16f,dark);
        a.beam(AnodizedTrim,p+up*(h-.26f),q+up*(h-.26f),.18f,.34f,steel);
        a.beam(AnodizedTrim,p+up*4.8f,q+up*4.8f,.14f,.092f,steel);
        for (float t:{.33f,.67f}) {
            const auto bar=rf::mix(p,q,t);
            a.beam(AnodizedTrim,bar+up*(doors?3.2f:.66f),bar+up*(h-.32f),.067f,.070f,steel);
        }
        a.obstacle(center+up*(h*.5f),{.29f,h,span},yaw);
        if ((index+1u)%5u==0u || index+1u==count) a.flush(SceneryLayer::Buildings);
    }
}

// This furniture sits on the pedestrian plaza, parallel to the frontage.
// One collision shape covers the rack, parked carts and directory together.
void baggageIsland(Art& a,V3 foot,bool departing,unsigned count) {
    constexpr Quat axle{.7071068f,0,0,.7071068f};
    const Finish led=departing?NeonCobalt:NeonMint;
    const auto spine=foot-east*2.08f;
    a.rounded(PressedSteel,spine+up*1.52f,{1.50f,3.04f,.46f},dark);
    a.cube(SignHousing,spine+V3{0,1.84f,-.237f},{1.37f,2.16f,.028f},white);
    a.cube(led,spine+V3{0,2.78f,-.26f},{1.30f,.065f,.03f});
    lettering(a,BacklitSign,departing?"CHECK IN":"TAXIS",spine+V3{0,2.42f,-.263f},east*-1.f,up,.023f);
    lettering(a,NeonHoney,departing?"T2":"T1",spine+V3{0,1.86f,-.263f},east*-1.f,up,.076f);
    lettering(a,BacklitSign,"CARTS",spine+V3{0,1.24f,-.263f},east*-1.f,up,.031f);
    for (float side:{-.48f,.48f}) {
        const auto start=foot+V3{-1.36f,.61f,side};
        a.beam(AnodizedTrim,start,start+east*3.97f,.073f,.073f,steel);
        for (float dx:{.25f,3.96f}) a.cyl(BrushedAluminum,start+east*dx-up*.30f,{.086f,.64f,.086f},steel);
    }
    for (unsigned i=0;i<count;++i) {
        const auto c=foot+east*(-.77f+.76f*float(i));
        a.cube(AnodizedTrim,c+up*.194f,{.70f,.057f,.56f},steel);
        for (float dz:{-.249f,.249f}) {
            for (float dx:{-.26f,.26f}) {
                const auto wheel=c+V3{dx,.087f,dz};
                a.bucket[Rubber].add(a.cylinder,rf::compose(wheel,axle,{.17f,.051f,.17f}));
                a.bucket[BrushedAluminum].add(a.cylinder,rf::compose(wheel,axle,{.084f,.058f,.084f}),steel);
            }
            a.beam(BrushedAluminum,c+V3{.16f,.18f,dz},c+V3{.345f,1.04f,dz},.041f,.041f,white);
        }
        a.cube(Rubber,c+V3{.345f,1.04f,0},{.072f,.058f,.59f});
        a.rounded(PressedSteel,c+V3{.126f,.751f,0},{.32f,.163f,.53f},blue);
        a.cube(AnodizedTrim,c+V3{.126f,.847f,0},{.336f,.034f,.555f},white);
    }
    a.obstacle(foot+up*.5f,{5.64f,1.f,1.f});
}

void entranceCanopy(Art& a,const Terminal& t) {
    const auto h=t.shell;
    const float center=h.center().x,z=h.south;
    const float width=h.width()*.91f;
    coverRoof(a,point(center,z-4.98f,5.405f),width,10.56f);
    a.cube(StandingSeamRoof,point(center,z-4.98f,5.21f),{width,.39f,10.56f},steel);
    a.cube(PressedSteel,point(center,z-.05f,5.22f),{width,.53f,.52f},steel);
    a.beam(AnodizedTrim,point(center-width*.5f,z-10.20f,5.05f),point(center+width*.5f,z-10.20f,5.05f),
        .39f,.66f,dark);
    sign(a,t.title,point(center,z-10.45f,5.05f),39.4f,1.56f,.246f);
    const auto cove=t.sawtooth?NeonCobalt:NeonMint;
    for (float side:{-1.f,1.f}) {
        const float span=width*.5f-20.1f;
        const float mid=center+side*(20.1f+span*.5f);
        a.cube(cove,point(mid,z-10.43f,5.08f),{span,.119f,.082f},white);
        // Fins on the public face shade the clerestory. The section colour
        // changes at the drop-off so arrivals and departures read separately.
        for (float x=24.f;x<width*.5f-1.f;x+=3.8f) {
            const auto toe=point(center+side*x,z-.53f,5.62f);
            const auto head=toe+V3{0,-.07f,-1.7f}+up*4.58f;
            a.beam(ChampagneAlloy,toe,head,.24f,.46f,steel);
            a.beam(AnodizedTrim,head,point(center+side*x,z-.08f,10.06f),.14f,.18f,steel);
            a.beam(cove,head+east*1.52f,head-east*1.52f,.14f,.12f,white);
        }
    }
    unsigned door=0;
    for (float x=h.west+13.f;x<h.east-5.f;x+=18.f) {
        ++door;
        const auto blade=point(x,z-9.46f,3.54f);
        a.rounded(SignHousing,blade,{1.50f,1.22f,.19f},white);
        a.cube(cove,blade+V3{0,-.52f,-.11f},{1.31f,.059f,.035f},white);
        const auto zone=std::string(t.sawtooth?"B":"A")+std::to_string(door);
        lettering(a,BacklitSign,zone,blade+V3{0,.06f,-.112f},east*-1.f,up,.071f);
        if (door%3u==1u && x+9.f<h.east) {
            baggageIsland(a,point(x+5.6f,z-14.2f,.112f),t.sawtooth,2u+(door/3u+1u)%3u);
        }
        const auto post=point(x,z-9.1f);
        a.cube(BoardConcrete,post+up*.27f,{.72f,.54f,.80f},concrete);
        a.beam(BridgeSteel,post+up*.22f,post+up*5.32f,.29f,.42f,steel);
        a.beam(BridgeSteel,post+up*3.65f,point(x,z-.19f,5.09f),.17f,.20f,steel);
        a.beam(AnodizedTrim,point(x+.23f,z-9.16f,.34f),point(x+.23f,z-9.16f,5.25f),.11f,.11f,dark);
        a.obstacle(post+up*2.52f,{.37f,5.05f,.43f});
        downlight(a,point(x-4.f,z-6.65f,4.96f),5.2f,1120.f,14.f,3650.f);
        scenicSpot(a,point(x+3.1f,z-9.45f,4.93f),point(x+3.9f,z-.074f,3.02f),
            1750.f,19.f,3400.f);
    }
    a.flush(SceneryLayer::Buildings);
}

void seating(Art& a,V3 seat,float facing) {
    a.cube(AnodizedTrim,seat+up*.27f,{3.68f,.12f,.28f},dark);
    for (float dx:{-1.42f,1.42f}) a.cube(AnodizedTrim,seat+V3{dx,.24f,0},{.09f,.48f,.58f},steel);
    for (int i=-2;i<=2;++i) {
        const auto pos=seat+east*(float(i)*.72f);
        a.rounded(InteriorAcoustic,pos+up*.49f,{.63f,.12f,.55f},blue);
        a.rounded(InteriorAcoustic,pos+up*.76f+north*(.27f*facing),{.62f,.49f,.11f},blue);
    }
}

void checkIn(Art& a,V3 pos,std::string_view zone) {
    a.rounded(RibbedConcrete,pos+up*.56f,{4.4f,1.12f,.96f},concrete);
    a.cube(AnodizedTrim,pos+up*1.14f,{4.48f,.13f,1.03f},dark);
    for (float dx:{-1.15f,1.15f}) {
        const auto desk=pos+east*dx;
        a.cube(AnodizedTrim,desk+up*1.38f,{.57f,.44f,.13f},dark);
        a.cube(InteriorCool,desk+V3{0,1.41f,-.072f},{.48f,.31f,.021f},blue);
        a.cube(Rubber,desk+V3{0,.10f,1.24f},{.69f,.18f,2.1f},dark);
    }
    sign(a,zone,pos+up*2.87f,4.72f,.66f,.077f);
}

void baggage(Art& a,V3 pos) {
    a.rounded(PressedSteel,pos+up*.34f,{13.4f,.68f,4.55f},steel);
    a.rounded(Rubber,pos+up*.70f,{12.9f,.09f,4.03f},dark);
    a.rounded(BoardConcrete,pos+up*.78f,{9.34f,.23f,1.35f},concrete);
    for (int i=-13;i<=13;++i) for (float side:{-1.f,1.f})
        a.cube(Steel,pos+V3{float(i)*.43f,.745f,side*1.39f},{.026f,.017f,1.1f},steel);
    sign(a,"BAGGAGE CLAIM",pos+up*3.2f,7.3f,.81f,.113f);
}

void terminalInterior(Art& a,const Terminal& t) {
    const auto h=t.shell;
    const float z=h.center().z;
    for (float x=h.west+13.f;x<h.east-10.f;x+=21.f) {
        const auto center=point(x,z);
        for (float side:{-1.f,1.f}) {
            const auto post=center+north*(side*18.6f);
            boxWithCollision(a,BoardConcrete,post+up*4.87f,{.69f,9.74f,.79f},concrete);
            a.beam(Galvanized,post+up*8.39f,center+up*(t.crown-.92f),.17f,.23f,steel);
            downlight(a,post+up*6.4f,7.6f,2400.f,19.f,3850.f);
            seating(a,post-north*(side*6.4f),side);
        }
        const unsigned room=static_cast<unsigned>((x-h.west)/21.f);
        if (t.sawtooth || room%3u!=1u) checkIn(a,center+V3{0,0,3.2f},room%2u?"CHECK-IN   B":"CHECK-IN   A");
        else baggage(a,center+V3{0,0,4.8f});
        // The tall concourse screens reflect ceiling light and let passengers cross between the bays.
        const auto screen=center+V3{0,3.8f,20.8f};
        a.cube(room%3u==0u?AirportCoolPanel:AirportWarmPanel,screen,{13.4f,6.45f,.34f},
            room%3u==0u?white:warm);
        a.cube(AnodizedTrim,screen+V3{0,-2.52f,-.21f},{13.6f,.27f,.15f},dark);
        for (float dx:{-4.1f,4.1f})
            a.cube(NeutralDiffuser,screen+V3{dx,2.38f,-.216f},{2.5f,.088f,.061f},warm);
        a.cube(InteriorWarm,center+V3{0,6.1f,26.8f},{12.3f,1.42f,.26f},warm);
        a.cube(PressedSteel,center+V3{0,5.2f,23.2f},{20.95f,.48f,8.35f},steel);
        for (float rail:{-1.f,1.f})
            a.beam(Galvanized,center+V3{-10.5f,6.35f,23.2f+rail*4.f},
                center+V3{10.5f,6.35f,23.2f+rail*4.f},.075f,.096f,steel);
        a.flush(SceneryLayer::Buildings);
    }
    sign(a,t.code,point(h.center().x,h.south+9.f,4.31f),13.f,.88f,.134f);
    const auto stairs=point(h.center().x+13.8f,h.north-17.f);
    for (unsigned step=0;step<24u;++step) {
        const float n=float(step)+1.f;
        a.cube(InteriorTile,stairs+V3{0,.108f*n,.51f*n},{3.74f,.216f*n,.52f},concrete);
    }
    for (float side:{-1.f,1.f}) a.beam(Galvanized,stairs+V3{side*1.79f,1.03f,.25f},
        stairs+V3{side*1.79f,6.18f,12.4f},.12f,.14f,steel);
    a.flush(SceneryLayer::Buildings);
}

void bridge(Art& a,const airport::Stand& gate) {
    const auto dock=gate.bridgeHinge();
    const auto start=V3{gate.pier.center().x,dock.y,gate.pier.north};
    const std::array spans{start-north*.28f,dock-north*12.5f,dock};
    const auto right=rf::normalized(rf::cross(up,spans[1]-spans[0]));
    const auto mitre=rf::normalized(right+east)/rf::dot(rf::normalized(right+east),east);
    const std::array offsets{east,mitre,east};
    for (unsigned i=1;i<spans.size();++i) {
        const auto edge=[&](unsigned station,float lateral,float lift) {
            return spans[station]+offsets[station]*lateral+up*lift;
        };
        const auto slab=[&](Finish finish,float lift,float halfWidth,Color tint,bool top) {
            const auto p=edge(i-1u,-halfWidth,lift),q=edge(i,-halfWidth,lift);
            const auto r=edge(i,halfWidth,lift),s=edge(i-1u,halfWidth,lift);
            if (finish==StandingSeamRoof) roofQuad(a,p,q,r,s);
            if (top) a.bucket[finish].quad(p,q,r,s,tint,up);
            else a.bucket[finish].quad(s,r,q,p,tint,up*-1.f);
        };
        slab(InteriorTile,.04f,1.82f,concrete,true);
        slab(BridgeSteel,-.26f,1.82f,steel,false);
        slab(StandingSeamRoof,2.82f,1.82f,concrete,true);
        slab(AirportCeiling,2.61f,1.82f,white,false);
        for (float side:{-1.f,1.f}) {
            const auto p=edge(i-1u,side*1.82f,0.f),q=edge(i,side*1.82f,0.f);
            const auto panel=[&](Finish finish,float low,float high,Color color) {
                a.bucket[finish].quad(p+up*low,q+up*low,q+up*high,p+up*high,color,east*side);
            };
            panel(BridgeSteel,-.26f,.39f,steel);
            panel(DisplayGlass,.39f,2.40f,white);
            panel(AnodizedTrim,2.40f,2.82f,steel);
            for (float t:{0.f,.25f,.50f,.75f}) {
                const auto upright=rf::mix(p,q,t);
                a.beam(AnodizedTrim,upright+up*.34f,upright+up*2.55f,.094f,.12f,dark);
            }
        }
        const auto base=point(spans[i].x,spans[i].z);
        const float supportHeight=spans[i].y-base.y-.24f;
        boxWithCollision(a,BridgeSteel,base+up*(supportHeight*.5f),{.75f,supportHeight,.80f},steel);
        a.cube(BoardConcrete,base+up*.31f,{1.9f,.62f,1.9f},concrete);
        a.cube(PressedSteel,spans[i]-up*.32f,{2.62f,.35f,1.02f},steel);
        downlight(a,spans[i-1u]*.44f+spans[i]*.56f+up*2.56f,2.45f,660.f,12.f,3930.f);
    }
    a.cube(AnodizedTrim,dock+up*1.275f,{3.68f,3.10f,.43f},dark);
    a.rounded(Rubber,dock+V3{0,1.26f,.32f},{3.29f,2.79f,.38f},dark);
    sign(a,gate.number,dock+V3{0,2.36f,.59f},2.21f,.54f,.087f,false);
    a.cube(NeutralDiffuser,dock+V3{1.14f,1.62f,.61f},{.16f,.29f,.07f},blue);
    scenicSpot(a,dock+V3{0,-.17f,-.57f},point(dock.x,dock.z+12.8f),2150.f,26.f,4200.f);
    a.flush(SceneryLayer::Buildings);
}

void pier(Art& a,const airport::Stand& gate) {
    const auto h=gate.pier;
    const auto p=h.center();
    surface(a,AirportTerrazzo,h,airport::grade+.09f,concrete);
    a.cube(StandingSeamRoof,point(p.x,p.z,7.39f),{h.width()+1.1f,.51f,h.depth()+.57f},steel);
    a.cube(AnodizedTrim,point(p.x,h.south,7.51f),{h.width()+1.14f,.38f,.76f},steel);
    for (float x:{h.west,h.east})
        glassWall(a,point(x,h.south),point(x,h.north),east*(x==h.west?-1.f:1.f),7.14f);
    const float landing=gate.bridgeHinge().y-airport::grade;
    glassWall(a,point(h.west,h.north),point(p.x-1.92f,h.north),north,7.14f);
    glassWall(a,point(p.x+1.92f,h.north),point(h.east,h.north),north,7.14f);
    a.cube(BoardConcrete,point(p.x,h.north,landing*.5f),{3.84f,landing,.42f},concrete);
    const float top=landing+2.81f;
    a.cube(AnodizedTrim,point(p.x,h.north,(top+7.20f)*.5f),{3.85f,7.20f-top+.043f,.48f},steel);
    a.cube(PressedSteel,point(p.x,h.north-3.12f,landing-.16f),{4.38f,.34f,6.42f},steel);
    for (unsigned step=0;step<20u;++step) {
        const float height=landing*float(step+1u)/20.f;
        a.cube(AirportTerrazzo,point(p.x,h.north-17.35f+float(step)*.57f,height*.5f),{3.48f,height,.58f},concrete);
    }
    for (float side:{-1.f,1.f})
        a.beam(AnodizedTrim,point(p.x+side*1.76f,h.north-17.4f,1.05f),
            point(p.x+side*1.76f,h.north-6.15f,landing+1.05f),.10f,.13f,steel);
    sign(a,gate.number,point(p.x,h.south+5.0f,4.59f),2.6f,.68f,.106f);
    for (float z=h.south+7.f;z<h.north-6.f;z+=12.5f) {
        seating(a,point(p.x-5.3f,z),1.f);
        seating(a,point(p.x+5.3f,z),-1.f);
        downlight(a,point(p.x,z,6.8f),7.5f,1620.f,15.f,4150.f);
    }
    a.flush(SceneryLayer::Buildings);
    bridge(a,gate);
}

void controlTower(Art& a) {
    const auto at=airport::tower;
    boxWithCollision(a,BoardConcrete,point(at.x,at.z,3.85f),{22.9f,7.7f,17.1f},concrete);
    boxWithCollision(a,RibbedConcrete,point(at.x,at.z,17.1f),{8.95f,31.8f,8.95f},concrete);
    a.cube(StandingSeamRoof,point(at.x,at.z,7.89f),{24.f,.49f,18.3f},steel);
    for (unsigned level=0;level<5;++level) {
        const float y=8.5f+float(level)*4.84f;
        a.cube(AnodizedTrim,point(at.x,at.z,y),{9.64f,.35f,9.64f},steel);
        a.cube(InteriorCool,point(at.x,at.z-4.51f,y+2.07f),{2.10f,2.26f,.13f},blue);
    }
    a.rounded(PressedSteel,point(at.x,at.z,33.06f),{14.9f,1.88f,14.9f},steel);
    const auto cab=point(at.x,at.z,36.16f);
    for (float side:{-1.f,1.f}) for (const auto axis:{north,east}) {
        const auto dir=rf::cross(axis,up);
        const auto rail=cab+axis*(side*7.52f)-up*3.13f;
        a.beam(NeonMint,rail-dir*7.39f,rail+dir*7.39f,.104f,.105f,white);
        for (int k=-3;k<=3;++k) {
            const auto console=cab+axis*(side*5.45f)+dir*(1.55f*k)-up*.88f;
            a.cube(SignHousing,console,{1.18f,.76f,1.19f},dark);
            a.beam(InteriorCool,console+up*.46f-dir*.50f,console+up*.46f+dir*.50f,.29f,.22f,blue);
        }
    }
    for (float side:{-1.f,1.f}) {
        for (float station:{-5.0f,-1.7f,1.7f,5.0f}) {
            a.beam(AnodizedTrim,cab+V3{station,-2.14f,side*6.45f},cab+V3{station,2.27f,side*7.58f},.18f,.16f,steel);
            a.beam(AnodizedTrim,cab+V3{side*6.45f,-2.14f,station},cab+V3{side*7.58f,2.27f,station},.18f,.16f,steel);
        }
        for (const auto axis:{east,north}) {
            const V3 base=cab+axis*(side*6.5f)-up*2.14f;
            const V3 cap=cab+axis*(side*7.60f)+up*2.26f;
            const auto along=rf::cross(axis,up);
            a.bucket[DisplayGlass].quad(base-along*6.5f,base+along*6.5f,cap+along*7.6f,cap-along*7.6f,white,axis*side);
            a.cube(InteriorCool,cab+axis*(side*4.63f)-up*.52f,{4.75f,.95f,4.75f},blue);
        }
    }
    a.cube(StandingSeamRoof,cab+up*2.59f,{16.12f,.60f,16.12f},steel);
    a.cyl(Galvanized,cab+up*4.4f,{.23f,3.4f,.23f},steel);
    a.cube(AmberLamp,cab+up*6.20f,{.37f,.29f,.37f},yellow);
    a.beam(AnodizedTrim,cab+up*5.1f-east*2.3f,cab+up*5.1f+east*2.3f,.14f,.16f,concrete);
    a.rounded(Galvanized,cab+up*3.98f+V3{3.1f,0,2.1f},{2.7f,2.38f,2.7f},concrete);
    for (float side:{-1.f,1.f}) {
        a.beam(BridgeSteel,point(at.x+side*2.9f,at.z-4.1f,24.f),
            point(at.x+side*6.1f,at.z-6.1f,32.65f),.34f,.43f,steel);
        scenicSpot(a,point(at.x+side*9.6f,at.z-8.28f,8.05f),point(at.x+side*3.3f,at.z-4.49f,24.4f),
            2480.f,26.f,3890.f);
    }
    sign(a,"AIR TRAFFIC CONTROL",point(at.x,at.z-8.67f,4.5f),16.f,1.07f,.161f);
    downlight(a,cab-up*1.0f,9.2f,1870.f,14.f,3800.f);
    a.flush(SceneryLayer::Buildings);
}

void cargoTerminal(Art& a) {
    const auto h=airport::cargoHall;
    const auto center=h.center();
    boxWithCollision(a,CorrugatedMetal,point(center.x,center.z,5.5f),{h.width(),11.f,h.depth()},steel);
    a.cube(StandingSeamRoof,point(center.x,center.z,11.38f),{h.width()+1.f,.72f,h.depth()+1.2f},concrete);
    sign(a,"GLASSPORT AIR CARGO",point(center.x,h.south-.28f,8.57f),35.2f,1.77f,.245f);
    for (float x=h.west+13.f;x<h.east-10.f;x+=17.f) {
        for (float z:{h.south-.081f,h.north+.081f}) {
            const float direction=z>center.z?1.f:-1.f;
            a.cube(PressedSteel,point(x,z,2.81f),{9.6f,5.62f,.21f},dark);
            a.cube(InteriorWarm,point(x,z,7.26f),{9.9f,1.26f,.20f},warm);
            a.cube(StandingSeamRoof,point(x,z+direction*2.02f,6.36f),{12.2f,.37f,4.14f},steel);
            for (float side:{-1.f,1.f}) {
                const auto post=point(x+side*5.36f,z+direction*3.70f);
                boxWithCollision(a,BoardConcrete,post+up*.28f,{.74f,.56f,.76f},concrete);
                a.beam(BridgeSteel,post+up*.23f,post+up*6.27f,.32f,.38f,steel);
                a.cube(Rubber,point(x+side*4.86f,z+direction*.22f,2.75f),{.26f,4.96f,.32f},dark);
            }
            // The roller door sits behind the dock seal. The glazed band
            // and corner lamps identify the individual loading positions.
            for (int rib=1;rib<=6;++rib)
                a.cube(AnodizedTrim,point(x,z+direction*.126f,.71f*float(rib)),{9.4f,.052f,.05f},steel);
            for (int pane=-2;pane<=2;++pane)
                a.cube(Glass,point(x+pane*1.83f,z+direction*.129f,2.48f),{1.60f,.427f,.074f},blue);
            for (float side:{-1.f,1.f}) {
                const float end=x+side*5.36f;
                a.cube(AmberLamp,point(end,z+direction*.29f,4.69f),{.25f,.48f,.23f},yellow);
                for (float y:{.83f,1.34f})
                    a.cube(White,point(end,z+direction*3.70f,y),{.46f,.19f,.46f},yellow);
            }
            a.cube(Rubber,point(x,z+direction*.22f,5.16f),{9.84f,.30f,.32f},dark);
            stripe(a,x,z+direction*7.7f,9.3f,.23f,yellow);
            downlight(a,point(x,z+direction*2.11f,6.12f),4.4f,1540.f,17.f,3700.f);
            scenicSpot(a,point(x-4.7f,z+direction*3.68f,6.06f),point(x,z+direction*12.4f),
                1710.f,21.f,4000.f);
        }
        a.flush(SceneryLayer::Buildings);
    }
    a.flush(SceneryLayer::Buildings);
}

} // namespace

void airportTerminals(Art& a) {
    for (const auto& t:terminals) {
        const auto h=t.shell;
        surface(a,AirportTerrazzo,h,airport::grade+.08f,concrete);
        glassWall(a,point(h.west,h.south),point(h.east,h.south),north*-1.f,10.07f,true);
        float previous=h.west;
        for (const auto& stand:airport::stands) {
            const auto pier=stand.pier;
            if (pier.west<h.west || pier.east>h.east) continue;
            glassWall(a,point(previous,h.north),point(pier.west,h.north),north,10.07f);
            boxWithCollision(a,PressedSteel,point(pier.center().x,h.north,8.73f),{pier.width(),2.69f,.29f},steel);
            previous=pier.east;
        }
        glassWall(a,point(previous,h.north),point(h.east,h.north),north,10.07f);
        glassWall(a,point(h.west,h.south),point(h.west,h.north),east*-1.f,10.07f);
        glassWall(a,point(h.east,h.south),point(h.east,h.north),east,10.07f);
        roof(a,t);
        entranceCanopy(a,t);
        terminalInterior(a,t);
        const unsigned paneCount=static_cast<unsigned>(std::ceil(h.width()/7.6f));
        const float frontage=t.sawtooth?.22f:.41f;
        const float paneWidth=h.width()/float(paneCount);
        float entrance=h.west;
        float gap=h.width();
        for (unsigned index=0;index<paneCount;++index) {
            if (!entranceBay(index)) continue;
            const float distance=(float(index)+.5f)*paneWidth;
            const float miss=std::abs(distance-h.width()*frontage);
            if (miss>=gap) continue;
            gap=miss;
            entrance=h.west+distance;
        }
        a.art.mapBuildings.push_back({.center=point(h.center().x,h.center().z),.front=north*-1.f,.right=east*-1.f,
            .halfWidth=h.width()*.5f,.halfDepth=h.depth()*.5f,.landmark=true,.rearWing={},
            .streetAccess=MapStreetAccess{point(entrance,h.south-.06f),{}}});
    }
    for (const auto& gate:airport::stands) pier(a,gate);
    controlTower(a);
    cargoTerminal(a);
}

} // namespace relay::scenery
