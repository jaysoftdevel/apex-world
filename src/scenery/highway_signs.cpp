#include "highway_panel.hpp"
#include "road_rules.hpp"
#include "roads.hpp"

namespace relay::scenery {

void lightHighwaySign(Art& art,const RoadPanel& panel,bool overhead,unsigned owner,float output) {
    const V3 up{0,1,0};
    const auto fixture=[&](float x) {
        const V3 back=panel.at(x,-panel.height*.52f);
        const V3 head=back+panel.normal*(overhead?1.61f:1.04f)-up*.29f;
        art.beam(Galvanized,back,head,.049f,.059f);
        const auto target=panel.at(x,0);
        const auto facing=rf::normalized(target-head);
        const float yaw=std::atan2(facing.x,facing.z);
        art.rounded(SignHousing,head,{.264f,.159f,.232f},{.68f,.71f,.72f,1},yaw);
        art.rounded(WarmDiffuser,head+facing*.102f,{.154f,.080f,.037f},{1.f,.94f,.87f,1},yaw);
        auto light=gfx::spotLightLumens(head+facing*.16f,facing,(overhead?52.f:20.f)*output,
            overhead?7.f:4.4f,.42f,.83f,gfx::lightColorTemperature(4050.f));
        light.sourceRadiusMetres=.064f;
        light.contactShadowReach=light.fogScattering=0.f;
        art.art.highwaySignLights.push_back(light);
        art.art.highwaySignLightOwners.push_back(owner);
    };
    if (overhead) {
        fixture(-panel.width*.24f);
        fixture(panel.width*.24f);
    } else fixture(0.f);
    ++art.art.highwaySigns;
    if (owner==~0u) art.flush();
    else art.flushRoadside(owner);
}

void highwayGuideSigns(Art& art,const Highway& highway) {
    const auto& sections=highway.sections();
    const V3 up{0,1,0};
    constexpr Color zinc{.74f,.79f,.81f,1}, brace{.58f,.64f,.66f,1};
    struct Exit {
        unsigned ramp, interchange, highway;
        std::string destination;
        float side, opening;
        bool terminal;
    };
    std::vector<Exit> exits;
    for (unsigned index=0;index<sections.size();++index) {
        const auto& ramp=sections[index];
        if (ramp.mainline() || (ramp.entrance && !ramp.connector())) continue;
        const bool connector=ramp.connector();
        const unsigned host=connector?ramp.sourceHighway:ramp.mergeHighway;
        const float side=connector?ramp.sourceMergeSide:ramp.mergeSide;
        const float travel=Highway::travelSign(side);
        const float merge=connector?ramp.sourceMergeDistance:ramp.mergeDistance;
        const float first=connector?ramp.sourceGapStart:ramp.mergeGapStart;
        const float last=connector?ramp.sourceGapEnd:ramp.mergeGapEnd;
        std::string destination;
        if (connector) destination=highwayDestination(sections[ramp.mergeHighway],ramp.mergeDistance,ramp.mergeSide);
        else {
            auto district=ramp.name;
            for (std::string_view suffix:{" Inner Exit"," Outer Exit"," Exit"})
                if (district.ends_with(suffix)) {
                    district.remove_suffix(suffix.size());
                    break;
                }
            destination=district;
        }
        const float opening=ramp.sourceTerminal?merge:merge+(travel>0.f?first:last);
        exits.push_back({index,ramp.interchange,host,std::move(destination),side,opening,ramp.sourceTerminal});
    }

    // Give the inside flyovers first choice of support positions. Their
    // approaches have shorter openings between the adjacent elevated decks.
    std::ranges::stable_sort(exits,{},[&](const Exit& exit) { return !sections[exit.ramp].directionalFlyover; });
    std::vector<std::array<std::vector<float>,2>> mounted(sections.size());
    const auto support=[&](const HighwaySection& road,const HighwayStation& station,float side) {
        return station.at(road.edge(station,side)+side*Highway::barrierCenterOffset);
    };
    const auto shoulderFits=[&](unsigned index,float station,float side) {
        const auto& road=sections[index];
        if (!road.ring() && (station<4.f || station>road.length()-4.f)) return false;
        for (float step:{-4.f,0.f,4.f})
            if (!highway.hasBarrier(index,road.station(station+step),side)) return false;
        if (!clearAboveRoad(highway,support(road,road.at(station),side),4.4f,index)) return false;
        return std::ranges::none_of(mounted[index][side>0.f],[&](float previous) {
            const float distance=station-previous;
            return std::abs(road.ring()?std::remainder(distance,road.length()):distance)<31.f;
        });
    };
    const auto gantryFits=[&](unsigned index,const HighwayStation& at,V3 normal,float height=8.35f) {
        const auto& road=sections[index];
        const auto a=support(road,at,-1.f),b=support(road,at,1.f);
        const unsigned steps=unsigned(std::ceil(rf::flatDistance(a,b)/1.20f));
        for (unsigned i=0;i<=steps;++i) {
            const auto foot=rf::mix(a,b,float(i)/float(steps));
            for (float depth:{-2.f,0.f,2.f})
                if (!clearAboveRoad(highway,foot+normal*depth,height,index)) return false;
        }
        return true;
    };
    const auto foundation=[&](V3 foot,V3 normal,float height,bool structural=true) {
        const float yaw=std::atan2(normal.x,normal.z);
        art.cube(BoardConcrete,foot+up*.115f,{.25f,.23f,.58f},zinc,yaw);
        art.cube(WeatheredMetal,foot+up*.251f,{.25f,.055f,.45f},zinc,yaw);
        for (float x:{-.087f,.087f}) for (float z:{-.16f,.16f})
            art.cyl(CastIron,foot+rf::cross(up,normal)*x+normal*z+up*.287f,{.051f,.042f,.051f},brace);
        art.beam(Galvanized,foot+up*.24f,foot+up*height,.257f,.249f,zinc);
        if (structural) art.obstacle(foot+up*height*.5f,{.26f,height,.51f},yaw);
    };
    const auto breakablePost=[&](V3 foot,V3 normal,float height,float width) {
        return art.roadsideProp(foot+up*(height*.5f),{width,height,width},std::atan2(normal.x,normal.z),
            RoadsideKind::Sign,true);
    };
    const auto exitPanel=[&](const Exit& exit,V3 center,V3 normal,float width,bool overhead,float advance,
                             unsigned owner=~0u) {
        HighwayPanel panel(art,center,normal,width,overhead?1.67f:1.46f);
        HighwayPanel badge(art,panel.face().at(width*.5f-.76f,panel.face().height*.5f+.176f)-normal*.064f,
            normal,1.52f,.34f);
        badge.text((exit.terminal?"JCT ":"EXIT ")+std::to_string(exit.interchange),0.f,0.f,.18f);
        badge.publish(owner);
        panel.text(exit.destination,0,.196f,overhead?.43f:.365f);
        if (overhead) {
            if (exit.terminal) {
                panel.rectangle(SignWhite,-width*.09f,-.457f,2.08f,.365f);
                panel.text("BOTH LANES",-width*.09f,-.45f,.221f,SignBlack);
            } else {
                panel.text("EXIT RIGHT",-width*.09f,-.40f,.249f);
            }
            panel.arrow(width*.36f,-.41f,exit.terminal?up:rf::normalized(panel.face().right+up*.78f),.49f);
        } else {
            panel.text(metricSignDistance(advance),0.f,-.403f,.282f);
        }
        panel.publish(owner);
        lightHighwaySign(art,panel.face(),overhead,owner);
    };
    const auto speedBoard=[&](V3 foot,V3 forward,unsigned kph,bool advisory) {
        const auto normal=forward*-1.f;
        const unsigned owner=breakablePost(foot,normal,2.85f,.17f);
        signPost(art,foot,2.38f,false);
        if (advisory) {
            HighwayPanel panel(art,foot+up*2.42f,normal,.82f,.83f);
            panel.text("ADVISORY",0.f,.238f,.116f);
            panel.text(std::to_string(kph),0.f,-.004f,.289f);
            panel.text("KM/H",0.f,-.271f,.103f);
            panel.publish(owner);
            lightHighwaySign(art,panel.face(),false,owner);
        } else {
            const auto panel=speedRoundel(art,foot+up*2.42f,normal,.89f,kph);
            lightHighwaySign(art,panel,false,owner);
        }
    };
    for (unsigned style=0;style<3u;++style) for (const auto& exit:exits) {
        const bool overhead=style==0;
        const auto& road=sections[exit.highway];
        const float side=exit.side,travel=Highway::travelSign(side);
        const float early=Highway::accelerationLength(exit.highway)+Highway::taperLength(exit.highway)+66.f;
        const std::array placements{road.ring()?36.f:24.f,road.ring()?182.f:78.f,early};
        const float nominal=placements[style];
        const float furthest=style==1u?335.f:overhead?160.f:nominal+120.f;
        for (float advance=nominal;advance<=furthest;advance+=3.f) {
            const float distance=exit.opening-travel*advance;
            if (!road.ring() && (distance<4.f || distance>road.length()-4.f)) continue;
            const float station=road.station(distance);
            if (!shoulderFits(exit.highway,station,side) ||
                (overhead && !shoulderFits(exit.highway,station,-side))) continue;
            const auto at=road.at(station);
            const auto normal=rf::cross(up,at.right)*travel;
            if (overhead && !gantryFits(exit.highway,at,normal)) continue;
            const auto foot=support(road,at,side);
            mounted[exit.highway][side>0.f].push_back(station);
            if (!overhead) {
                constexpr float boardHeight=3.33f;
                const float width=std::clamp(float(exit.destination.size())*.238f+.91f,2.73f,4.25f);
                const unsigned owner=breakablePost(foot,normal,boardHeight+.72f,.27f);
                foundation(foot,normal,boardHeight+.34f,false);
                const auto center=foot+up*boardHeight+normal*.21f+at.right*(side*width*.38f);
                for (float x:{-.27f,.27f}) {
                    const auto back=center-normal*.105f+at.right*(x*width);
                    art.beam(WeatheredMetal,back-up*.53f,back+up*.56f,.065f,.083f,brace);
                }
                for (float y:{-.37f,.37f}) {
                    const auto back=center-normal*.147f+up*y;
                    art.beam(WeatheredMetal,back-at.right*(width*.41f),back+at.right*(width*.41f),.091f,.074f,brace);
                }
                art.beam(WeatheredMetal,foot+up*(boardHeight-.79f),
                    center-normal*.143f-up*.38f+at.right*(side*width*.26f),.072f,.071f,brace);
                exitPanel(exit,center,normal,width,false,advance,owner);
                art.art.highwayGuideSigns.push_back({foot,normal,station,boardHeight-.52f*1.46f-.29f-.08f,
                    exit.ramp,style==1u?HighwayGuideKind::Advance:HighwayGuideKind::Early});
                break;
            }

            mounted[exit.highway][side<0.f].push_back(station);
            float highest=at.center.y;
            for (float step:{-3.5f,3.5f})
                highest=std::max(highest,road.at(road.station(station+step)).center.y);
            const float lowerChord=highest+7.13f,upperChord=highest+8.06f;
            const auto opposite=support(road,at,-side);
            const V3 a{opposite.x,lowerChord,opposite.z},b{foot.x,lowerChord,foot.z};
            const V3 rise=up*(upperChord-lowerChord);
            foundation(opposite,normal,upperChord-opposite.y+.15f);
            foundation(foot,normal,upperChord-foot.y+.15f);
            for (float depth:{-.22f,.22f}) {
                const auto shift=normal*depth;
                art.beam(Galvanized,a+shift,b+shift,.177f,.167f,zinc);
                art.beam(Galvanized,a+rise+shift,b+rise+shift,.162f,.161f,zinc);
            }
            constexpr unsigned panels=16;
            for (unsigned i=0;i<panels;++i) {
                const auto left=rf::mix(a,b,float(i)/float(panels));
                const auto right=rf::mix(a,b,float(i+1u)/float(panels));
                for (float depth:{-.22f,.22f}) {
                    const auto shift=normal*depth;
                    art.beam(WeatheredMetal,left+shift+(i%2u?rise:V3{}),
                        right+shift+(i%2u?V3{}:rise),.072f,.084f,brace);
                }
                art.beam(WeatheredMetal,left+rise-normal*.22f,left+rise+normal*.22f,.067f,.061f,brace);
            }
            art.beam(WeatheredMetal,b+rise-normal*.22f,b+rise+normal*.22f,.067f,.061f,brace);
            const auto braceBoard=[&](V3 center,float width) {
                for (float offset:{-.36f,.36f}) {
                    const auto anchor=center+at.right*(offset*width);
                    art.beam(WeatheredMetal,anchor-up*.59f-normal*.09f,
                        anchor+up*(upperChord-center.y)-normal*.21f,.083f,.097f,brace);
                }
            };
            const float width=std::clamp(float(exit.destination.size())*.32f+1.32f,4.66f,6.62f);
            const float across=exit.terminal?Highway::terminalLaneCenter:Highway::outerLaneEdge-.72f+at.auxiliary(side)*.30f;
            auto branch=at.at(side*across)+normal*.36f;
            branch.y=highest+6.92f;
            braceBoard(branch,width);
            exitPanel(exit,branch,normal,width,true,advance);
            if (!exit.terminal) {
                constexpr float thruWidth=4.18f;
                auto thru=at.at(side*Highway::laneCenter(0))+normal*.36f;
                thru.y=branch.y;
                braceBoard(thru,thruWidth);
                HighwayPanel keepStraight(art,thru,normal,thruWidth,1.67f);
                keepStraight.motorway(-1.39f,0.f,.77f);
                keepStraight.text(highwayRouteNumber(road),-.19f,.235f,.33f);
                keepStraight.text("CONTINUE",-.19f,-.284f,.242f);
                keepStraight.arrow(1.36f,.015f,up,.71f);
                keepStraight.publish();
                lightHighwaySign(art,keepStraight.face(),true);
            }
            // Include the spotlight housing when measuring the lowest item over the lanes.
            art.art.highwayGuideSigns.push_back({foot,normal,station,branch.y-highest-.52f*1.67f-.29f-.08f,
                exit.ramp,HighwayGuideKind::Departure});
            break;
        }
    }
    for (const auto& exit:exits) {
        const auto& ramp=sections[exit.ramp];
        const float travel=ramp.connector()?1.f:-1.f;
        const float outerSide=-travel;
        const float split=ramp.stations[ramp.connector()?ramp.sourceLevelEnd:ramp.levelStart].distance;
        float confirmation=split;
        for (float after:{13.f,21.f,33.f,46.f,62.f,82.f,106.f}) {
            const float distance=split+after*travel;
            if (distance<25.f || distance>ramp.length()-25.f) continue;
            if (!highway.hasBarrier(exit.ramp,distance,outerSide)) continue;
            const auto at=ramp.at(distance);
            const auto forward=rf::cross(at.right,up)*travel;
            const auto foot=support(ramp,at,outerSide);
            if (!clearAboveRoad(highway,foot,3.10f,exit.ramp)) continue;
            const auto normal=forward*-1.f;
            const unsigned owner=breakablePost(foot,normal,2.86f,.17f);
            signPost(art,foot,2.43f,false);
            HighwayPanel panel(art,foot+up*2.43f+at.right*(outerSide*.26f),normal,1.06f,.89f);
            panel.text(exit.terminal?"JCT":"EXIT",0.f,.255f,.142f);
            panel.text(std::to_string(exit.interchange),-.15f,-.115f,.259f);
            panel.arrow(.286f,-.105f,up,.30f);
            panel.publish(owner);
            lightHighwaySign(art,panel.face(),false,owner);
            art.art.highwayGuideSigns.push_back({foot,forward*-1.f,distance,1.7f,exit.ramp,
                HighwayGuideKind::Confirmation});
            confirmation=distance;
            break;
        }
        for (float after:{36.f,48.f,62.f}) {
            const float distance=confirmation+after*travel;
            if (distance<25.f || distance>ramp.length()-25.f) continue;
            if (!highway.hasBarrier(exit.ramp,distance,outerSide)) continue;
            const auto at=ramp.at(distance);
            const auto foot=support(ramp,at,outerSide);
            if (!clearAboveRoad(highway,foot,3.10f,exit.ramp)) continue;
            float maximumCurvature=.001f;
            for (float look=0.f;look<96.f;look+=8.f) {
                const float along=distance+travel*look;
                if (along<8.f || along>ramp.length()-8.f) break;
                const auto before=ramp.at(along-4.f),after=ramp.at(along+4.f);
                maximumCurvature=std::max(maximumCurvature,rf::length(after.right-before.right)/8.f);
            }
            const unsigned speed=unsigned(std::clamp(3.6f*std::sqrt(2.4f/maximumCurvature),
                30.f,70.f)/5.f)*5u;
            speedBoard(foot,rf::cross(at.right,up)*travel,speed,true);
            break;
        }
    }
    for (unsigned index=0;index<sections.size();++index) {
        const auto& ramp=sections[index];
        if (ramp.mainline() || !ramp.entrance || ramp.connector()) continue;
        const auto& host=sections[ramp.mergeHighway];
        const auto route=highwayRouteNumber(host);
        const auto destination=highwayDestination(host,ramp.mergeDistance,ramp.mergeSide);
        const auto direction=std::string_view(destination).substr(route.size()+1u);
        bool gatePlaced=false;
        for (float distance=8.f;distance<=std::min(57.f,ramp.length()*.38f);distance+=3.f) {
            if (!highway.hasBarrier(index,distance,-1.f) || !highway.hasBarrier(index,distance,1.f)) continue;
            const auto at=ramp.at(distance);
            const auto normal=rf::cross(up,at.right);
            const auto left=support(ramp,at,1.f),right=support(ramp,at,-1.f);
            float highest=std::max({left.y,right.y,at.center.y});
            for (float step:{-2.f,2.f}) highest=std::max(highest,ramp.at(distance+step).center.y);
            const float top=highest+7.48f;
            if (!gantryFits(index,at,normal,top-std::min(left.y,right.y)+.24f)) continue;
            foundation(left,normal,top-left.y+.05f);
            foundation(right,normal,top-right.y+.05f);
            const V3 first{left.x,top,left.z},last{right.x,top,right.z};
            art.beam(Galvanized,first,last,.22f,.19f,zinc);
            const auto board=(first+last)*.5f-up*.78f+normal*.20f;
            constexpr float width=4.34f,height=1.22f;
            for (float side:{-.36f,.36f}) {
                const V3 hanger=at.right*(width*side);
                art.beam(Galvanized,board+hanger-up*.51f-normal*.19f,
                    board+hanger+up*.82f-normal*.19f,.069f,.097f,brace);
            }
            HighwayPanel panel(art,board,normal,width,height);
            panel.motorway(-1.60f,0.f,.63f);
            panel.text(route,-.16f,.236f,.343f);
            panel.text(direction,-.16f,-.250f,.320f);
            panel.arrow(1.46f,0.f,up,.76f);
            panel.publish();
            lightHighwaySign(art,panel.face(),true,~0u,.55f);
            art.art.highwayGuideSigns.push_back({right,normal,distance,
                board.y-highest-.52f*height-.29f-.08f,index,HighwayGuideKind::EntranceGate});
            gatePlaced=true;
            break;
        }
        if (gatePlaced) continue;
        // A verge panel preserves the route guidance if an overpass leaves too little headroom.
        for (float distance:{5.f,8.f,11.f,15.f,20.f}) {
            if (!highway.hasBarrier(index,distance,-1.f)) continue;
            const auto at=ramp.at(distance);
            const auto foot=support(ramp,at,-1.f);
            if (!clearAboveRoad(highway,foot,3.15f,index)) continue;
            const auto normal=rf::cross(up,at.right);
            const unsigned owner=breakablePost(foot,normal,2.95f,.19f);
            signPost(art,foot,2.48f,false);
            HighwayPanel panel(art,foot+up*2.48f-at.right*.19f,normal,1.95f,.93f);
            panel.text(destination,0.f,.205f,.190f);
            panel.motorway(-.31f,-.15f,.34f);
            panel.arrow(.63f,-.118f,up,.33f);
            panel.publish(owner);
            lightHighwaySign(art,panel.face(),false,owner);
            art.art.highwayGuideSigns.push_back({foot,normal,distance,1.72f,index,HighwayGuideKind::Entrance});
            break;
        }
    }
    for (unsigned index=0;index<sections.size();++index) {
        const auto& road=sections[index];
        if (!road.mainline()) continue;
        for (float distance=208.f;distance<road.length()-82.f;distance+=740.f) {
            const auto at=road.at(distance);
            for (const float side:{-1.f,1.f}) {
                if (!shoulderFits(index,distance,side)) continue;
                const auto direction=rf::cross(at.right,up)*Highway::travelSign(side);
                speedBoard(support(road,at,side),direction,motorwaySpeedLimitKph(road),false);
            }
        }
    }
}

} // namespace relay::scenery
