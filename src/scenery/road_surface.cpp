#include "road_surface.hpp"
#include "art.hpp"
#include "road_markings.hpp"

#include <algorithm>

namespace relay::scenery {

V3 asphaltUV(V3 p) {
    // Aggregate has an affine world projection. Both sides of a clipped or
    // tessellated edge interpolate the same UV, even with other vertex spacing.
    constexpr float along=.917f/asphaltTileMetres,across=.399f/asphaltTileMetres;
    return {p.x*along+p.z*across,0.f,p.z*along-p.x*across};
}

float asphaltWeather(float x,float z,uint32_t seed) {
    const int column=int(std::floor(x)),row=int(std::floor(z));
    const float u=smooth(x-float(column)),v=smooth(z-float(row));
    const auto sample=[seed](int a,int b) {
        return random01(seed+uint32_t(a)*713381u+uint32_t(b)*1281691u);
    };
    return rf::mix(rf::mix(sample(column,row),sample(column+1,row),u),
                   rf::mix(sample(column,row+1),sample(column+1,row+1),u),v);
}

float asphaltTireWear(float laneOffset,float laneWidth) {
    const float lateral=std::abs(std::remainder(laneOffset,laneWidth));
    // Keep distinct wheel tracks, with lighter polishing between them. Scale
    // their spread down on narrow streets without stretching the aggregate.
    const float axleHalf=std::min(.78f,laneWidth*.24f);
    const float tracks=1.f-smooth(std::abs(lateral-axleHalf)/.64f);
    const float laneMiddle=1.f-smooth(lateral/(laneWidth*.5f));
    return .24f+.68f*tracks+.08f*laneMiddle;
}

Color asphaltFinish(V3 p,float wear,float shoulder,float rural,float drainage,float surfaceAge) {
    // Broad age gradients, small resurfacings and lane wear are fixed in the world,
    // independent of the fine stone texture and its current mip level.
    const float age=asphaltWeather((p.x+.28f*p.z)*.009f,(p.z-.13f*p.x)*.012f,33547u);
    const float binder=asphaltWeather((p.x-.51f*p.z)*.053f,(p.z+.27f*p.x)*.044f,61231u);
    const float repairs=asphaltWeather((p.x+.32f*p.z)*.031f,(p.z-.21f*p.x)*.068f,51791u);
    const float patch=smooth((.65f*repairs+.35f*age-.62f)/.20f);
    const float seam=4.f*patch*(1.f-patch);
    const float dust=shoulder*(.25f+.57f*rural)*(.43f+.57f*binder);
    const float polished=wear*(.68f+.32f*binder)*(1.f-.62f*patch);
    const float aggregate=asphaltWeather(p.x*.122f+p.z*.083f,p.z*.18f-p.x*.06f,71237u);
    const float fade=(age-.5f)*.156f+(binder-.5f)*.046f+(aggregate-.5f)*.052f;
    const float tar=.065f*seam*(.4f+.6f*aggregate);
    const float runoff=drainage*(.56f+.44f*binder);
    const float lightness=1.f+surfaceAge+fade-.188f*patch-tar-.235f*polished-.027f*shoulder-.17f*runoff;
    // Opaque asphalt uses vertex alpha for large-scale water collection. A value
    // of one stays neutral for old meshes and opaque materials without a field.
    const float catchment=std::clamp(.42f+.23f*aggregate+.14f*binder+.27f*seam+
        .22f*polished+.31f*runoff-.21f*patch-.30f*surfaceAge,.12f,.97f);
    return {lightness+.17f*surfaceAge+.080f*dust+.013f*runoff,
            lightness*(.996f+.007f*patch)+.041f*dust+.006f*runoff,
            lightness*(.990f+.012f*patch)-.020f*dust-.013f*runoff-.13f*surfaceAge,catchment};
}

gfx::Vertex roadPaintVertex(V3 point,V3 normal,Color paint,float abrasion) {
    // Keep the baked flakes and exposed asphalt fixed through curves, independent of the marking's polygons.
    const auto uv=asphaltUV(point)*(asphaltTileMetres/4.2f);
    const float wear=asphaltWeather(point.x*.057f,point.z*.061f,79163u);
    const float survivingPaint=1.f-(.052f+.33f*abrasion)*(.26f+.74f*wear);
    return {point,normal,colored(paint,survivingPaint),uv.x,uv.z};
}

std::vector<AsphaltRepair> planAsphaltRepairs(const CityLayout& city) {
    std::vector<AsphaltRepair> result;
    const auto& streets=city.streets();
    for (unsigned id=0;id<streets.size();++id) {
        const auto& road=streets[id];
        if (road.rampDirection || (road.kind!=StreetKind::Avenue && road.kind!=StreetKind::Local)) continue;
        const float spacing=rf::mix(36.f,87.f,random01(id*521u+107u));
        const float first=city.junctions()[road.junctions[0]].radius+14.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-14.f;
        for (unsigned slot=0;;++slot) {
            const auto key=id*3517u+slot*9719u+4319u;
            const float s=first+(float(slot)+rf::mix(.17f,.72f,random01(key)))*spacing;
            if (s>=last) break;
            const bool forward=random01(key+41u)>.5f;
            const unsigned lane=(key/17u)%road.lanesPerDirection();
            const float width=road.laneWidth();
            const float offset=road.laneCenter(forward,lane)+rf::mix(-.20f,.20f,random01(key+61u))*width;
            const float halfWidth=width*rf::mix(.18f,.31f,random01(key+79u));
            const float halfLength=rf::mix(1.05f,4.2f,random01(key+109u));
            if (!markingAreaFits(city,id,s-halfLength,s+halfLength,offset-halfWidth,offset+halfWidth))
                continue;

            const auto at=[&](float length,float across) { return road.at(s+length,offset+across*halfWidth); };
            const std::array corners{
                at(-halfLength,-.89f),at(halfLength*.91f,-1.f),at(halfLength,.82f),at(-halfLength*.93f,1.f)
            };
            auto low=corners.front(),high=low;
            for (const auto p:corners) {
                low.x=std::min(low.x,p.x);
                low.z=std::min(low.z,p.z);
                high.x=std::max(high.x,p.x);
                high.z=std::max(high.z,p.z);
            }
            result.push_back({corners,low,high,rf::mix(.84f,.94f,random01(key+373u))});
        }
    }
    // Plan in street coordinates only. The motorway deck and its ramps are
    // separate meshes. Also exclude their reserved footprints at street level.
    for (unsigned id=0;id<streets.size();++id) {
        const auto& road=streets[id];
        if ((road.kind!=StreetKind::Avenue && road.kind!=StreetKind::Local) ||
            road.rampDirection || road.airportAccess || road.airportExpress || road.circleRadius>0.f) continue;
        const float first=city.junctions()[road.junctions[0]].radius+10.f;
        const float last=road.length-city.junctions()[road.junctions[1]].radius-10.f;
        if (last-first<8.f) continue;
        const auto start=result.size();
        const unsigned base=id*0x9e3779b9u+0x129d21u;
        const auto add=[&](unsigned key,float station,bool cover) {
            const unsigned lane=(key>>9u)%road.lanesPerDirection();
            const auto across=road.laneCenter(random01(key+41u)>.5f,lane)+
                (random01(key+73u)-.5f)*road.laneWidth()*(cover?.19f:.63f);
            const auto center=road.at(station,across);
            const float length=cover?manholeSpan*(1.f-2.f*inlayMargin):rf::mix(2.4f,4.90f,random01(key+155u));
            const float width=cover?length:length*rf::mix(.54f,1.0f,random01(key+212u));
            const float radius=.5f*std::hypot(length,width);
            // Sparse wear on quieter roads. Service lids are city-only.
            if ((road.outskirts || city.landUse(center)!=LandUse::City) &&
                (cover || random01(key+100u)>.22f)) return;
            if (city.highway().reserves(center,radius+.15f)) return;
            if (cover && (city.occupiesService(center,1.f) || city.nearestRoad(center).street!=id)) return;
            if (!markingAreaFits(city,id,station-radius,station+radius,across-radius,across+radius)) return;
            for (auto k=start;k<result.size();++k) {
                const auto& other=result[k];
                if (rf::flatDistance(center,(other.low+other.high)*.5f)<radius+1.25f) return;
            }
            const float angle=random01(key+311u)*2.f*rf::pi;
            const auto u=V3{std::cos(angle),0,std::sin(angle)}*(width*.5f);
            const auto v=V3{-std::sin(angle),0,std::cos(angle)}*(length*.5f);
            const V3 bounds{std::abs(u.x)+std::abs(v.x),0,std::abs(u.z)+std::abs(v.z)};
            const unsigned variant=static_cast<unsigned>(random01(key+743u)*(cover?4.f:12.f));
            result.push_back({{center-u-v,center+u-v,center+u+v,center-u+v},center-bounds,center+bounds,
                rf::mix(.84f,1.12f,random01(key+18u)),cover?variant:4u+variant});
        };
        // One run of utilities per block. Jittered gaps avoid regular lines of
        // repeated covers, with most lids between the two wheel tracks.
        if (random01(base+31u)<(road.kind==StreetKind::Avenue?.92f:.72f)) {
            const auto count=1u+unsigned((last-first)/96.f);
            for (unsigned i=0;i<count;++i) {
                const auto key=base+12547u*i;
                add(key,rf::mix(first,last,(float(i)+.19f+.62f*random01(key))/float(count)),true);
            }
        }
        const float gap=rf::mix(25.f,48.f,random01(base+538u));
        for (unsigned i=0;;++i) {
            const auto key=base+79291u*i+3223u;
            const float station=first+(float(i)+.17f+.63f*random01(key))*gap;
            if (station>=last) break;
            add(key,station,false);
        }
    }
    return result;
}

void projectAsphaltRepair(Mesh& out,std::span<const gfx::Vertex> pavement,const AsphaltRepair& repair) {
    const auto interpolate=[](const gfx::Vertex& a,const gfx::Vertex& b,float t) {
        const Color color{rf::mix(a.c.r,b.c.r,t),rf::mix(a.c.g,b.c.g,t),rf::mix(a.c.b,b.c.b,t),rf::mix(a.c.a,b.c.a,t)};
        return gfx::Vertex{rf::mix(a.p,b.p,t),rf::mix(a.n,b.n,t),color,rf::mix(a.u,b.u,t),rf::mix(a.v,b.v,t)};
    };
    const auto determinant=[](V3 a,V3 b) { return a.x*b.z-a.z*b.x; };
    const float winding=std::copysign(1.f,determinant(repair.corners[1]-repair.corners[0],
        repair.corners[2]-repair.corners[1]));
    for (std::size_t n=0;n+2<pavement.size();n+=3) {
        const auto& a=pavement[n];
        const auto& b=pavement[n+1];
        const auto& c=pavement[n+2];
        if (std::max({a.p.x,b.p.x,c.p.x})<=repair.low.x || std::min({a.p.x,b.p.x,c.p.x})>=repair.high.x ||
            std::max({a.p.z,b.p.z,c.p.z})<=repair.low.z || std::min({a.p.z,b.p.z,c.p.z})>=repair.high.z) continue;

        // Clip the actual pavement triangles so the overlay follows both the road grade and the terrain LOD.
        std::array<gfx::Vertex,7> shape{a,b,c};
        unsigned count=3;
        for (unsigned side=0;side<repair.corners.size() && count>=3;++side) {
            const auto origin=repair.corners[side],edge=repair.corners[(side+1u)%repair.corners.size()]-origin;
            const auto distance=[&](V3 p){return winding*determinant(edge,p-origin);};
            std::array<gfx::Vertex,7> clipped{};
            unsigned next=0;
            for (unsigned i=0;i<count;++i) {
                const auto& start=shape[(i+count-1u)%count];
                const auto& end=shape[i];
                const float from=distance(start.p),to=distance(end.p);
                if ((from<0.f && to>0.f) || (from>0.f && to<0.f)) {
                    // Visit shared cut edges in the same order to keep adjoining triangles watertight.
                    clipped[next++]=from<to?interpolate(start,end,from/(from-to)):
                        interpolate(end,start,to/(to-from));
                }
                if (to>=0.f) clipped[next++]=end;
            }
            count=next;
            shape=clipped;
        }
        for (unsigned i=0;i<count;++i) {
            auto& v=shape[i];
            if (repair.inlay()) {
                const auto axis=[&](unsigned corner) {
                    const auto span=repair.corners[corner]-repair.corners[0];
                    const float t=rf::clamp(rf::dot(v.p-repair.corners[0],span)/rf::dot(span,span));
                    return rf::mix(inlayMargin,1.f-inlayMargin,t);
                };
                // Project after clipping, so a detail crossing two tiles shares
                // the same UV and follows both coarse and fine pavement slopes.
                v.u=(float(repair.atlasTile%4u)+axis(1))*.25f;
                v.v=(float(repair.atlasTile/4u)+axis(3))*.25f;
                v.p.y+=repair.manhole()?.009f:.007f;
                const float value=repair.shade*(.66f+.34f*v.c.g);
                v.c={value,value,value,1.f};
                continue;
            }
            v.p.y+=.004f;
            v.c=colored(v.c,repair.shade);
            v.c.a*=.72f;
        }
        for (unsigned i=2;i<count;++i)
            if (rf::length(rf::cross(shape[i-1].p-shape[0].p,shape[i].p-shape[0].p))>1.e-5f)
                out.insert(out.end(),{shape[0],shape[i-1],shape[i]});
    }
}

} // namespace relay::scenery
