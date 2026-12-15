#include "airport_art.hpp"
#include "airport/air_traffic.hpp"

namespace relay::scenery {
namespace {

using namespace airfield;

constexpr Color fuselage{.89f,.91f,.92f,1}, trim{.56f,.62f,.67f,1}, glass{.073f,.15f,.23f,1},
    rubber{.061f,.065f,.067f,1},chrome{.67f,.72f,.73f,1},intake{.092f,.105f,.122f,1};

struct Section { float station,width,height,lift; };
constexpr std::array body{
    Section{-18.3f,.10f,.13f,.61f}, Section{-16.75f,.66f,.55f,.48f},
    Section{-12.9f,1.56f,1.65f,.14f},Section{-9.8f,1.96f,1.99f,0.f},
    Section{10.9f,1.96f,1.99f,0.f}, Section{13.9f,1.79f,1.75f,-.08f},
    Section{16.6f,1.13f,1.28f,-.18f}, Section{18.1f,.42f,.48f,-.23f},
    Section{18.7f,.06f,.075f,-.26f}
};
constexpr float fuselageY=3.63f;

void skin(MeshBuilder& mesh,V3 center,std::span<const Section> profile,unsigned slices,Color color) {
    const auto at=[&](Section ring,unsigned side) {
        const float u=float(side)*2.f*rf::pi/float(slices);
        return center+V3{ring.width*std::cos(u),ring.lift+ring.height*std::sin(u),ring.station};
    };
    for (unsigned section=1;section<profile.size();++section) for (unsigned side=0;side<slices;++side) {
        const auto p=at(profile[section-1u],side),q=at(profile[section-1u],side+1u);
        const auto r=at(profile[section],side+1u),s=at(profile[section],side);
        const float angle=(float(side)+.5f)*2.f*rf::pi/float(slices);
        mesh.quad(p,q,r,s,color,{std::cos(angle),std::sin(angle),0});
    }
    for (const bool front:{false,true}) {
        const auto end=front?profile.back():profile.front();
        for (unsigned i=0;i<slices;++i)
            mesh.triangle(center+V3{0,end.lift,end.station},at(end,i),at(end,i+1u),color,{0,0,front?1.f:-1.f});
    }
}

void foil(MeshBuilder& mesh,std::array<V3,4> perimeter,float thickness,Color shade,V3 normal) {
    const auto bias=normal*thickness*.5f;
    mesh.quad(perimeter[0]+bias,perimeter[1]+bias,perimeter[2]+bias,perimeter[3]+bias,shade,normal);
    mesh.quad(perimeter[3]-bias,perimeter[2]-bias,perimeter[1]-bias,perimeter[0]-bias,shade,normal*-1.f);
    for (unsigned i=0;i<perimeter.size();++i) {
        const auto p=perimeter[i],q=perimeter[(i+1u)%perimeter.size()];
        mesh.quad(p-bias,q-bias,q+bias,p+bias,trim,rf::cross(q-p,normal));
    }
}

void flightSurfaces(MeshBuilder& mesh,bool high) {
    for (const float side:{-1.f,1.f}) {
        foil(mesh,{{{side*1.72f,2.51f,3.55f},{side*16.75f,4.10f,-4.88f},
            {side*17.06f,4.10f,-6.40f},{side*1.71f,2.47f,-5.62f}}},.355f,fuselage,up);
        foil(mesh,{{{side*16.67f,4.01f,-5.02f},{side*17.54f,5.87f,-6.22f},
            {side*17.70f,5.91f,-6.85f},{side*16.87f,4.06f,-6.57f}}},.13f,trim,east*side);
        foil(mesh,{{{side*.58f,4.01f,-12.1f},{side*5.45f,4.53f,-14.5f},
            {side*5.57f,4.53f,-16.25f},{side*.53f,3.99f,-16.94f}}},.18f,fuselage,up);
        if (!high) continue;
        mesh.quad({side*4.12f,2.91f,-4.41f},{side*14.64f,4.09f,-5.98f},{side*14.35f,4.10f,-6.31f},
            {side*4.11f,2.92f,-5.27f},trim,up);
        mesh.quad({side*13.8f,4.09f,-3.39f},{side*16.24f,4.29f,-4.76f},
            {side*16.39f,4.29f,-5.14f},{side*13.7f,4.09f,-3.97f},trim,up);
    }
    foil(mesh,{{{0,4.12f,-9.6f},{0,10.05f,-14.74f},{0,9.92f,-16.56f},{0,4.10f,-17.32f}}},
        .225f,trim,east);
}

void cockpitAndCabin(MeshBuilder& mesh,const Mesh& box) {
    for (const float side:{-1.f,1.f}) {
        const V3 front{side*.28f,4.47f,17.42f},tip{side*.84f,4.57f,16.92f};
        mesh.quad(front,tip,{side*1.17f,5.02f,15.55f},{side*.27f,4.98f,16.58f},glass,north);
        mesh.quad(tip,{side*1.44f,4.53f,15.36f},{side*1.48f,4.94f,14.73f},
            {side*1.17f,5.02f,15.55f},glass,east*side);
        for (float z=-9.65f;z<12.15f;z+=.69f) {
            if (std::abs(z-airport::doorZ)<.52f || std::abs(z+8.41f)<.62f) continue;
            const float edge=side*(z>10.9f?1.98f-(z-10.9f)*.075f:1.955f);
            mesh.box(box,{edge,4.32f,z},{.045f,.32f,.235f},glass);
        }
        // Flush fuselage door surrounds meet the telescoping jetway at the shared coordinate.
        for (float z:{airport::doorZ,-8.41f}) {
            mesh.box(box,{side*1.956f,airport::doorY+.86f,z},{.044f,1.80f,.91f},trim);
            mesh.box(box,{side*1.981f,airport::doorY+.86f,z},{.022f,1.69f,.83f},fuselage);
            mesh.box(box,{side*1.994f,airport::doorY+1.26f,z},{.016f,.27f,.18f},glass);
        }
        mesh.quad({side*1.963f,3.02f,-9.6f},{side*1.963f,3.02f,10.8f},
            {side*1.963f,3.18f,10.8f},{side*1.963f,3.18f,-9.6f},trim,east*side);
    }
}

void engines(MeshBuilder& mesh,const Mesh& box,bool high) {
    constexpr std::array fairing{Section{-1.65f,.67f,.65f,.02f},Section{-.70f,.94f,.91f,0},
        Section{1.05f,1.10f,1.085f,0},Section{1.77f,1.02f,1.02f,0}};
    for (const float side:{-1.f,1.f}) {
        const V3 center{side*5.60f,1.78f,1.31f};
        skin(mesh,center,fairing,high?22u:8u,trim);
        mesh.box(box,center+V3{0,.92f,-.21f},{.44f,1.22f,2.24f},fuselage);
        if (!high) continue;
        constexpr unsigned slices=22;
        const auto face=center+north*1.779f;
        for (unsigned i=0;i<slices;++i) {
            const float a=2.f*rf::pi*float(i)/float(slices),b=2.f*rf::pi*float(i+1u)/float(slices);
            const V3 p{std::cos(a),std::sin(a),0},q{std::cos(b),std::sin(b),0};
            mesh.quad(face+p*.918f,face+q*.918f,face+q*1.005f,face+p*1.005f,chrome,north);
            mesh.triangle(face,face+p*.919f,face+q*.919f,intake,north);
            if (i%2u==0u)
                mesh.triangle(face+north*.010f+(p+q)*.061f,face+north*.010f+p*.74f,
                    face+north*.010f+q*.54f,trim,north);
        }
    }
}

gfx::MeshId airframe(Art& a,bool high) {
    MeshBuilder mesh;
    if (high) {
        skin(mesh,{0,fuselageY,0},body,32u,fuselage);
        cockpitAndCabin(mesh,a.box);
    } else {
        const std::array simplified{body[0],body[2],body[3],body[4],body[6],body[8]};
        skin(mesh,{0,fuselageY,0},simplified,8u,fuselage);
    }
    flightSurfaces(mesh,high);
    engines(mesh,a.box,high);
    return a.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(mesh.vertices); });
}

gfx::MeshId landingGear(Art& a) {
    MeshBuilder gear;
    const auto tire=gfx::makeCylinder(16);
    for (const auto p:{V3{0,.43f,12.12f},V3{-2.45f,.53f,-1.69f},V3{2.45f,.53f,-1.69f}}) {
        const bool nose=p.x==0.f;
        const float shaft=nose?1.65f:1.18f;
        gear.beam(a.box,p+up*.02f,p+up*shaft,.14f,.17f,chrome);
        gear.beam(a.box,p+east*-.39f,p+east*.39f,.125f,.125f,chrome);
        for (float side:{-1.f,1.f}) {
            const float radius=nose?.42f:.52f;
            const Quat turn{0,0,.7071068f,.7071068f};
            gear.add(tire,rf::compose(p+east*(side*.27f),turn,{2.f*radius,.24f,2.f*radius}),rubber);
            gear.add(tire,rf::compose(p+east*(side*.394f),turn,{1.14f*radius,.045f,1.14f*radius}),chrome);
        }
    }
    return a.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(gear.vertices); });
}

gfx::MeshId extendingBridge(Art& a) {
    MeshBuilder mesh;
    mesh.box(a.box,{0,-1.14f,0},{.995f,.23f,2.39f},dark);
    mesh.box(a.box,{0,1.15f,0},{.995f,.32f,2.44f},chrome);
    for (const float side:{-1.f,1.f}) {
        mesh.box(a.box,{0,-.84f,side*1.14f},{.98f,.56f,.13f},trim);
        mesh.box(a.box,{0,.17f,side*1.137f},{.978f,1.46f,.125f},{.32f,.54f,.66f,1});
        for (const float x:{-.40f,-.17f,.17f,.40f})
            mesh.box(a.box,{x,.17f,side*1.214f},{.027f,1.51f,.105f},trim);
    }
    mesh.box(a.box,{-.495f,.02f,0},{.016f,2.52f,2.58f},rubber);
    mesh.box(a.box,{-.506f,.01f,0},{.012f,2.21f,1.77f},glass);
    return a.uploadToRenderer([&](auto& renderer) { return renderer.createMesh(mesh.vertices); });
}

} // namespace

void airportAircraft(Art& a) {
    a.art.aircraftModels={airframe(a,false),airframe(a,true)};
    a.art.aircraftGear=landingGear(a);
    a.art.jetwaySleeve=extendingBridge(a);
    for (const auto handle:a.art.aircraftModels) a.art.preparedMeshes.push_back(handle);
    a.art.preparedMeshes.push_back(a.art.aircraftGear);
    a.art.preparedMeshes.push_back(a.art.jetwaySleeve);
}

} // namespace relay::scenery
