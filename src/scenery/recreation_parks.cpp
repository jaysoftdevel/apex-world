#include "parcels.hpp"
#include "district_design.hpp"
#include "props.hpp"
#include "sign_atlas.hpp"
#include "vegetation.hpp"

namespace relay::scenery {

void recreationPark(Art& a,const CityLayout& city,const Parcel& plot,unsigned seed,bool urban,
                    bool visuals,bool physics) {
    enum Fixture { Bench, PocketBench, Hoop };
    const auto placeFixture=[&](Fixture fixture,V3 position,float yaw,unsigned appearance,const auto& build) {
        auto& model=a.recreationFixtures[fixture];
        if (model.empty()) {
            build();
            const auto first=a.art.batches.size();
            for (unsigned slot=0;slot<a.bucket.size();++slot) {
                auto& vertices=a.bucket[slot].vertices;
                if (vertices.empty()) continue;
                const auto [low,high]=Art::limits(vertices);
                a.upload(vertices,slot,SceneryLayer::Main,low,high,true);
            }
            model.assign(a.art.batches.begin()+first,a.art.batches.end());
            a.art.batches.resize(first);
        }
        const auto transform=objectBasis(position,yaw);
        const float cosine=std::abs(std::cos(yaw)),sine=std::abs(std::sin(yaw));
        for (auto part:model) {
            part.model=transform;
            part.center=rf::transformPoint(transform,part.center);
            const auto extent=part.halfExtent;
            part.halfExtent={extent.x*cosine+extent.z*sine,extent.y,extent.z*cosine+extent.x*sine};
            part.roadsideSign=appearance;
            a.art.batches.push_back(part);
        }
    };
    const auto ground=[&](float x,float z,float lift=.023f) {
        auto p=plot.at(x,z);
        p.y=city.elevation(p.x,p.z)+lift;
        return p;
    };
    // Even long parks follow the terrain. Short quads keep the lawn and
    // paths flush without changing the existing road and terrain meshes.
    const auto surface=[&](Finish finish,float left,float right,float back,float front,Color color,float lift=.023f) {
        const auto strips=std::max(1u,unsigned(std::ceil((front-back)/3.2f)));
        const auto columns=std::max(1u,unsigned(std::ceil((right-left)/4.3f)));
        for (unsigned row=0;row<strips;++row) for (unsigned col=0;col<columns;++col) {
            const float f=rf::mix(back,front,float(row)/float(strips));
            const float b=rf::mix(back,front,float(row+1u)/float(strips));
            const float l=rf::mix(left,right,float(col)/float(columns));
            const float r=rf::mix(left,right,float(col+1u)/float(columns));
            const auto vertex=[&](float x,float z) {
                return gfx::Vertex{ground(x,z,lift),{0,1,0},color,x*.47f,z*.47f};
            };
            a.bucket[finish].smoothQuad(vertex(l,f),vertex(l,b),vertex(r,b),vertex(r,f));
        }
    };
    const float halfWidth=plot.width*.5f,halfDepth=plot.depth*.5f;
    const bool pocket=plot.width<15.f || plot.depth<17.f;
    const auto district=districtDesign(city,plot.center,false).character;
    const bool civic=district==BuildingCharacter::Civic;
    const bool waterfront=district==BuildingCharacter::Waterfront && !pocket;
    const bool court=plot.width>=20.f && plot.depth>=22.f && !civic && !waterfront && seed%4u==1u;
    const bool plaza=urban && !court && !pocket && (civic || seed%4u==2u);
    const float commonWidth=std::min(halfWidth-.65f,plaza?6.7f:5.8f);
    const float commonDepth=std::min(halfDepth-1.6f,plaza?5.25f:6.7f);
    const Color green{.71f,.88f,.66f,1},gravel{.81f,.79f,.70f,1};
    const Color stone{.79f,.80f,.76f,1};
    if (visuals) {
        surface(plaza?PlazaTerrazzo:Lawn,-halfWidth,halfWidth,-halfDepth,halfDepth,plaza?stone:green);
        const auto path=waterfront?Boardwalk:plaza?PromenadeSetts:ParkGravel;
        surface(path,-.95f,.95f,commonDepth*.57f,halfDepth+.09f,gravel,.049f);
        surface(path,-commonWidth,commonWidth,
            -commonDepth,commonDepth*.57f,gravel,.049f);
        if (plaza) {
            const float depth=std::min(1.05f,halfDepth-commonDepth*.57f-.75f);
            for (float side:{-1.f,1.f}) {
                const float left=side>0.f?1.50f:-halfWidth+.56f;
                const float right=side>0.f?halfWidth-.56f:-1.50f;
                const float origin=halfDepth-depth-1.06f;
                surface(FoundryStone,left,right,origin-.08f,origin+depth+.08f,stone,.060f);
                surface(Lawn,left+.22f,right-.22f,origin+.12f,origin+depth-.12f,green,.069f);
            }
        }
        a.flush(SceneryLayer::PublicSpace);
    }
    if (court) {
        const float edge=commonWidth-.21f,f=-commonDepth-.36f,b=commonDepth*.57f;
        const Color blue{.36f,.61f,.65f,1},paint{.88f,.9f,.83f,1};
        const auto foot=ground(0.f,f-.39f);
        const float yaw=std::atan2(plot.front.x,plot.front.z);
        if (visuals) {
            surface(BoardConcrete,-edge,edge,f,b,blue,.057f);
            for (const float x:{-edge,edge-.09f})
                surface(White,x,x+.09f,f,b,paint,.067f);
            for (const float z:{f,(f+b)*.5f,b-.09f})
                surface(White,-edge,edge,z,z+.09f,paint,.067f);
            a.flush(SceneryLayer::PublicSpace);
        }
        if (physics) {
            a.obstacle(foot+V3{0,1.08f,0},{.21f,2.16f,.21f},yaw);
            placeFixture(Hoop,foot,yaw,~0u,[&] {
                const V3 top{0,3.54f,0},board{0,3.54f,.47f};
                a.beam(WeatheredMetal,{},top,.114f,.114f);
                a.beam(WeatheredMetal,top,board,.092f,.092f);
                a.cube(White,board,{1.44f,.83f,.088f},paint);
                const V3 frame{0,3.22f,.66f};
                std::array<V3,13> rim{};
                for (unsigned v=0;v<rim.size();++v) {
                    const float phase=2.f*rf::pi*float(v)/float(rim.size()-1);
                    rim[v]=frame+V3{std::sin(phase),0,std::cos(phase)}*.20f;
                }
                a.pipe(Vermilion,rim,.021f);
            });
        }
    } else {
        for (const float side:{-1.f,1.f}) {
            if (pocket && side>0.f) continue;
            const float x=commonWidth*side*.69f;
            const auto seat=ground(x,-commonDepth*.85f,.065f);
            const float yaw=std::atan2(plot.front.x,plot.front.z)+rf::pi;
            constexpr Color wood{.82f,.62f,.42f,1};
            if (!physics) continue;
            const float height=pocket?.88f:.91f;
            const auto appearance=a.roadsideProp(seat+V3{0,height*.5f,0},{1.82f,height,.60f},yaw,
                RoadsideKind::Bench);
            placeFixture(pocket?PocketBench:Bench,seat,yaw,appearance,[&] {
                if (pocket) {
                    for (const float leg:{-.61f,.61f})
                        a.cube(CastIron,{leg,.23f,0},{.083f,.46f,.33f},wood);
                    a.cube(Timber,{0,.47f,0},{1.6f,.078f,.46f},wood);
                    a.cube(Timber,{0,.71f,-.18f},{1.6f,.32f,.11f},wood);
                } else pavementBench(a,{},0.f,wood);
            });
        }
    }
    if (physics && plaza) {
        const float width=std::min(5.1f,halfWidth-3.1f);
        const auto point=ground(-.57f*halfWidth,halfDepth-1.6f,1.21f+width*.25f);
        plazaDisplay(a,point,plot.front,width,seed/4u,false);
        a.flush(SceneryLayer::PublicSpace);
    }
    if (physics && !pocket && halfWidth>5.6f) {
        const float offset=std::max(commonWidth+.9f,halfWidth-2.4f);
        if (offset<halfWidth-1.f) {
            const auto p=ground(offset,-halfDepth*.49f);
            tree(a,p,3.6f+random01(seed+733u)*1.6f,random01(seed+6201u));
        }
    }
    if (!visuals) {
        a.flush();
        return;
    }
    if (!pocket) {
        const auto rear=ground(-halfWidth*.66f,-halfDepth*.82f);
        foliageCluster(a,rear+V3{0,.45f,0},1.04f,seed+831u,{.65f,.84f,.55f,1});
    } else {
        static const Mesh shrub=gfx::makeSphere(6,3);
        const auto bed=ground(halfWidth*.68f,-halfDepth*.64f);
        a.bucket[Foliage].add(shrub,rf::compose(bed+V3{0,.26f,0},{},{.82f,.52f,.72f}),
            {.77f,.89f,.55f,1});
    }
    a.flush();
}

} // namespace relay::scenery
