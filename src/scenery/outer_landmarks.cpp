#include "city_monuments.hpp"

namespace relay::scenery {
namespace {
constexpr V3 up{0,1,0};
constexpr Color stone{.83f,.77f,.64f,1}, warmerStone{.75f,.63f,.50f,1};
constexpr Color zinc{.58f,.66f,.69f,1}, copper{.46f,.68f,.57f,1};
constexpr Color iron{.35f,.40f,.43f,1}, cream{.87f,.84f,.72f,1};
constexpr float centerZ=-14.f;

void conicalRoof(Art& a,Finish finish,V3 center,float radius,float height,Color tint) {
    constexpr unsigned facets=24;
    for (unsigned i=0;i<facets;++i) {
        const auto first=center+rf::rotate({0,0,radius},2.f*rf::pi*float(i)/float(facets));
        const auto second=center+rf::rotate({0,0,radius},2.f*rf::pi*float(i+1u)/float(facets));
        const auto peak=center+up*height;
        a.bucket[finish].triangle(first,second,peak,tint,rf::normalized(rf::cross(second-first,peak-first)));
    }
}

void bandedTower(Art& a,float radius,float height,Finish finish,Color tint) {
    a.cyl(finish,{0,height*.5f,centerZ},{2.f*radius,height,2.f*radius},tint);
    a.cyl(RusticatedStone,{0,.32f,centerZ},{2.f*radius+.48f,.64f,2.f*radius+.48f},warmerStone);
    a.cyl(FoundryStone,{0,height-.15f,centerZ},{2.f*radius+.38f,.34f,2.f*radius+.38f},stone);
    a.obstacle({0,height*.5f,centerZ},{1.58f*radius,height,1.58f*radius});
}

void observatory(Art& a,bool detail) {
    if (!detail) {
        a.rounded(FoundryStone,{0,.225f,centerZ},{15.8f,.45f,15.2f},cream);
        a.obstacle({0,.20f,centerZ},{15.5f,.40f,15.f});
        bandedTower(a,6.1f,5.75f,CreamBrick,stone);
        const V3 base{0,5.76f,centerZ};
        auto& roof=a.bucket[OxidizedZinc];
        constexpr unsigned rows=13,columns=40;
        const auto point=[&](unsigned row,unsigned column) {
            const float phi=float(row)*rf::pi*.5f/float(rows);
            const float angle=float(column)*2.f*rf::pi/float(columns);
            const auto radial=rf::rotate({0,0,1},angle);
            const V3 p=base+radial*(6.33f*std::cos(phi))+up*(4.1f*std::sin(phi));
            const auto normal=rf::normalized(radial*(std::cos(phi)/6.33f)+up*(std::sin(phi)/4.1f));
            return gfx::Vertex{p,normal,zinc,float(column)*.325f,float(row)*.44f};
        };
        for (unsigned i=0;i<rows-1u;++i) for (unsigned j=0;j<columns;++j)
            roof.smoothQuad(point(i,j),point(i,j+1u),point(i+1u,j+1u),point(i+1u,j));
        for (unsigned j=0;j<columns;++j)
            roof.triangle(point(rows-1u,j).p,point(rows-1u,j+1u).p,base+up*4.1f,zinc,up);
        auto& shutter=a.bucket[Charcoal];
        const auto slit=[&](float x,float phi) {
            return base+V3{x,4.14f*std::sin(phi),6.36f*std::cos(phi)};
        };
        for (unsigned i=0;i<10u;++i) {
            const float from=.12f+float(i)*.138f,to=from+.138f;
            const V3 normal=rf::normalized({0.f,std::sin((from+to)*.5f),std::cos((from+to)*.5f)});
            shutter.quad(slit(-.51f,from),slit(.51f,from),slit(.51f,to),slit(-.51f,to),iron,normal);
        }
        return;
    }
    for (unsigned i=0;i<12u;++i) {
        const float angle=2.f*rf::pi*float(i)/12.f;
        const auto radial=rf::rotate({0,0,1},angle);
        a.rounded(FoundryStone,V3{0,2.38f,centerZ}+radial*6.10f,{.88f,2.26f,.26f},cream,angle);
        a.cube(i==0u?NeutralDiffuser:Glass,V3{0,2.38f,centerZ}+radial*6.25f,{.71f,1.87f,.082f},zinc,angle);
    }
    for (float x:{-6.1f,6.1f}) {
        a.cube(Charcoal,{x,.50f,-6.8f},{1.42f,1.f,.86f},iron);
        a.rounded(AnodizedTrim,{x,1.03f,-6.8f},{1.49f,.12f,.93f},copper);
    }
}

void windmill(Art& a,bool detail) {
    if (!detail) {
        bandedTower(a,3.8f,9.3f,RusticatedStone,warmerStone);
        a.cyl(WeatheredMetal,{0,9.65f,centerZ},{7.28f,1.06f,7.28f},iron);
        conicalRoof(a,CopperPanel,{0,10.06f,centerZ},3.65f,3.08f,copper);
        a.beam(WeatheredMetal,{0,8.45f,centerZ},{0,8.45f,-8.60f},.47f,.48f,iron);
    }
    const V3 hub{0,8.45f,-8.62f};
    for (unsigned vane=0;vane<4u;++vane) {
        const float angle=(float(vane)*.5f+.16f)*rf::pi;
        const V3 radial{std::sin(angle),std::cos(angle),0},across{radial.y,-radial.x,0};
        if (!detail) {
            a.beam(WeatheredMetal,hub,hub+radial*7.7f,.17f,.17f,iron);
            const auto a0=hub+radial*1.93f+across*.16f,b=hub+radial*7.62f+across*.19f;
            const auto c=hub+radial*7.21f+across*1.75f,d=hub+radial*2.37f+across*1.37f;
            a.bucket[Timber].quad(a0,b,c,d,cream,{0,0,1});
            a.bucket[Timber].quad(d,c,b,a0,cream,{0,0,-1});
        } else {
            for (float distance=2.52f;distance<7.36f;distance+=.52f) {
                const auto foot=hub+radial*distance+V3{0,0,.033f};
                a.beam(WeatheredMetal,foot+across*.13f,foot+across*(1.37f+(distance-2.52f)*.075f),.045f,.055f,iron);
            }
        }
    }
    if (detail) {
        a.rounded(Charcoal,{0,1.17f,-10.10f},{1.23f,2.35f,.26f},iron);
        a.cube(Timber,{0,1.11f,-9.91f},{1.04f,2.1f,.15f},warmerStone);
    }
}

void viaduct(Art& a,bool detail) {
    for (float x:{-10.2f,-3.4f,3.4f,10.2f}) {
        if (!detail) {
            a.rounded(RusticatedStone,{x,1.8f,centerZ},{1.72f,3.60f,4.90f},warmerStone);
            a.rounded(FoundryStone,{x,3.43f,centerZ},{1.96f,.29f,5.18f},stone);
            a.obstacle({x,1.8f,centerZ},{1.66f,3.60f,4.86f});
        } else for (unsigned i=0;i<7u;++i)
            a.rounded(RusticatedStone,{x,.32f+float(i)*.437f,centerZ},{1.76f,.13f,4.97f},stone);
    }
    const auto ringPoint=[](float x,float z,float radius,float angle) {
        return V3{x+std::cos(angle)*radius,3.41f+std::sin(angle)*radius,z};
    };
    for (float x:{-6.8f,0.f,6.8f}) {
        constexpr float depth=2.43f;
        auto& arch=a.bucket[RusticatedStone];
        for (unsigned i=0;i<18u;++i) {
            const float t0=float(i)*rf::pi/18.f,t1=float(i+1u)*rf::pi/18.f;
            for (float side:{-1.f,1.f}) {
                const float surface=centerZ+side*(depth+(detail?.025f:0.f));
                const auto p=ringPoint(x,surface,2.58f,t0),q=ringPoint(x,surface,2.58f,t1);
                auto r=ringPoint(x,surface,detail?3.05f:3.26f,t1),s=ringPoint(x,surface,detail?3.05f:3.26f,t0);
                if (!detail) r.y=s.y=7.12f;
                if (side>0.f) arch.quad(s,r,q,p,detail?stone:warmerStone,{0,0,side});
                else arch.quad(p,q,r,s,detail?stone:warmerStone,{0,0,side});
            }
            if (!detail) {
                const V3 normal{-std::cos((t0+t1)*.5f),-std::sin((t0+t1)*.5f),0};
                arch.quad(ringPoint(x,centerZ-depth,2.58f,t0),ringPoint(x,centerZ-depth,2.58f,t1),
                    ringPoint(x,centerZ+depth,2.58f,t1),ringPoint(x,centerZ+depth,2.58f,t0),stone,normal);
            }
        }
    }
    if (detail) return;
    a.rounded(FoundryStone,{0,7.17f,centerZ},{23.1f,.55f,5.25f},stone);
    a.obstacle({0,7.17f,centerZ},{22.9f,.55f,5.18f});
    for (float side:{-1.f,1.f}) a.rounded(RusticatedStone,{0,7.70f,centerZ+side*2.36f},{23.1f,.62f,.35f},warmerStone);
}

void waterTower(Art& a,bool detail) {
    for (float x:{-1.f,1.f}) for (float z:{-1.f,1.f}) {
        const V3 base{x*3.68f,.22f,centerZ+z*3.68f},cap{x*2.77f,13.1f,centerZ+z*2.77f};
        if (!detail) {
            a.rounded(BoardConcrete,base,{1.14f,.44f,1.14f},stone);
            a.beam(BridgeSteel,base,cap,.24f,.24f,iron);
            a.obstacle(base+V3{0,1.f,0},{.75f,2.44f,.75f});
        }
        for (unsigned step=0;step<3u;++step) {
            const float first=float(step)/3.f,last=float(step+1)/3.f;
            const auto lo=rf::mix(base,cap,first),hi=rf::mix(base,cap,last);
            if (detail) a.rounded(WeatheredMetal,lo,{.35f,.17f,.35f},zinc);
            else if (z>0.f) a.beam(BridgeSteel,lo,{-hi.x,hi.y,hi.z},.115f,.115f,iron);
            else a.beam(BridgeSteel,lo,{hi.x,hi.y,2.f*centerZ-hi.z},.115f,.115f,iron);
        }
    }
    if (!detail) {
        a.cyl(WeatheredMetal,{0,15.12f,centerZ},{9.24f,4.92f,9.24f},copper);
        a.cyl(BridgeSteel,{0,12.76f,centerZ},{9.4f,.24f,9.4f},zinc);
        a.cyl(BridgeSteel,{0,17.59f,centerZ},{9.51f,.28f,9.51f},zinc);
        conicalRoof(a,WeatheredMetal,{0,17.74f,centerZ},4.70f,.94f,iron);
        return;
    }
    for (unsigned i=0;i<20u;++i) {
        const float angle=2.f*rf::pi*float(i)/20.f;
        const auto radial=rf::rotate({0,0,1},angle);
        a.cube(BridgeSteel,V3{0,15.13f,centerZ}+radial*4.62f,{.045f,4.37f,.043f},zinc,angle);
    }
    a.beam(WeatheredMetal,{-.24f,.42f,-17.5f},{-.24f,12.68f,-17.5f},.068f,.068f,iron);
    a.beam(WeatheredMetal,{.24f,.42f,-17.5f},{.24f,12.68f,-17.5f},.068f,.068f,iron);
    for (float y=.49f;y<12.68f;y+=.31f)
        a.beam(WeatheredMetal,{-.24f,y,-17.5f},{.24f,y,-17.5f},.048f,.048f,zinc);
}
} // namespace

void buildOuterLandmark(Art& art,const CityDestination& site,bool detail) {
    switch (site.kind) {
    case DestinationKind::Observatory: observatory(art,detail); break;
    case DestinationKind::Windmill: windmill(art,detail); break;
    case DestinationKind::RailViaduct: viaduct(art,detail); break;
    case DestinationKind::WaterTower: waterTower(art,detail); break;
    default: return;
    }
    if (detail) return;
    art.rounded(FoundryStone,{-site.halfWidth+3.45f,.85f,-3.28f},{3.92f,1.70f,.58f},stone);
    const float textSize=std::min(.12f,3.55f/(6.f*float(site.name.size())));
    lettering(art,SignWhite,site.name,{-site.halfWidth+3.45f,1.22f,-2.974f},{1,0,0},{0,1,0},textSize,cream);
    art.obstacle({-site.halfWidth+3.45f,.85f,-3.28f},{3.90f,1.68f,.57f});
}

} // namespace relay::scenery
