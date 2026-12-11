#include "roadside_audio.hpp"
#include "open_world.hpp"

#include <frontier/math.hpp>

#include <cmath>
#include <span>

namespace relay {
namespace {
struct Resonance { float hz, amplitude, decay; };
struct ImpactSound {
    float length, thud, crack, ring, fragments;
    unsigned fragmentCount;
    std::array<Resonance,4> modes;
};

// A wide initial blow excites the housing and faster material-specific breakup.
constexpr std::array sounds{
    ImpactSound{.47f,.29f,.22f,.73f,.16f,2u,
        {{{108,.46f,23},{372,.66f,16},{827,.40f,22},{1687,.24f,29}}}}, // Sheet metal sign.
    ImpactSound{.36f,.61f,.22f,.64f,.35f,4u,
        {{{101,.72f,33},{231,.58f,25},{527,.39f,34},{1081,.23f,50}}}}, // Bin wall and lid.
    ImpactSound{.31f,.70f,.42f,.48f,.20f,3u,
        {{{132,.72f,37},{284,.59f,43},{563,.29f,62},{956,.14f,80}}}}, // Timber and cast iron feet.
    ImpactSound{.55f,.39f,.39f,.50f,1.08f,12u,
        {{{86,.54f,24},{267,.57f,21},{615,.34f,29},{1555,.16f,43}}}}, // Shelter frame and safety glass.
    ImpactSound{.43f,.38f,.34f,.65f,.35f,5u,
        {{{116,.60f,28},{326,.63f,18},{761,.35f,27},{1382,.21f,33}}}}, // Signal pole and housing.
    ImpactSound{.53f,.43f,.24f,.78f,.42f,5u,
        {{{79,.64f,21},{249,.59f,17},{581,.43f,22},{1147,.23f,35}}}}, // Lamp pole and lens.
};
static_assert(sounds.size()==roadsideSoundKinds && sounds.size()==unsigned(RoadsideKind::StreetLight)+1u);

float noise(std::uint32_t& seed) {
    seed^=seed<<13u;
    seed^=seed>>17u;
    seed^=seed<<5u;
    return float(seed>>8u)*(2.f/16777216.f)-1.f;
}

jsd::audio::PcmBuffer record(const ImpactSound& sound,unsigned kind,bool settling) {
    constexpr unsigned rate=32000u;
    const float duration=sound.length*(settling?.86f:1.f);
    jsd::audio::PcmBuffer pcm{rate,std::vector<std::int16_t>(unsigned(duration*rate))};
    struct Fragment { float time, amplitude, pitch; };
    std::array<Fragment,12> fragments{};
    std::uint32_t seed=0x5ca51ab7u+7919u*kind+unsigned(settling)*2671u;
    const auto count=std::min(unsigned(fragments.size()),sound.fragmentCount);
    for (unsigned i=0;i<count;++i) {
        const float fraction=float(i)/float(count);
        fragments[i]={.025f+.174f*fraction+.011f*noise(seed),.48f-.24f*fraction+.14f*noise(seed),
            1200.f+1320.f*float(i%4u)+210.f*noise(seed)};
    }
    float slow=0.f,fast=0.f;
    for (unsigned i=0;i<pcm.samples.size();++i) {
        const float t=float(i)/float(rate);
        const float raw=noise(seed);
        slow+=(raw-slow)*.063f;
        fast+=(raw-fast)*.58f;
        float ring=0.f;
        for (const auto& mode:sound.modes) {
            ring+=std::sin(2.f*rf::pi*mode.hz*(settling?.88f:1.f)*t)*mode.amplitude*
                std::exp(-t*mode.decay*(settling?1.19f:1.f));
        }
        float scatter=0.f;
        for (const auto& fragment:std::span(fragments).first(count)) {
            const float age=t-fragment.time;
            if (age<0.f || age>.076f) continue;
            const float envelope=rf::clamp(age/.0012f)*std::exp(-age*101.f);
            scatter+=fragment.amplitude*envelope*((fast-slow)*.67f+
                .14f*std::sin(2.f*rf::pi*fragment.pitch*age));
        }
        const float strike=sound.thud*slow*std::exp(-t*55.f)+sound.crack*(fast-slow)*std::exp(-t*105.f);
        const float envelope=rf::clamp(t/.0022f)*rf::clamp((duration-t)/.021f);
        const float response=(strike+sound.ring*ring*.57f+sound.fragments*scatter*.43f)*envelope;
        pcm.samples[i]=std::int16_t(std::lround(32760.f*.77f*std::tanh(response)));
    }
    return pcm;
}
}

RoadsideSounds makeRoadsideSounds() {
    RoadsideSounds bank;
    for (unsigned kind=0;kind<sounds.size();++kind) {
        bank[kind][0]=record(sounds[kind],kind,false);
        bank[kind][1]=record(sounds[kind],kind,true);
    }
    return bank;
}
}
