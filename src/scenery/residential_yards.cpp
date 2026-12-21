#include "residential_yards.hpp"
#include "city/southern_ridge.hpp"

namespace relay::scenery {
namespace {

constexpr Color lawn{.84f,.90f,.77f,1},paver{.75f,.71f,.64f,1},bark{.66f,.55f,.42f,1};
const auto& gardenPlants() {
    static const Mesh mesh=gfx::makeSphere(7,4);
    return mesh;
}

constexpr Color hedge{.53f,.67f,.46f,1},mulch{.73f,.63f,.50f,1};

class Garden {
public:
    Garden(Art& art,const CityLayout& city,const Parcel& house) : art_(art),city_(city),house_(house) {}

    V3 at(float x,float z,float lift=0.f) const {
        const auto point=house_.at(x,z);
        return {x,art_.pavingGrid.elevation(city_,point)-house_.center.y+lift,z};
    }

    void surface(Finish finish,float left,float right,float near,float far,Color color,float height) {
        if (right-left<.16f || far-near<.16f) return;
        const int rows=int(std::ceil((far-near)/1.70f)),columns=int(std::ceil((right-left)/2.20f));
        const auto point=[&](int column,int row) {
            const float u=float(column)/float(columns),v=float(row)/float(rows);
            const float x=rf::mix(left,right,u),z=rf::mix(near,far,v);
            return gfx::Vertex{at(x,z,height),{0,1,0},color,x*.82f,z*.82f};
        };
        for (int row=0;row<rows;++row) for (int column=0;column<columns;++column)
            art_.bucket[finish].smoothQuad(point(column,row),point(column,row+1),point(column+1,row+1),
                point(column+1,row));
    }

    void frontLawn(Finish finish,float side,float near,float far,float door,float curb,float halfPath) {
        const float edge=std::copysign(halfPath,-side);
        const auto boundary=[&](float path) { return std::clamp(path+edge,-std::abs(side),std::abs(side)); };
        const int strips=std::max(2,int(std::ceil((far-near)/1.5f)));
        const auto point=[&](int row,float across) {
            const float length=float(row)/float(strips);
            const float x=rf::mix(side,boundary(rf::mix(door,curb,length)),across);
            const float z=rf::mix(near,far,length);
            return gfx::Vertex{at(x,z,.022f),{0,1,0},lawn,x*.82f,z*.82f};
        };
        for (int row=0;row<strips;++row)
            art_.bucket[finish].smoothQuad(point(row,0),point(row+1,0),point(row+1,1),point(row,1));
    }

    void border(Finish finish,V3 first,V3 last,float width,float height,Color color) {
        art_.beam(finish,first,last,width,height,color);
    }

    void fencePanel(V3 first,V3 last,float height,Color color) {
        const auto across=last-first;
        const auto normal=rf::normalized(rf::cross(across,V3{0,1,0}));
        const V3 top{0,height,0};
        art_.bucket[YardCedar].quad(first,last,last+top,first+top,color,normal);
    }

    void shrub(float x,float z,float width,float height,Color color) {
        const auto base=at(x,z,height*.42f);
        art_.bucket[HedgeLeaves].add(gardenPlants(),rf::compose(base,{},{width,height,width*.72f}),color);
    }

private:
    Art& art_;
    const CityLayout& city_;
    const Parcel& house_;
};

} // namespace

void buildResidentialYards(Art& art,const CityLayout& city,const Parcel& house,const ResidentialYards& yard,
                           const Frontage& frontage,const BuildingDesign& design,unsigned seed) {
    placeParcel(art,house,SceneryLayer::PublicSpace,[&] {
        Garden garden(art,city,house);
        const float side=house.width*.5f+.18f;
        const float front=house.depth*.5f,rear=-front;
        const float frontEdge=front+yard.frontDepth,backEdge=rear-yard.backDepth;
        const float door=rf::dot(frontage.line.door-house.center,house.right);
        const float curb=rf::dot(frontage.line.sidewalk-house.center,house.right);
        const float run=rf::dot(frontage.line.sidewalk-frontage.line.door,house.front);
        const float frontPath=rf::mix(door,curb,rf::clamp(yard.frontDepth/run));
        const float pathHalf=frontage.walk.width*.5f+.20f;
        const auto tint=buildingFacadeAppearance(design,seed).color;
        const auto paving=seed%3u==0u?YardPavers:seed%3u==1u?PromenadeFlags:Boardwalk;
        const auto grass=city.landUse(house.center)==LandUse::Orchard?OrchardLawn:Lawn;

        // Leave space for the actual door-to-sidewalk path. Keep the two
        // strips grounded even where the sidewalk climbs past the building.
        for (const float x:{-side,side})
            garden.frontLawn(grass,x,front+.075f,frontEdge,door,frontPath,pathHalf);
        garden.surface(grass,-side,side,backEdge,rear-.16f,lawn,.022f);

        const float flowerSide=(door+frontPath)>.02f?-1.f:1.f;
        const float bed=flowerSide*(side*.66f);
        const float near=front+std::min(.45f,yard.frontDepth*.25f);
        const float bedDepth=std::min(1.05f,yard.frontDepth*.64f);
        garden.surface(YardMulch,bed-1.10f,bed+1.10f,near,near+bedDepth,mulch,.042f);
        garden.border(paving,garden.at(bed-1.1f,near+bedDepth,.068f),
            garden.at(bed+1.1f,near+bedDepth,.068f),.12f,.10f,paver);
        for (int plant=-1;plant<=1;++plant) {
            const float x=bed+float(plant)*.62f;
            garden.shrub(x,near+bedDepth*.51f,.53f,.49f,hedge);
            art.bucket[FlowerPetals].add(gardenPlants(),
                rf::compose(garden.at(x+.16f,near+bedDepth*.48f,.33f),{},{.20f,.17f,.20f}),
                seed%2u?Color{.86f,.53f,.48f,1}:Color{.97f,.82f,.47f,1});
        }
        // A short entry marker and evergreen at the street edge leave the gate open.
        const float marker=flowerSide*(side-.27f),verge=frontEdge-.24f;
        art.cube(Timber,garden.at(marker,verge,.43f),{.10f,.86f,.10f},bark);
        art.cube(PaintedCladding,garden.at(marker,verge,.87f),{.29f,.22f,.33f},colored(tint,.71f));
        if (std::abs(-marker-frontPath)>pathHalf+.40f) garden.shrub(-marker,verge,.69f,.59f,hedge);

        const float terrace=std::min(3.1f,yard.backDepth-.74f);
        const bool ridge=southern::inHills(house.center.x,house.center.z);
        const float patio=ridge?std::min(2.35f,side-1.95f):std::min(2.35f,side*.73f);
        float deck=0.f;
        if (ridge) {
            // A level cut-stone terrace on the downhill side, with the
            // supporting wall buried below the lowest of the four corners.
            float bottom=garden.at(0,rear-terrace).y;
            deck=bottom;
            for (float x:{-patio,0.f,patio}) for (float z:{rear-terrace,rear-.5f*terrace,rear}) {
                const auto ground=garden.at(x,z).y;
                deck=std::max(deck,ground);
                bottom=std::min(bottom,ground);
            }
            deck+=.14f;
            bottom-=.23f;
            const float mid=rear-terrace*.5f;
            art.cube(FoundryStone,{0,(bottom+deck-.064f)*.5f,mid},
                {2.f*patio,deck-bottom-.064f,terrace},colored(tint,.72f));
            art.cube(paving,{0,deck-.032f,mid},{2.f*patio+.09f,.064f,terrace+.05f},paver);
            if (deck-bottom>.95f) {
                for (float x:{-patio+.07f,0.f,patio-.07f})
                    art.cube(AnodizedTrim,{x,deck+.48f,rear-terrace+.07f},{.064f,.96f,.064f});
                art.cube(Timber,{0,deck+.96f,rear-terrace+.07f},{2.f*patio,.082f,.085f},bark);
                art.cube(SatinGlass,{0,deck+.48f,rear-terrace+.07f},{2.f*patio-.17f,.83f,.035f});
            }
        } else garden.surface(paving,-patio,patio,rear-terrace,rear-.12f,paver,.046f);
        const float fenceZ=backEdge+.19f;
        const float fenceHeight=seed%3u==0u?.90f:1.32f;
        const auto makeFence=[&](V3 left,V3 right) {
            const int bays=std::max(1,int(std::ceil(rf::flatDistance(left,right)/2.1f)));
            for (int bay=0;bay<=bays;++bay) {
                const auto p=rf::mix(left,right,float(bay)/float(bays));
                art.cube(Timber,garden.at(p.x,p.z,fenceHeight*.50f),{.13f,fenceHeight,.13f},bark);
                if (bay==bays) break;
                const auto q=rf::mix(left,right,float(bay+1)/float(bays));
                if (seed%3u) {
                    const auto a=garden.at(p.x,p.z,.075f),b=garden.at(q.x,q.z,.075f);
                    garden.fencePanel(a,b,fenceHeight*.86f,colored(tint,.83f));
                    garden.border(Timber,a+V3{0,fenceHeight*.86f,0},b+V3{0,fenceHeight*.86f,0},
                        .088f,.061f,bark);
                } else {
                    const auto center=(p+q)*.5f;
                    garden.shrub(center.x,center.z,std::max(.68f,rf::flatDistance(p,q)*1.10f),1.08f,hedge);
                }
            }
        };
        makeFence({-side+.21f,0,fenceZ},{side-.21f,0,fenceZ});
        for (const float x:{-side+.21f,side-.21f})
            if (seed%3u) makeFence({x,0,fenceZ},{x,0,rear+.06f});
        const float featureZ=rear-terrace*.66f;
        const float offsetX=ridge?std::min(patio*.57f,patio-.88f):patio*.57f;
        const float featureX=seed%2u?offsetX:-offsetX;
        const auto feature=ridge?V3{featureX,deck,featureZ}:garden.at(featureX,featureZ,.045f);
        if (seed%3u==0u) {
            const auto leg=feature+V3{0,.33f,0};
            art.cyl(Galvanized,leg,{.11f,.66f,.11f},colored(tint,.56f));
            art.cyl(Timber,feature+V3{0,.70f,0},{.91f,.062f,.91f},bark);
            for (const float offset:{-.67f,.67f}) {
                if (ridge) art.cube(Galvanized,feature+V3{offset,.17f,0},{.09f,.35f,.09f});
                art.cube(Timber,feature+V3{offset,.38f,0},{.35f,.078f,.36f},bark);
            }
        } else {
            for (const float offset:{-.59f,.59f})
                art.cube(Galvanized,feature+V3{offset,.21f,0},{.075f,.42f,.38f});
            art.cube(Timber,feature+V3{0,.44f,0},{1.45f,.070f,.46f},bark);
            art.cube(Timber,feature+V3{0,.74f,-.21f},{1.45f,.34f,.060f},bark);
        }
        const float raised=flowerSide*(ridge?side-1.05f:side*.68f);
        auto soil=garden.at(raised,rear-std::min(yard.backDepth*.64f,2.1f));
        float sink=0.f;
        if (ridge) {
            float bottom=soil.y;
            for (float x:{-.7f,.7f}) for (float z:{-.41f,.41f}) {
                const auto y=garden.at(raised+x,soil.z+z).y;
                soil.y=std::max(soil.y,y);
                bottom=std::min(bottom,y);
            }
            sink=soil.y-bottom+.06f;
        }
        art.cube(Timber,soil+V3{0,.18f-.5f*sink,0},{1.40f,.36f+sink,.81f},bark);
        art.cube(YardMulch,soil+V3{0,.366f,0},{1.26f,.018f,.67f},mulch);
        for (const float x:{-.40f,0.f,.40f}) {
            art.bucket[HedgeLeaves].add(gardenPlants(),rf::compose(soil+V3{x,.49f,0},{},{.31f,.29f,.35f}),hedge);
        }
    });
}

} // namespace relay::scenery
