#include "air_traffic.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace relay::airport {
namespace {

constexpr float ground=grade+pavementLift;
constexpr float slotSeconds=195.f,bankSeconds=slotSeconds*float(stands.size()*2u);
constexpr float landingSpeed=69.f,taxiSpeed=15.f,rotationSpeed=72.f;
constexpr float landingBrake=2.18f,takeoffThrust=2.52f,runwayEntrySpeed=9.f;
constexpr float landingRoll=(landingSpeed-taxiSpeed)/landingBrake;
constexpr float touchdownX=1556.f,rotationStartX=1352.f;
constexpr float takeoffRoll=(rotationSpeed-runwayEntrySpeed)/takeoffThrust;
constexpr float rotationX=rotationStartX+(rotationSpeed+runwayEntrySpeed)*.5f*takeoffRoll;
constexpr float approachLength=9650.f,departureSeconds=51.f,pushSeconds=24.f,dockingSeconds=12.f;
constexpr float approachSeconds=approachLength/landingSpeed;
constexpr float landingExitX=2644.f;
constexpr V3 east{1,0,0},south{0,0,-1};

float ease(float position) {
    const auto t=rf::clamp(position);
    return t*t*(3.f-2.f*t);
}

unsigned hash(unsigned value) {
    value=(value^(value>>16u))*0x7feb352du;
    value=(value^(value>>15u))*0x846ca68bu;
    return value^(value>>16u);
}

struct TaxiPath {
    struct Knot { V3 position; float station,speed,time{}; };
    std::vector<Knot> knots;
    float duration() const { return knots.back().time; }

    void add(V3 p,bool turning) {
        const float spacing=knots.empty()?0.f:rf::flatDistance(knots.back().position,p);
        if (!knots.empty() && spacing<.005f) return;
        knots.push_back({p,knots.empty()?0.f:knots.back().station+spacing,turning?9.5f:taxiSpeed});
    }

    void line(V3 destination,bool turnAhead=false) {
        const auto start=knots.back().position;
        const auto pieces=std::max(1u,static_cast<unsigned>(std::ceil(rf::flatDistance(start,destination)/12.f)));
        for (unsigned i=1;i<=pieces;++i)
            add(rf::mix(start,destination,float(i)/float(pieces)),turnAhead && i==pieces);
    }

    void pace(float start,float finish) {
        knots.front().speed=start;
        knots.back().speed=finish;
        for (std::size_t i=knots.size()-1u;i>0u;--i) {
            const auto& ahead=knots[i];
            auto& before=knots[i-1u];
            const float allowed=std::sqrt(ahead.speed*ahead.speed+3.4f*(ahead.station-before.station));
            before.speed=std::min(before.speed,allowed);
        }
        for (std::size_t i=1;i<knots.size();++i) {
            const auto& before=knots[i-1u];
            auto& next=knots[i];
            const float metres=next.station-before.station;
            next.speed=std::min(next.speed,std::sqrt(before.speed*before.speed+2.6f*metres));
            next.time=before.time+2.f*metres/(next.speed+before.speed);
        }
    }

    V3 at(float station) const {
        const auto next=std::upper_bound(knots.begin(),knots.end(),station,
            [](float target,const Knot& knot) { return target<knot.station; });
        if (next==knots.begin()) return next->position;
        if (next==knots.end()) return knots.back().position;
        const auto& before=*(next-1);
        return rf::mix(before.position,next->position,(station-before.station)/(next->station-before.station));
    }

    void sample(Aircraft& plane,float time) const {
        const auto next=std::upper_bound(knots.begin(),knots.end(),time,
            [](float target,const Knot& knot) { return target<knot.time; });
        const auto& last=next==knots.end()?knots.back():*next;
        const auto& before=*(next==knots.begin()?next:next-1);
        const float span=last.time-before.time;
        const float elapsed=std::clamp(time-before.time,0.f,span);
        const float blend=span>.0001f?elapsed/span:0.f;
        const float travelled=elapsed*(before.speed+(last.speed-before.speed)*blend*.5f);
        const float station=std::min(last.station,before.station+travelled);
        plane.position=at(station);
        plane.heading=rf::normalized(at(station+3.1f)-at(station-3.1f));
        plane.speed=rf::mix(before.speed,last.speed,blend);
    }
};

float runwayZ(unsigned runway) { return runways[runway].pavement.center().z; }

TaxiPath filletedPath(std::initializer_list<V3> control,float initialSpeed,float finalSpeed) {
    const std::span points(control.begin(),control.size());
    TaxiPath path;
    path.add(points.front(),false);
    for (unsigned i=1;i+1u<points.size();++i) {
        const V3 from=points[i-1u],corner=points[i],to=points[i+1u];
        const auto before=rf::normalized(corner-from),after=rf::normalized(to-corner);
        const float trim=std::min({23.f,.40f*rf::flatDistance(from,corner),.40f*rf::flatDistance(corner,to)});
        const auto start=corner-before*trim,end=corner+after*trim;
        path.line(start,true);
        for (unsigned k=1;k<=10u;++k) {
            const float t=float(k)*.1f,u=1.f-t;
            path.add(start*(u*u)+corner*(2.f*u*t)+end*(t*t),true);
        }
    }
    path.line(points.back());
    path.pace(initialSpeed,finalSpeed);
    return path;
}

const auto& flightPaths() {
    struct Routes { TaxiPath inbound,outbound; };
    static const auto result=[] {
        std::array<std::array<Routes,runways.size()>,stands.size()> table;
        const auto p=[](float x,float z) { return V3{x,ground,z}; };
        for (unsigned gate=0;gate<stands.size();++gate) for (unsigned runway=0;runway<runways.size();++runway) {
            const auto x=stands[gate].aircraftX,z=runwayZ(runway);
            table[gate][runway]={
                filletedPath({p(landingExitX,z),p(eastTurnoff,z),p(eastTurnoff,taxiSpine),
                    p(arrivalTaxilane,taxiSpine),p(arrivalTaxilane,apronSpine),p(x,apronSpine),stands[gate].center()},taxiSpeed,0.f),
                filletedPath({p(x,apronSpine),p(departureTaxilane,apronSpine),p(departureTaxilane,taxiSpine),
                    p(westTurnoff,taxiSpine),p(westTurnoff,z),p(rotationStartX,z)},0.f,runwayEntrySpeed)};
        }
        return table;
    }();
    return result;
}

struct Operation {
    double start;
    std::uint64_t id;
    unsigned call,livery,runway;
};

Operation operation(std::int64_t bank,unsigned slot,unsigned seed) {
    const auto ordinal=bank*std::int64_t(2u*stands.size())+slot;
    const auto word=hash(static_cast<unsigned>(ordinal)*67217u+seed);
    const auto id=std::uint64_t(ordinal+10000000);
    // Each operation has exclusive runway and taxi clearance. Leave enough
    // slack between slots even when the schedule picks the longer northern taxi.
    const double jitter=double(word%1900u)*.01;
    return {double(bank)*bankSeconds+double(slot)*slotSeconds+jitter,id,
            1000u+static_cast<unsigned>((id+seed%9000u)%9000u),(word/1900u)%4u,
            word%5u==0u?1u:0u};
}

void identify(Aircraft& plane,const Operation& flight) {
    plane.id=flight.id;
    plane.number={'G','L',char('0'+flight.call/1000u),char('0'+(flight.call/100u)%10u),
        char('0'+(flight.call/10u)%10u),char('0'+flight.call%10u),'\0'};
    plane.livery=flight.livery;
    plane.runway=flight.runway;
}

bool sampleArrival(Aircraft& plane,float time,unsigned runway,unsigned gate) {
    const float z=runwayZ(runway);
    plane.heading=east;
    const float brakeDistance=(taxiSpeed+landingSpeed)*.5f*landingRoll;
    const float release=(landingExitX-touchdownX-brakeDistance)/taxiSpeed;
    if (time<0.f) {
        if (time< -approachSeconds) return false;
        const float toThreshold=-time*landingSpeed;
        constexpr float flare=156.f,slope=.0524f;
        const float height=toThreshold>flare?slope*(toThreshold-flare*.5f):slope*toThreshold*toThreshold/(2.f*flare);
        plane.position={touchdownX-toThreshold,ground+height,z};
        plane.phase=FlightPhase::Approach;
        plane.pitch=rf::mix(.042f,.102f,1.f-ease(toThreshold/250.f));
        plane.gear=ease((3600.f-toThreshold)/800.f);
        plane.speed=landingSpeed;
    } else if (time<landingRoll+release) {
        const float braking=std::min(time,landingRoll);
        plane.position={touchdownX+landingSpeed*braking-.5f*landingBrake*braking*braking+
            taxiSpeed*std::max(0.f,time-landingRoll),ground,z};
        plane.phase=FlightPhase::LandingRoll;
        plane.pitch=.102f*(1.f-ease(time/3.6f));
        plane.speed=landingSpeed-landingBrake*braking;
    } else {
        const auto& path=flightPaths()[gate][runway].inbound;
        const float taxiTime=time-landingRoll-release;
        if (taxiTime>=path.duration()) return false;
        plane.phase=FlightPhase::TaxiIn;
        path.sample(plane,taxiTime);
    }
    plane.position.y+=1.69f*std::sin(plane.pitch)*plane.gear;
    return true;
}

bool departure(Aircraft& plane,float time,unsigned runway,unsigned gate) {
    if (time<0.f) return false;
    const float z=runwayZ(runway);
    const auto& path=flightPaths()[gate][runway].outbound;
    if (time<pushSeconds) {
        const float fraction=time/pushSeconds;
        plane.position=stands[gate].center()+V3{0,0,(apronSpine-standZ)*ease(fraction)};
        const float turn=ease((fraction-.27f)/.73f)*rf::pi*.5f;
        plane.heading={-std::sin(turn),0,-std::cos(turn)};
        plane.speed=(apronSpine-standZ)*6.f*fraction*(1.f-fraction)/pushSeconds;
        plane.phase=FlightPhase::Pushback;
        return true;
    }
    const float taxiTime=time-pushSeconds;
    if (taxiTime<path.duration()) {
        path.sample(plane,taxiTime);
        plane.phase=FlightPhase::TaxiOut;
        return true;
    }
    const float along=taxiTime-path.duration();
    plane.heading=east;
    if (along<takeoffRoll) {
        plane.position={rotationStartX+runwayEntrySpeed*along+.5f*takeoffThrust*along*along,ground,z};
        plane.phase=FlightPhase::TakeoffRoll;
        plane.pitch=.105f*ease((along-takeoffRoll+3.3f)/3.3f);
        plane.speed=runwayEntrySpeed+takeoffThrust*along;
    } else {
        const float flying=along-takeoffRoll;
        if (flying>departureSeconds) return false;
        const float climb=flying-3.9f*(1.f-std::exp(-flying/3.9f));
        const auto distance=[](float seconds) {
            const float release=std::min(seconds,22.f);
            return rotationSpeed*seconds+.5f*release*release+release*(seconds-release);
        };
        const float straight=distance(16.f),travelled=distance(flying);
        constexpr float radius=2240.f;
        const float angle=std::max(0.f,travelled-straight)/radius;
        const float x=travelled<=straight?travelled:straight+radius*std::sin(angle);
        plane.position={rotationX+x,ground+climb*8.15f,z+radius*(1.f-std::cos(angle))};
        plane.heading={std::cos(angle),0,std::sin(angle)};
        plane.phase=FlightPhase::Departure;
        plane.pitch=rf::mix(.105f,.142f,ease(flying/7.5f));
        plane.gear=1.f-ease((flying-4.9f)/6.f);
        plane.speed=rotationSpeed+std::min(flying,22.f);
        // North is to the aircraft's left after an eastbound departure.
        plane.bank=std::atan(plane.speed*plane.speed/(9.81f*radius))*ease(angle/.145f);
    }
    plane.position.y+=1.69f*std::sin(plane.pitch)*plane.gear;
    return true;
}

} // namespace

AirTrafficFrame airTraffic(double seconds,unsigned seed) {
    AirTrafficFrame frame;
    seconds=std::max(0.,seconds)-52.+double(seed%23u);
    const auto current=static_cast<std::int64_t>(std::floor(seconds/bankSeconds));
    for (unsigned gate=0;gate<stands.size();++gate) {
        const unsigned arrivalSlot=2u*gate;
        const unsigned departureSlot=2u*((gate+stands.size()-2u)%stands.size())+1u;
        for (const auto bank:{current-1,current,current+1}) {
            const auto inbound=operation(bank,arrivalSlot,seed);
            const auto outbound=operation(bank+std::int64_t(departureSlot<arrivalSlot),departureSlot,seed);
            const auto& taxi=flightPaths()[gate][inbound.runway].inbound;
            const float roll=landingRoll+(landingExitX-touchdownX-(taxiSpeed+landingSpeed)*.5f*landingRoll)/taxiSpeed;
            const double parked=inbound.start+roll+taxi.duration();
            Aircraft plane;
            plane.stand=gate;
            if (seconds<parked) {
                if (!sampleArrival(plane,static_cast<float>(seconds-inbound.start),inbound.runway,gate)) continue;
                identify(plane,inbound);
            } else if (seconds<outbound.start) {
                plane.phase=FlightPhase::Docked;
                plane.position=stands[gate].center();
                plane.heading=south;
                frame.jetways[gate]=std::min(ease(static_cast<float>((seconds-parked)/dockingSeconds)),
                    ease(static_cast<float>((outbound.start-seconds)/dockingSeconds)));
                identify(plane,inbound);
            } else {
                if (!departure(plane,static_cast<float>(seconds-outbound.start),outbound.runway,gate)) continue;
                identify(plane,outbound);
                plane.id=inbound.id;
                plane.livery=inbound.livery;
            }
            if (frame.count<frame.aircraft.size()) frame.aircraft[frame.count++]=plane;
        }
    }
    return frame;
}

} // namespace relay::airport
