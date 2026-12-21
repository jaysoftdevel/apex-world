#pragma once

#include "open_world.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <random>

namespace relay {
enum class Weather { Clear, Overcast, Showers, HeavyRain, SeaFog, Count };
std::string_view weatherName(Weather weather);

#ifndef NDEBUG
enum class DebugTimeOfDay { Live, Dawn, Noon, Dusk, Night, Count };
std::string_view debugTimeName(DebugTimeOfDay time);
#endif

struct WeatherFrame {
    Weather kind=Weather::Clear;
    double seconds{};
    float hours=15.2f, cloud=.09f, rain{}, fog=.024f, wetness{};
    V3 wind{-2.4f,0,1.3f};
    Weather nextKind=Weather::Clear;
    // A negative countdown means the conditions were set manually.
    float secondsUntilChange=-1.f;
    unsigned elapsedDays{};
    int minuteOfDay() const {
        // A whole minute such as 01:03 can round one float below its boundary.
        return std::clamp(int(std::nextafter(hours*60.f,1440.f)),0,1439);
    }
    V3 sunDirection() const;
    V3 moonDirection() const;
    Mat4 starOrientation() const;
};

class WorldWeather {
public:
    static constexpr double dayDuration=1800.;
    explicit WorldWeather(uint32_t seed,double startHour=15.2);
    WeatherFrame sample() const;
    void advance(double seconds);
    void toggleDayNight();
    // A session override holds the sky while the underlying forecast keeps
    // running. The saved forecast and its random state stay deterministic.
    std::optional<Weather> weatherOverride() const { return override_; }
    void setWeatherOverride(std::optional<Weather> weather);
    void write(std::ostream&) const;
    bool read(std::istream&);
#ifndef NDEBUG
    DebugTimeOfDay debugTime() const { return debugTime_; }
    void setDebugTime(DebugTimeOfDay time) { debugTime_=time; }
#endif

private:
    void nextEvent();
    void updateForecast();
    std::mt19937 random_;
    double offset_,seconds_{},age_{},length_{};
    Weather previous_=Weather::Clear,current_=Weather::Clear,next_=Weather::Clear;
    double wetness_{};
    std::optional<Weather> override_;
    std::optional<double> retainedWater_;
    bool halfDayShifted_{}; // A live preview, deliberately excluded from saves.
#ifndef NDEBUG
    DebugTimeOfDay debugTime_=DebugTimeOfDay::Live;
#endif
};

enum class SignalAspect { Red, Amber, Green, Dark };
SignalAspect signalAspect(double seconds,unsigned junction,bool alternate);
SignalAspect signalAspect(double seconds,unsigned junction,unsigned stage,unsigned stages);
SignalAspect signalAspect(const WeatherFrame&,unsigned junction,unsigned stage,unsigned stages,bool overnightFlash);
bool signalFlashes(const WeatherFrame&,bool overnightFlash);
SignalAspect signalAspect(const WeatherFrame&,unsigned junction,bool alternate,bool overnightFlash);

class Highway;
class WeatherSurface final : public TerrainSurface {
public:
    explicit WeatherSurface(const TerrainSurface& base):base_(&base) {}
    WeatherSurface(const Track& track,const OpenWorld* openWorld);
    void setWeather(const WeatherFrame& frame) { weather_=frame; liveWeather_=true; }
    void setPromenade(const PromenadeGround& promenade) { promenade_=&promenade; }
    const WeatherFrame& weather() const { return weather_; }
    SurfaceContact outdoorContact(SurfaceContact material) const {
        if (liveWeather_) applyWeather(material);
        return material;
    }
    float elevation(float x,float z) const override;
    float elevationAt(V3) const override;
    GroundSample ground(float x,float z,bool withNormal=false) const override;
    GroundSample tirePatch(V3 position,V3 forward,float radius,float tread) const override;
private:
    void applyWeather(SurfaceContact&) const;
    static void applyDeck(const PromenadeGround::Top&,GroundSample&);
    const TerrainSurface* base_;
    const PromenadeGround* promenade_{};
    const Highway* highway_{};
    WeatherFrame weather_;
    bool liveWeather_{};
};
}
