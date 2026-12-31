#include "highway_panel.hpp"
#include "airport.hpp"
#include "speed_signs.hpp"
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

// A low-profile suspended cassette replaces the outdoor gantry. Its light
// belongs to the always-on tunnel circuit, including during daylight.
static constexpr float tunnelSignClearance=5.20f;
static void tunnelSign(Art& art,const HighwayStation& station,float travel,float offset,
                       std::string_view title,std::string_view caption,bool turn=false) {
    constexpr V3 up{0,1,0};
    constexpr float width=4.28f,height=1.32f;
    const auto normal=rf::cross(up,station.right)*travel;
    const auto foot=station.at(-offset*travel);
    const auto center=foot+up*(tunnelSignClearance+height*.5f);
    HighwayPanel panel(art,center,normal,width,height);
    const auto right=panel.face().right;
    panel.text(title,0,.25f,.40f);
    if (turn) panel.rectangle(SignYellow,0,-.303f,width-.22f,.53f);
    const auto ink=turn?SignBlack:SignWhite;
    panel.text(caption,-.26f,-.30f,.29f,ink);
    panel.arrow(1.63f,-.30f,turn?rf::normalized(up+right):up,.44f,ink);
    for (float x:{-1.42f,1.42f}) {
        const auto anchor=center+right*x-normal*.105f;
        art.beam(Galvanized,anchor,anchor+up*1.20f,.089f,.072f);
    }
    const auto hood=center+up*.67f+normal*.38f;
    art.beam(PressedSteel,hood-right*1.90f,hood+right*1.90f,.09f,.09f);
    const auto lamp=hood-up*.065f;
    art.beam(TunnelLed,lamp-right*1.85f,lamp+right*1.85f,.04f,.04f);
    auto light=stripLight(lamp-up*.035f,rf::normalized(center-lamp),right*1.82f,.043f,
                           185.f,2.4f,.49f,1.13f,tunnelTint());
    light.castShadow=false;
    light.contactShadowReach=light.fogScattering=0.f;
    art.art.tunnelLights.push_back(light);
    ++art.art.highwaySigns;
    panel.publish();
    art.flush(SceneryLayer::Infrastructure);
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
        if (!ramp.hasDeparture()) continue;
        const bool connector=ramp.connector();
        const unsigned host=connector?ramp.sourceHighway:ramp.mergeHighway;
        const float side=connector?ramp.sourceMergeSide:ramp.mergeSide;
        std::string destination;
        if (connector && ramp.stadiumBranch()) destination="M45 Stadium";
        else if (connector) {
            const auto& target=sections[ramp.mergeHighway];
            // Use names on the ring so a driver can identify the branch before
            // turning. On the way back identify the exact M40 carriageway.
            destination=ramp.interchange>=40u && !target.ring()?std::string(target.name):
                highwayDestination(target,ramp.mergeDistance,ramp.mergeSide);
        }
        else if (ramp.interchange==airport::interchange) destination="M3 Airport";
        else if (ramp.name=="Highridge Outer Exit" || ramp.name=="North Quarter Inner Exit")
            destination="Northstar Raceway";
        else {
            auto district=ramp.name;
            for (std::string_view suffix:{" Inner Exit"," Outer Exit"," Exit"})
                if (district.ends_with(suffix)) {
                    district.remove_suffix(suffix.size());
                    break;
                }
            destination=district;
        }
        const float opening=departureOpening(ramp);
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
    // Reserve the whole illuminated assembly, including its forward arm.
    // The local deck is the mounting surface, not an overhead obstruction.
    const auto placeVerge=[&](V3 foot,V3 normal,V3 board,float width,float height) {
        const auto half=rf::cross(up,normal)*(width*.5f);
        const auto bottom=board-up*(height*.52f);
        const auto lamp=bottom+normal*1.14f-up*.29f;
        const auto floor=FixtureMount::barrier(foot.y);
        const float top=board.y-foot.y+height*.5f+.06f;
        const float radius=height*.5f+.05f;
        if (!art.fixtureFits(foot,.25f,top,floor) || !art.spanFits(board-half,board+half,radius,floor) ||
            !art.spanFits(bottom,lamp,.18f,floor)) return false;
        art.reserveFixture(foot,.25f,top,floor);
        art.reserveSpan(board-half,board+half,radius,floor);
        art.reserveSpan(bottom,lamp,.18f,floor);
        return true;
    };
    const auto exitPanel=[&](const Exit& exit,V3 center,V3 normal,float width) {
        HighwayPanel panel(art,center,normal,width,2.06f);
        // Keep the number visible above the large destination. Amber marks
        // the departure lane and remains legible against blue route panels.
        const auto top=panel.face().at(width*.5f-1.10f,1.34f)-normal*.065f;
        HighwayPanel badge(art,top,normal,2.20f,.54f,SignYellow,SignBlack);
        badge.text((exit.terminal?"JCT ":"EXIT ")+std::to_string(exit.interchange),0.f,.005f,.285f,SignBlack);
        badge.publish();
        panel.text(exit.destination,0,.405f,.556f);
        panel.rectangle(SignYellow,0.f,-.43f,width-.38f,.792f);
        panel.text(exit.terminal?"BOTH LANES":"EXIT RIGHT",-.38f,-.43f,.367f,SignBlack);
        panel.arrow(width*.369f,-.42f,exit.terminal?up:rf::normalized(panel.face().right+up*.82f),.66f,SignBlack);
        panel.publish();
        lightHighwaySign(art,panel.face(),true,~0u,1.33f);
    };
    const auto speedBoard=[&](V3 foot,V3 forward,unsigned kph,bool advisory) {
        const auto normal=forward*-1.f;
        if (!placeVerge(foot,normal,foot+up*2.42f,.90f,.90f)) return false;
        const unsigned owner=breakablePost(foot,normal,2.85f,.17f);
        signPost(art,foot-normal*.119f,2.38f,false);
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
        return true;
    };
    const auto targetRoad=[&](const HighwaySection& road) {
        return highwayDestination(sections[road.mergeHighway],road.mergeDistance,road.mergeSide);
    };
    // Mark the through lanes separately from the local exit. The exit board
    // stays over the right lane on both one-way carriageways.
    const auto stadiumExit=[&](const HighwaySection& road,float station,const Exit& exit,unsigned metres) {
        const auto at=road.at(station);
        // Centre the through panel over the left pair. The exit panel
        // tracks the outside lane, clear of the centreline ceiling lights.
        tunnelSign(art,at,1.f,-.5f*Highway::rampLaneWidth,targetRoad(road),"CONTINUE");
        const auto legend=metres?std::to_string(metres)+" M":"EXIT "+std::to_string(exit.interchange);
        tunnelSign(art,at,1.f,road.outerLinkLane(),exit.destination,legend,true);
        mounted[exit.highway][0].push_back(station);
    };
    for (const auto& exit:exits) {
        const auto& road=sections[exit.highway];
        if (road.stadiumBranch()) {
            const float s=std::clamp(exit.opening-38.f,road.portalStart+6.f,road.portalEnd-6.f);
            stadiumExit(road,s,exit,0u);
            const auto at=road.at(s);
            art.art.highwayGuideSigns.push_back({support(road,at,-1.f),rf::cross(up,at.right),s,
                tunnelSignClearance,exit.ramp,HighwayGuideKind::Departure});
            continue;
        }
        const float side=exit.side,travel=Highway::travelSign(side);
        const float nominal=road.ring()?36.f:24.f;
        constexpr float furthest=160.f;
        for (float advance=nominal;advance<=furthest;advance+=3.f) {
            const float distance=exit.opening-travel*advance;
            if (!road.ring() && (distance<4.f || distance>road.length()-4.f)) continue;
            const float station=road.station(distance);
            if (atMotorwayEntry(highway,exit.highway,station,side)) continue;
            if (!shoulderFits(exit.highway,station,side) ||
                !shoulderFits(exit.highway,station,-side)) continue;
            const auto at=road.at(station);
            const auto normal=rf::cross(up,at.right)*travel;
            if (!gantryFits(exit.highway,at,normal,8.70f)) continue;
            const auto foot=support(road,at,side);
            float highest=at.center.y;
            for (float step:{-3.5f,3.5f})
                highest=std::max(highest,road.at(road.station(station+step)).center.y);
            const float lowerChord=highest+7.13f,upperChord=highest+8.06f;
            const auto opposite=support(road,at,-side);
            const V3 a{opposite.x,lowerChord,opposite.z},b{foot.x,lowerChord,foot.z};
            const V3 rise=up*(upperChord-lowerChord);
            const auto floor=FixtureMount::barrier(highest);
            const auto beamA=a+normal*.38f,beamB=b+normal*.38f;
            const auto armOffset=normal*1.99f-up*1.25f;
            if (!art.fixtureFits(foot,.31f,upperChord-foot.y+.15f,floor) ||
                !art.fixtureFits(opposite,.31f,upperChord-opposite.y+.15f,floor) ||
                !art.spanFits(beamA,beamB,1.66f,floor) ||
                !art.spanFits(a+armOffset,b+armOffset,.27f,floor)) continue;
            art.reserveFixture(foot,.31f,upperChord-foot.y+.15f,floor);
            art.reserveFixture(opposite,.31f,upperChord-opposite.y+.15f,floor);
            art.reserveSpan(beamA,beamB,1.66f,floor);
            art.reserveSpan(a+armOffset,b+armOffset,.27f,floor);
            mounted[exit.highway][side>0.f].push_back(station);
            mounted[exit.highway][side<0.f].push_back(station);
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
            const float width=std::clamp(float(exit.destination.size())*.389f+1.55f,5.50f,7.54f);
            const float across=exit.terminal?Highway::terminalLaneCenter:Highway::outerLaneEdge-.72f+at.auxiliary(side)*.30f;
            auto branch=at.at(side*across)+normal*.36f;
            branch.y=highest+7.13f;
            braceBoard(branch,width);
            exitPanel(exit,branch,normal,width);
            if (!exit.terminal) {
                constexpr float thruWidth=4.18f;
                auto thru=at.at(side*Highway::laneCenter(0))+normal*.36f;
                thru.y=branch.y;
                braceBoard(thru,thruWidth);
                HighwayPanel keepStraight(art,thru,normal,thruWidth,1.67f);
                keepStraight.motorway(-1.39f,0.f,.77f);
                const auto onward=highwayDestination(road,station,side);
                keepStraight.text(highwayRouteNumber(road),-.19f,.235f,.33f);
                keepStraight.text(onward.substr(onward.find(' ')+1),-.19f,-.284f,.242f);
                keepStraight.arrow(1.36f,.015f,up,.71f);
                keepStraight.publish();
                lightHighwaySign(art,keepStraight.face(),true);
            }
            // Include the spotlight housing when measuring the lowest item over the lanes.
            art.art.highwayGuideSigns.push_back({foot,normal,station,branch.y-highest-.52f*2.06f-.29f-.08f,
                exit.ramp,HighwayGuideKind::Departure});
            break;
        }
    }
    const auto findExit=[&](unsigned ramp)->const Exit& {
        return *std::ranges::find(exits,ramp,&Exit::ramp);
    };
    // Place the faces at surveyed chainages, even on the opposite carriageway
    // of the loop. The median carries a compact vertical variant at merge gaps.
    const auto mountCountdown=[&](const MotorwayWarning& warning) {
        const auto& exit=findExit(warning.exitRamp);
        const auto& road=sections[warning.section];
        const float side=warning.side,station=warning.station;
        const auto at=road.at(station);
        const auto normal=rf::cross(up,at.right)*Highway::travelSign(side);
        const auto ledge=support(road,at,side);
        const bool overlap=std::ranges::any_of(mounted[warning.section][side>0.f],[&](float prev) {
            return std::abs(road.ring()?std::remainder(prev-station,road.length()):prev-station)<12.f;
        });
        if (road.covered(station)) {
            if (overlap || station<road.portalStart+4.f || station>road.portalEnd-4.f) return false;
            if (exit.highway==warning.section) stadiumExit(road,station,exit,warning.metres);
            else {
                // A downstream exit reached after this tunnel. Do not mark
                // the stadium slip lane as the turn for a different motorway.
                const auto via="VIA "+std::string(highwayRouteNumber(sections[exit.highway]));
                tunnelSign(art,at,1.f,0.f,exit.destination,via+"  "+std::to_string(warning.metres)+" M");
                mounted[warning.section][side>0.f].push_back(station);
            }
            art.art.countdowns.push_back({warning,ledge,normal,false});
            return true;
        }
        const bool divider=road.mainline() && std::ranges::none_of(highway.medianOpenings(),[&](const auto& opening) {
            return opening.section==warning.section && station>opening.start-1.f && station<opening.end+1.f;
        });
        const bool preferMedian=overlap || atMotorwayEntry(highway,warning.section,station,side) ||
            !clearAboveRoad(highway,ledge,4.43f,warning.section);
        constexpr float height=1.77f;
        bool median=false,placed=false;
        V3 foot{},panelCenter{};
        float width=0.f,mount=0.f;
        for (bool tryMedian:{preferMedian,!preferMedian}) {
            if (tryMedian ? !divider : !highway.hasBarrier(warning.section,station,side)) continue;
            median=tryMedian;
            foot=median?at.center:ledge;
            width=median?3.56f:4.96f;
            mount=clearAboveRoad(highway,foot,4.43f,warning.section)?3.48f:3.26f;
            panelCenter=foot+up*mount+normal*.21f+at.right*(median?0.f:side*width*.39f);
            if (!placeVerge(foot,normal,panelCenter,width,height)) continue;
            placed=true;
            break;
        }
        if (!placed) return false;
        const unsigned owner=breakablePost(foot,normal,mount+.83f,.23f);
        foundation(foot,normal,mount+.54f,false);
        for (float dy:{-.51f,.51f}) {
            const auto back=panelCenter-normal*.145f+up*dy;
            art.beam(WeatheredMetal,back-at.right*(width*.42f),back+at.right*(width*.42f),.085f,.077f,brace);
        }
        if (!median) art.beam(Galvanized,foot+up*(mount-.95f),
            panelCenter-normal*.15f+at.right*(side*.29f*width)-up*.51f,.09f,.09f,zinc);
        HighwayPanel panel(art,panelCenter,normal,width,height);
        const std::string number=(exit.terminal?"JCT ":"EXIT ")+std::to_string(exit.interchange);
        const std::string legend=warning.via==~0u?number:
            std::string("VIA ")+std::string(highwayRouteNumber(sections[exit.highway]))+"   "+number;
        panel.text(legend,0,.52f,.232f);
        panel.text(exit.destination,0,.095f,.378f);
        panel.rectangle(SignYellow,0,-.469f,width-.33f,.492f);
        panel.text(std::to_string(warning.metres)+" M",0,-.47f,.327f,SignBlack);
        panel.publish(owner);
        lightHighwaySign(art,panel.face(),false,owner);
        art.art.countdowns.push_back({warning,foot,normal,median});
        mounted[warning.section][side>0.f].push_back(station);
        return true;
    };
    for (const auto& warning:motorwayWarnings(highway)) {
        if (mountCountdown(warning)) continue;
        // If the protection zone of an adjacent flyover covers the nominal site, clear it
        // by moving the advance notice in 10 m steps. Recompute the
        // displayed distance to the downstream turn by exactly that shift.
        const auto& road=sections[warning.section];
        for (int step=1;step<=6;++step) {
            bool placed=false;
            for (int shift:{step*10,-step*10}) {
                auto moved=warning;
                moved.station-=Highway::travelSign(moved.side)*float(shift);
                if (road.ring()) moved.station=road.station(moved.station);
                if (moved.station<4.f || moved.station>road.length()-4.f) continue;
                moved.metres=unsigned(int(moved.metres)+shift);
                if (!mountCountdown(moved)) continue;
                placed=true;
                break;
            }
            if (placed) break;
        }
    }

    // Distances are measured along this direction of the motorway to the
    // named exits. Do not list a branch on a different carriageway.
    for (const auto& table:motorwayDistances(highway)) {
        const auto& road=sections[table.section];
        const auto at=road.at(table.station);
        const auto foot=support(road,at,table.side);
        if (!clearAboveRoad(highway,foot,4.60f,table.section)) continue;
        const auto normal=rf::cross(up,at.right)*Highway::travelSign(table.side);
        const auto center=foot+up*3.48f+normal*.21f+at.right*(table.side*2.35f);
        constexpr float width=6.4f;
        if (!placeVerge(foot,normal,center,width,2.02f)) continue;
        const unsigned owner=breakablePost(foot,normal,4.46f,.24f);
        foundation(foot,normal,4.12f,false);
        for (float dy:{-.55f,.55f}) {
            const auto back=center-normal*.15f+up*dy;
            art.beam(WeatheredMetal,back-at.right*2.83f,back+at.right*2.83f,.108f,.082f,brace);
        }
        art.beam(Galvanized,foot+up*2.31f,center-normal*.15f+at.right*(table.side*1.83f)-up*.55f,.083f,.085f,zinc);
        HighwayPanel panel(art,center,normal,width,2.02f);
        panel.motorway(-2.60f,.593f,.436f);
        panel.text(highwayDestination(road,table.station,table.side),0,.598f,.30f);
        panel.rectangle(SignWhite,0,.303f,width-.40f,.029f);
        for (unsigned row=0;row<2u;++row) {
            const float y=.003f-.54f*row;
            panel.text(findExit(table.ramps[row]).destination,-.85f,y,.34f);
            panel.text(metricSignDistance(table.metres[row]),2.21f,y,.30f);
        }
        panel.publish(owner);
        lightHighwaySign(art,panel.face(),false,owner);
        art.art.distanceBoards.push_back(table);
        mounted[table.section][table.side>0.f].push_back(table.station);
    }

    for (const auto& exit:exits) {
        const auto& ramp=sections[exit.ramp];
        if (ramp.stadiumBranch()) {
            const float s=ramp.connector()?ramp.portalEnd-58.f:rf::mix(ramp.portalStart,ramp.portalEnd,.54f);
            const auto at=ramp.at(s);
            const float travel=ramp.connector()?1.f:-1.f;
            mounted[exit.ramp][travel<0.f].push_back(s);
            if (ramp.connector()) tunnelSign(art,at,travel,0.f,targetRoad(ramp),"CONTINUE");
            else tunnelSign(art,at,travel,0.f,exit.destination,"EXIT "+std::to_string(exit.interchange));
            art.art.highwayGuideSigns.push_back({support(ramp,at,-travel),rf::cross(up,at.right)*travel,s,
                tunnelSignClearance,exit.ramp,HighwayGuideKind::Confirmation});
            continue;
        }
        const float travel=ramp.connector()?1.f:-1.f;
        const float outerSide=-travel;
        const float split=ramp.stations[ramp.connector()?ramp.sourceLevelEnd:ramp.levelStart].distance;
        float confirmation=split;
        for (float after=13.f;after<=232.f;after+=4.f) {
            const float distance=split+after*travel;
            if (distance<25.f || distance>ramp.length()-25.f) continue;
            if (!highway.hasBarrier(exit.ramp,distance,outerSide)) continue;
            const auto at=ramp.at(distance);
            const auto forward=rf::cross(at.right,up)*travel;
            const auto foot=support(ramp,at,outerSide);
            if (!clearAboveRoad(highway,foot,3.10f,exit.ramp)) continue;
            const auto normal=forward*-1.f;
            const auto center=foot+up*2.62f+at.right*(outerSide*.52f);
            if (!placeVerge(foot,normal,center,1.64f,1.24f)) continue;
            const unsigned owner=breakablePost(foot,normal,2.86f,.17f);
            signPost(art,foot-normal*.119f,2.43f,false);
            HighwayPanel panel(art,center,normal,1.64f,1.24f);
            panel.rectangle(SignYellow,0.f,.26f,1.33f,.404f);
            panel.text(exit.terminal?"JCT":"EXIT",0.f,.26f,.248f,SignBlack);
            panel.text(std::to_string(exit.interchange),-.21f,-.213f,.358f);
            panel.arrow(.395f,-.213f,up,.42f);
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
            if (speedBoard(foot,rf::cross(at.right,up)*travel,speed,true)) break;
        }
    }
    for (unsigned index=0;index<sections.size();++index) {
        const auto& ramp=sections[index];
        if (!ramp.entryRamp()) continue;
        const auto& host=sections[ramp.mergeHighway];
        if (ramp.stadiumBranch()) {
            const float s=ramp.portalStart+25.f;
            const auto at=ramp.at(s);
            tunnelSign(art,at,1.f,0.f,targetRoad(host),"M45 ENTRANCE");
            art.art.highwayGuideSigns.push_back({support(ramp,at,-1.f),rf::cross(up,at.right),s,
                tunnelSignClearance,index,HighwayGuideKind::Entrance});
            continue;
        }
        const auto route=highwayRouteNumber(host);
        const auto destination=highwayDestination(host,ramp.mergeDistance,ramp.mergeSide);
        const auto direction=std::string_view(destination).substr(route.size()+1u);
        for (float distance=9.f;distance<=57.f;distance+=2.f) {
            const auto candidate=motorwayEntryBoard(highway,index,distance);
            if (!candidate) continue;
            const auto [foot,board,normal]=*candidate;
            const auto across=rf::cross(up,normal);
            constexpr float width=MotorwayEntryBoard::width,height=MotorwayEntryBoard::height;
            if (!placeVerge(foot,normal,board,width,height)) continue;
            const unsigned owner=breakablePost(foot,normal,3.36f,.18f);
            signPost(art,foot,3.28f,false);
            const auto braceEnd=board-normal*.133f+across*.74f;
            for (float offset:{-.33f,.33f})
                art.beam(Galvanized,foot+up*(2.83f+offset),braceEnd+up*offset,.08f,.067f,zinc);
            art.beam(Galvanized,foot+up*1.63f,braceEnd-up*.33f,.065f,.067f,brace);
            HighwayPanel panel(art,board,normal,width,height);
            panel.motorway(-.79f,.255f,.48f);
            panel.text(route,0.f,.257f,.34f);
            panel.arrow(.795f,.25f,up,.46f);
            panel.rectangle(SignWhite,0.f,-.066f,width-.33f,.024f);
            panel.text(direction,0.f,-.321f,.274f);
            panel.publish(owner);
            lightHighwaySign(art,panel.face(),false,owner);
            art.art.highwayGuideSigns.push_back({foot,normal,distance,board.y-foot.y-height*.5f,
                index,HighwayGuideKind::Entrance});
            break;
        }
    }
    motorwaySpeedSigns(highway,[&](unsigned index,float station,float side,unsigned kph) {
        const auto& road=sections[index];
        const auto at=road.at(station);
        const auto forward=rf::cross(at.right,up)*Highway::travelSign(side);
        auto& existing=mounted[index][side>0.f];
        if (road.stadiumBranch()) {
            // Place the suspended roundel between adjacent rows of lights.
            // Keep the full headroom and the line of sight to exit panels.
            if (std::ranges::any_of(existing,[&](float other){ return std::abs(station-other)<66.f; })) return false;
            const auto center=at.at(-.5f*Highway::rampLaneWidth)+up*(tunnelSignClearance+.65f);
            const auto back=center+forward*.12f;
            for (float dx:{-.21f,.21f}) {
                const auto p=back+at.right*dx;
                art.beam(Galvanized,p,p+up*1.17f,.076f,.068f);
            }
            speedRoundel(art,center,forward*-1.f,1.25f,kph);
            ++art.art.highwaySigns;
            art.flush(SceneryLayer::Infrastructure);
        } else if (!shoulderFits(index,station,side) || !speedBoard(support(road,at,side),forward,kph,false))
            return false;
        existing.push_back(station);
        return true;
    });
}

} // namespace relay::scenery
