#include "world_weather.hpp"
#include <istream>
#include <ostream>

namespace relay {
namespace {
struct Forecast {
    std::string_view name;
    float cloud,rain,fog,wind,shortest,longest;
};
constexpr std::array<Forecast,unsigned(Weather::Count)> forecasts{{
    {"Clear",.09f,0.f,.024f,2.8f,90.f,210.f},
    {"Overcast",.66f,0.f,.12f,4.2f,70.f,135.f},
    {"Showers",.79f,.48f,.24f,5.6f,54.f,124.f},
    {"Heavy rain",.95f,1.f,.56f,8.3f,42.f,102.f},
    {"Sea fog",.47f,0.f,.93f,1.1f,56.f,116.f}
}};
constexpr double transition=18.;

#ifndef NDEBUG
struct TimePreset {
    std::string_view name;
    float hour;
};
constexpr std::array<TimePreset,unsigned(DebugTimeOfDay::Count)> timePresets{{
    {"Live cycle",0.f}, {"Dawn 06:00",6.f}, {"Noon 12:00",12.f},
    {"Dusk 18:00",18.f}, {"Night 00:00",0.f}
}};
#endif

Weather selectNextWeather(Weather current,std::mt19937& random) {
    // Fair weather is the most probable outcome after unsettled conditions.
    auto weights=std::array{32u,6u,4u,2u,2u};
    static_assert(weights.size()==forecasts.size());
    const unsigned index=unsigned(current);
    unsigned total=0;
    weights[index]=0;
    for (const auto weight:weights) total+=weight;
    unsigned choice=std::uniform_int_distribution<unsigned>(0,total-1u)(random);
    for (unsigned candidate=0;candidate<weights.size();++candidate) {
        if (choice<weights[candidate]) return Weather(candidate);
        choice-=weights[candidate];
    }
    return Weather::Clear;
}

float smooth(float x) {
    const float p=rf::clamp(x);
    return p*p*(3.f-2.f*p);
}

float wetnessTarget(float rain) {
    return rf::clamp(.26f*smooth(rain/.16f)+.98f*rain);
}

const V3 celestialEast{std::cos(.54f),0.f,std::sin(.54f)};

V3 meridian(float rise) {
    const float horizontal=std::sqrt(1.f-rise*rise);
    return {-celestialEast.z*horizontal,rise,celestialEast.x*horizontal};
}

float dailyOrbit(float hours) { return (hours-6.f)*(rf::pi/12.f); }

// Keep the water retained on the road distinct from drops falling this frame.
// Integrate each interval analytically so a long frame drains the same amount
// as a series of short frames under the same conditions.
double advanceFilm(double wet,double dt,float rain,float cloud,float wind,float fog,float hours) {
    const double target=wetnessTarget(rain);
    if (wet==target) return wet;
    if (wet<target) {
        const double fill=.029+.079*rain;
        return wet+(wet-target)*std::expm1(-fill*dt);
    }
    // Runoff is proportional to excess water. Evaporation continues even
    // when the film is thin, so the dry state is reached in finite time.
    const double sun=std::max(0.f,std::sin(dailyOrbit(hours)));
    const double evaporation=(.0024+.00019*wind+.00285*sun*(1.-cloud))*(1.-.52*fog);
    constexpr double drainage=.0032;
    return std::max(target,wet+(wet-target+evaporation/drainage)*std::expm1(-drainage*dt));
}
}

std::string_view weatherName(Weather weather) { return forecasts[unsigned(weather)].name; }
#ifndef NDEBUG
std::string_view debugTimeName(DebugTimeOfDay time) { return timePresets[unsigned(time)].name; }
#endif

V3 WeatherFrame::sunDirection() const {
    const float orbit=dailyOrbit(hours);
    return celestialEast*std::cos(orbit)+meridian(.86f)*std::sin(orbit);
}

V3 WeatherFrame::moonDirection() const {
    // A night-favouring lunar cycle keeps the moon above the evening and late-night skyline.
    const double day=double(elapsedDays)+double(hours)/24.;
    const float monthlyPhase=float(2.*rf::pi*std::fmod(day,29.53)/29.53);
    const float lag=.38f+.21f*std::sin(monthlyPhase);
    const float orbit=dailyOrbit(hours)-rf::pi-lag;
    return celestialEast*std::cos(orbit)+meridian(.82f+.045f*std::cos(monthlyPhase))*std::sin(orbit);
}

Mat4 WeatherFrame::starOrientation() const {
    const auto polarAxis=rf::cross(celestialEast,meridian(.86f));
    const double day=double(elapsedDays)+double(hours)/24.;
    const float starAngle=float(-2.*rf::pi*std::fmod(day*1.0027379,1.));
    const float sine=std::sin(starAngle*.5f);
    return rf::compose({}, {polarAxis.x*sine,polarAxis.y*sine,polarAxis.z*sine,std::cos(starAngle*.5f)});
}

WorldWeather::WorldWeather(uint32_t seed,double startHour)
    : random_(seed),offset_(std::fmod(startHour,24.)*dayDuration/24.),
      length_(std::uniform_real_distribution<double>(forecasts[0].shortest,forecasts[0].longest)(random_)) {
    updateForecast();
}

void WorldWeather::updateForecast() {
    // Keep the generator state before the next draw so existing saves reconstruct the same forecast.
    auto preview=random_;
    next_=selectNextWeather(current_,preview);
}

void WorldWeather::setWeatherOverride(std::optional<Weather> weather) {
    if (weather==override_ || (weather && unsigned(*weather)>=forecasts.size())) return;
    // A rainy preset wets the surface immediately. Clearing the sky or
    // returning to automatic weather leaves the existing water in place.
    if (weather) {
        const double preset=wetnessTarget(forecasts[unsigned(*weather)].rain);
        retainedWater_=std::max(retainedWater_.value_or(wetness_),preset);
    }
    override_=weather;
}

void WorldWeather::toggleDayNight() {
#ifndef NDEBUG
    // Keep the older fixed time selector in sync if a developer locked the clock.
    switch (debugTime_) {
    case DebugTimeOfDay::Dawn: debugTime_=DebugTimeOfDay::Dusk; return;
    case DebugTimeOfDay::Dusk: debugTime_=DebugTimeOfDay::Dawn; return;
    case DebugTimeOfDay::Noon: debugTime_=DebugTimeOfDay::Night; return;
    case DebugTimeOfDay::Night: debugTime_=DebugTimeOfDay::Noon; return;
    default: break;
    }
#endif
    halfDayShifted_=!halfDayShifted_;
}

WeatherFrame WorldWeather::sample() const {
    const auto& a=forecasts[unsigned(previous_)];
    const auto& b=forecasts[unsigned(current_)];
    const float t=smooth(float(age_/std::min(transition,length_)));
    const float wind=rf::mix(a.wind,b.wind,t);
    const float heading=-.68f+.27f*std::sin(float(seconds_*.0107))+.18f*std::sin(float(seconds_*.061));
    const double start=offset_+dayDuration;
    const double clock=seconds_+start;
    const auto days=unsigned(std::floor(clock/dayDuration)-std::floor(start/dayDuration));
    // Shift only local time. Simulation seconds, the forecast, elapsed days,
    // traffic signal phases and the save timeline keep running independently.
    double local=std::fmod(clock,dayDuration);
    if (halfDayShifted_) local+=local<dayDuration*.5?dayDuration*.5:-dayDuration*.5;
    WeatherFrame frame{current_,seconds_,float(local*(24./dayDuration)),
        rf::mix(a.cloud,b.cloud,t),rf::mix(a.rain,b.rain,t),rf::mix(a.fog,b.fog,t),float(wetness_),
        {wind*std::cos(heading),0,wind*std::sin(heading)},next_,float(length_-age_),days};
#ifndef NDEBUG
    if (debugTime_!=DebugTimeOfDay::Live) frame.hours=timePresets[unsigned(debugTime_)].hour;
#endif
    if (retainedWater_) frame.wetness=float(*retainedWater_);
    if (override_) {
        const auto& preset=forecasts[unsigned(*override_)];
        frame.kind=frame.nextKind=*override_;
        frame.cloud=preset.cloud;
        frame.rain=preset.rain;
        frame.fog=preset.fog;
        frame.wind={preset.wind*std::cos(heading),0,preset.wind*std::sin(heading)};
        frame.secondsUntilChange=-1.f;
    }
    return frame;
}

void WorldWeather::nextEvent() {
    previous_=current_;
    current_=selectNextWeather(previous_,random_);
    const auto& event=forecasts[unsigned(current_)];
    length_=std::uniform_real_distribution<double>(event.shortest,event.longest)(random_);
    age_=0.;
    updateForecast();
}
void WorldWeather::advance(double seconds) {
    if (!std::isfinite(seconds) || seconds<=0.) return;
    while (seconds>0.) {
        const double untilEvent=std::min(seconds,length_-age_);
        const double blendDuration=std::min(transition,length_);
        // Sample weather transitions more often than the slow solar cycle.
        // Preview controls never change the saved timeline's subdivision.
        const double dt=age_<blendDuration?std::min({untilEvent,blendDuration-age_,.25}):
            std::min(untilEvent,1.);
        const auto& a=forecasts[unsigned(previous_)];
        const auto& b=forecasts[unsigned(current_)];
        const float t=smooth(float((age_+dt*.5)/blendDuration));
        const float rain=rf::mix(a.rain,b.rain,t);
        const float cloud=rf::mix(a.cloud,b.cloud,t);
        const float wind=rf::mix(a.wind,b.wind,t);
        const float fog=rf::mix(a.fog,b.fog,t);
        const float hour=float(std::fmod(offset_+dayDuration+seconds_+.5*dt,dayDuration)*(24./dayDuration));
        wetness_=advanceFilm(wetness_,dt,rain,cloud,wind,fog,hour);
        if (retainedWater_) {
            float localHour=hour+(halfDayShifted_?12.f:0.f);
#ifndef NDEBUG
            if (debugTime_!=DebugTimeOfDay::Live) localHour=timePresets[unsigned(debugTime_)].hour;
#endif
            if (override_) {
                const auto& preset=forecasts[unsigned(*override_)];
                retainedWater_=advanceFilm(*retainedWater_,dt,preset.rain,preset.cloud,preset.wind,preset.fog,localHour);
            } else {
                retainedWater_=advanceFilm(*retainedWater_,dt,rain,cloud,wind,fog,localHour);
                if (std::abs(*retainedWater_-wetness_)<.00001) retainedWater_.reset();
            }
        }
        seconds_+=dt;
        age_+=dt;
        seconds-=dt;
        if (length_-age_<1.e-8) nextEvent();
    }
}
void WorldWeather::write(std::ostream& out) const {
    out<<offset_<<' '<<seconds_<<' '<<age_<<' '<<length_<<' '<<unsigned(previous_)<<' '
        <<unsigned(current_)<<' '<<wetness_<<' '<<random_<<'\n';
}
bool WorldWeather::read(std::istream& in) {
    WorldWeather next(0);
    unsigned previous{},current{};
    if (!(in>>next.offset_>>next.seconds_>>next.age_>>next.length_>>previous>>current>>next.wetness_>>next.random_) ||
        !std::isfinite(next.offset_) || std::abs(next.offset_)>dayDuration ||
        !std::isfinite(next.seconds_) || next.seconds_<0. || next.seconds_>1e10 ||
        !std::isfinite(next.length_) || next.length_<=0. || next.length_>dayDuration ||
        !std::isfinite(next.age_) || next.age_<0. || next.age_>=next.length_ ||
        previous>=unsigned(Weather::Count) || current>=unsigned(Weather::Count) ||
        !std::isfinite(next.wetness_) || next.wetness_<0.f || next.wetness_>1.f) return false;
    next.previous_=Weather(previous);
    next.current_=Weather(current);
    next.updateForecast();
    *this=std::move(next);
    return true;
}
SignalAspect signalAspect(double seconds,unsigned junction,bool alternate) {
    constexpr double cycle=48.;
    const double phase=std::fmod(seconds+double((junction*7u)%16u)*1.75+(alternate?cycle*.5:0.),cycle);
    return phase<19.5?SignalAspect::Green:phase<22.5?SignalAspect::Amber:SignalAspect::Red;
}

SignalAspect signalAspect(double seconds,unsigned junction,unsigned stage,unsigned stages) {
    if (stages<=2u) return signalAspect(seconds,junction,stage!=0u);
    // Opposite approaches can run together. Skew and extra arms get separate
    // releases, each followed by amber and a two-second all-red clearance.
    constexpr double slot=14.;
    const double cycle=slot*stages;
    const double at=std::fmod(seconds+double((junction*7u)%16u)*1.75+cycle-slot*stage,cycle);
    return at<9.?SignalAspect::Green:at<12.?SignalAspect::Amber:SignalAspect::Red;
}

bool signalFlashes(const WeatherFrame& weather,bool overnightFlash) {
    return overnightFlash && (weather.hours>=22.f || weather.hours<6.f);
}

SignalAspect signalAspect(const WeatherFrame& weather,unsigned junction,bool alternate,bool overnightFlash) {
    return signalAspect(weather,junction,unsigned(alternate),2u,overnightFlash);
}

SignalAspect signalAspect(const WeatherFrame& weather,unsigned junction,unsigned stage,unsigned stages,bool overnightFlash) {
    if (signalFlashes(weather,overnightFlash))
        return std::fmod(weather.seconds,1.)<.5?SignalAspect::Amber:SignalAspect::Dark;
    return signalAspect(weather.seconds,junction,stage,stages);
}

WeatherSurface::WeatherSurface(const Track& track,const OpenWorld* openWorld)
    : base_(openWorld?static_cast<const TerrainSurface*>(openWorld):&track),highway_(&cityLayout().highway()) {}
float WeatherSurface::elevation(float x,float z) const {
    const float base=base_->elevation(x,z);
    const auto deck=promenade_?promenade_->top(x,z):std::nullopt;
    return deck?std::max(deck->height,base):base;
}
float WeatherSurface::elevationAt(V3 p) const {
    const auto deck=highway_?highway_->contact(p):std::nullopt;
    // The M45 deck owns its contact even below street level. Avoid sampling
    // unrelated terrain above the bore for every wheel on every physics tick.
    if (deck && highway_->sections()[deck->section].stadiumBranch()) return deck->height;
    float height=base_->elevation(p.x,p.z);
    if (promenade_) if (const auto top=promenade_->drivingTop(p)) height=std::max(height,top->height);
    return deck?std::max(height,deck->height):height;
}
void WeatherSurface::applyDeck(const PromenadeGround::Top& top,GroundSample& sample) {
    const auto& material=surfaceSpec(Surface::Concrete);
    sample={top.height,top.normal,{Surface::Concrete,material.grip,material.rolling,material.loose,
        material.peakRatio,material.peakAngle,material.slidingGrip,0.f,.16f}};
}
GroundSample WeatherSurface::ground(float x,float z,bool withNormal) const {
    auto sample=base_->ground(x,z,withNormal);
    if (promenade_) if (const auto top=promenade_->top(x,z); top && top->height>sample.height) applyDeck(*top,sample);
    if (!withNormal) sample.normal={0,1,0};
    if (liveWeather_) applyWeather(sample.material);
    return sample;
}
GroundSample WeatherSurface::tirePatch(V3 position,V3 forward,float radius,float tread) const {
    const auto deck=highway_?highway_->contact(position):std::nullopt;
    const bool stadium=deck && highway_->sections()[deck->section].stadiumBranch();
    GroundSample sample{};
    bool sheltered=false;
    // Only the stadium branch has unconditional priority. Ordinary bridges
    // must still compare heights against the full footprint and promenade.
    if (!stadium) {
        sample=base_->tirePatch(position,forward,radius,tread);
        if (promenade_) if (const auto top=promenade_->drivingTop(position); top && top->height>sample.height) {
            sheltered=top->sheltered;
            applyDeck(*top,sample);
        }
    }
    if (deck && (stadium || deck->height>=sample.height-.03f)) {
        const auto& material=surfaceSpec(Surface::Asphalt);
        sample={deck->height,deck->normal,{Surface::Asphalt,material.grip,material.rolling,material.loose,
            material.peakRatio,material.peakAngle,material.slidingGrip,0.f,.09f}};
        sheltered=highway_->sections()[deck->section].covered(deck->distance);
    }
    if (liveWeather_ && !sheltered) applyWeather(sample.material);
    return sample;
}
void WeatherSurface::applyWeather(SurfaceContact& m) const {
    const float wet=weather_.wetness;
    if (m.loose>.35f) {
        m.compaction=rf::clamp(m.compaction+wet*.16f);
        m.grip*=1.f-.13f*wet*wet;
        m.rolling*=1.f+.12f*wet;
        m.waterDepth+=.00028f*wet*wet*wet;
        return;
    }
    const bool paved=m.surface==Surface::Asphalt || m.surface==Surface::Wet;
    const bool concrete=m.surface==Surface::Concrete || m.surface==Surface::WetConcrete;
    if (!paved && !concrete) {
        m.grip*=1.f-.15f*wet;
        return;
    }
    const auto dry=paved?Surface::Asphalt:Surface::Concrete;
    const auto wetSurface=paved?Surface::Wet:Surface::WetConcrete;
    const auto& old=surfaceSpec(m.surface);
    const auto& low=surfaceSpec(dry);
    const auto& high=surfaceSpec(wetSurface);
    const float film=smooth(wet*1.15f);
    m.grip*=rf::mix(low.grip,high.grip,film)/old.grip;
    m.rolling*=rf::mix(low.rolling,high.rolling,film)/old.rolling;
    m.peakRatio*=rf::mix(low.peakRatio,high.peakRatio,film)/old.peakRatio;
    m.peakAngle*=rf::mix(low.peakAngle,high.peakAngle,film)/old.peakAngle;
    m.slidingGrip*=rf::mix(low.slidingGrip,high.slidingGrip,film)/old.slidingGrip;
    // Tire spray and rolling resistance follow retained water even after
    // the last rain particle. A puddle drains faster than the damp asphalt.
    m.waterDepth=m.waterDepth*wet*wet+(.00022f+.0015f*wet*wet)*film;
    m.surface=wet>.33f?wetSurface:dry;
}
}
