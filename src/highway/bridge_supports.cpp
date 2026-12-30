#include <algorithm>
#include <iterator>
#include "highway.hpp"
#include "city_layout.hpp"
#include "city_survey.hpp"
#ifndef APEX_RELAY_SURVEY_ROAD_GRADES
#include "highway_levels.hpp"
#endif

#include <cmath>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include "highway/geometry_detail.hpp"

namespace relay {

using namespace highway_detail;

HighwayBridgePlan Highway::bridgePlan(const CityLayout& city) const {
    HighwayBridgePlan result;
    struct Foundation { V3 position; float radius; };
    std::map<std::pair<int,int>,std::vector<Foundation>> foundations;
    const auto onServiceParcel=[&](V3 p,float margin) {
        return city.occupiesGarage(p,margin) || std::ranges::any_of(city.fuelSites(),[&](const FuelSite& site) {
            return !site.name.empty() && site.occupies(p,margin);
        });
    };
    const auto foundationClear=[&](V3 p,float radius) {
        for (int x=cell(p.x-radius-4.f);x<=cell(p.x+radius+4.f);++x)
            for (int z=cell(p.z-radius-4.f);z<=cell(p.z+radius+4.f);++z) {
                const auto entry=foundations.find({x,z});
                if (entry!=foundations.end() && std::ranges::any_of(entry->second,[&](const Foundation& base) {
                    return rf::flatDistance(base.position,p)<radius+base.radius+.21f;
                })) return false;
            }
        return true;
    };
    for (unsigned index=0;index<sections_.size();++index) {
        const auto& road=sections_[index];
        const bool mainline=road.mainline();
        const float spacing=mainline?38.f:28.f;
        const auto joined=[&](const HighwayStation& station) {
            if (mainline) return false;
            const auto first=station.at(road.edge(station,-1.f)),last=station.at(road.edge(station,1.f));
            const auto [low,high]=bounds(std::array{first,last});
            std::vector<std::pair<float,float>> overlap;
            for (const auto other:nearby(low,high)) {
                if (other.road!=road.mergeHighway && other.road!=road.sourceHighway) continue;
                const auto& host=sections_[other.road];
                if ((other.road==road.mergeHighway && station.distance+1.f<road.stations[road.levelStart].distance) ||
                    (other.road==road.sourceHighway && station.distance-1.f>road.stations[road.sourceLevelEnd].distance))
                    continue;
                if (const auto interval=jsd::footprintInterval(first,last,footprint(host,other.from)))
                    overlap.push_back(*interval);
            }
            // A welded merge diaphragm can transfer the ramp load before its
            // centerline reaches the host slab. Count the union of tied sections.
            std::ranges::sort(overlap);
            float covered=0.f,end=0.f;
            for (const auto& [start,finish]:overlap) {
                covered+=std::max(0.f,finish-std::max(start,end));
                end=std::max(end,finish);
            }
            return covered>=.28f;
        };
        const auto elevated=[&](float distance) {
            const auto station=road.atRouteDistance(distance);
            // A bore is self-supporting. Its above-ground approaches still
            // need the ordinary supports, particularly over the river.
            if (road.covered(station.distance) || joined(station)) return false;
            unsigned raised=0;
            for (float part:{-.50f,0.f,.50f}) {
                const auto p=station.at(part*std::abs(road.edge(station,part<0.f?-1.f:1.f)));
                raised+=p.y-deckThickness-city.elevation(p.x,p.z)>.94f;
            }
            return raised>=2u;
        };
        const auto fit=[&](float distance,float tributary)->std::optional<HighwaySupport> {
            if (!elevated(distance)) return {};
            const auto station=road.atRouteDistance(distance);
            const auto forward=tangent(station);
            const float width=road.edge(station,1.f)-road.edge(station,-1.f);
            const float altitude=station.center.y-city.elevation(station.center.x,station.center.z);
            const float scale=std::sqrt(width/(mainline?2.f*ringHalfWidth:2.f*road.halfWidth));
            // Approximate increased tributary load and taller-pier slenderness within the game scale.
            const float demand=rf::mix(.81f,1.21f,rf::clamp((tributary-17.f)/43.f))*scale;
            const float slenderness=rf::mix(1.f,1.30f,rf::clamp((altitude-5.f)/22.f));
            HighwaySupport support{index,station.distance,width*(mainline?.41f:.385f),
                (mainline?2.36f:1.88f)*demand,(mainline?.82f:.66f)*demand,
                (mainline?1.67f:1.35f)*demand*slenderness};
            const float capTop=station.center.y-deckThickness-HighwaySupport::bearingHeight;
            const float capBottom=capTop-support.capHeight;
            bool capClear=true;
            for (float lateral=-support.capHalfWidth;capClear && lateral<support.capHalfWidth+.5f;lateral+=.5f) {
                for (float depth:{-support.capDepth*.5f,0.f,support.capDepth*.5f}) {
                    const auto p=station.at(std::min(lateral,support.capHalfWidth))+forward*depth;
                    const auto belowDeck=contact({p.x,station.center.y-deckThickness-.05f,p.z},0.f);
                    const auto ground=city.paving(p.x,p.z);
                    if ((belowDeck && belowDeck->section!=index && capBottom-belowDeck->height<streetClearance) ||
                        ((ground.verge<.20f || ground.driveway) && capBottom-ground.elevation<streetClearance) ||
                        (city.waterAt(p.x,p.z) && capBottom-CityLayout::waterLevel<waterClearance)) {
                        capClear=false;
                        break;
                    }
                }
            }
            const auto foot=[&](float fraction,float head)->std::optional<HighwaySupport::Foot> {
                const float edge=std::abs(road.edge(station,fraction<0.f?-1.f:1.f));
                const float offset=fraction*std::min(edge,support.capHeight>0.f?support.capHalfWidth/.88f:edge);
                auto p=station.at(offset);
                const float half=support.columnWidth*.5f+HighwaySupport::footingOverhang;
                const float radius=half*1.414214f;
                const float margin=radius+.60f;
                if (std::abs(offset)+support.columnWidth*.5f>edge || city.landUse(p)==LandUse::Civic ||
                    city.sidewalkClearance(p)<margin || onServiceParcel(p,margin) || !foundationClear(p,radius)) return {};
                float lowest=city.elevation(p.x,p.z),highest=lowest;
                for (float across:{-half,0.f,half}) for (float along:{-half,0.f,half}) {
                    const auto corner=p+station.right*across+forward*along;
                    const float ground=city.elevation(corner.x,corner.z);
                    if (cutDistance({corner.x,ground,corner.z})<.6f) return {};
                    lowest=std::min(lowest,ground);
                    highest=std::max(highest,ground);
                    const auto belowDeck=contact({corner.x,station.center.y-deckThickness-.05f,corner.z},0.f);
                    if (belowDeck && belowDeck->section!=index && belowDeck->height>=ground-.12f) return {};
                }
                if (head-highest<1.10f || highest-lowest>2.65f) return {};
                const bool wet=city.waterDistance(p.x,p.z)<-.45f;
                p.y=lowest;
                return HighwaySupport::Foot{p,wet,(wet?2.8f:.9f)+support.columnWidth*.36f};
            };
            const auto makePair=[&](float head) {
                constexpr std::array pairs{std::array{-.49f,.49f},std::array{-.33f,.60f},std::array{-.60f,.33f},
                    std::array{-.73f,.73f},std::array{-.55f,.80f},std::array{-.80f,.55f}};
                for (const auto& [left,right]:pairs) {
                    const auto a=foot(left,head),b=foot(right,head);
                    if (!a || !b || rf::flatDistance(a->ground,b->ground)<
                        (support.columnWidth+HighwaySupport::footingOverhang*2.f)*1.414214f+.21f) continue;
                    support.feet={*a,*b};
                    support.footCount=2;
                    return true;
                }
                return false;
            };
            const auto makeSingle=[&](float head,float limit) {
                for (float offset:{0.f,-limit*.40f,limit*.40f,-limit*.72f,limit*.72f,-limit,limit}) {
                    const auto base=foot(offset,head);
                    if (!base) continue;
                    support.feet[0]=*base;
                    support.footCount=1;
                    return true;
                }
                return false;
            };
            if (capClear && (mainline || road.lanes()>1u) && makePair(capBottom)) return support;
            if (capClear) {
                support.columnWidth=(mainline?2.18f:1.50f)*demand*slenderness;
                if (makeSingle(capBottom,mainline?.34f:.43f)) return support;
            }
            // Tight crossings use a pier diaphragm inside the structural depth of the deck.
            support.capHeight=0.f;
            support.columnWidth=(mainline?1.78f:1.35f)*demand*slenderness;
            if (mainline && makePair(capTop)) return support;
            support.columnWidth=(mainline?2.22f:1.56f)*demand*slenderness;
            if (makeSingle(capTop,mainline?.66f:.65f)) return support;
            return {};
        };
        const auto place=[&](float left,float right,float nominal,float tributary) -> std::optional<float> {
            // Check narrow gaps between lower decks and street crossings
            // starting at the nominal pier station and searching outward.
            for (unsigned step=0;step<=100u;++step) {
                const float offset=float((step+1u)/2u)*.5f*(step%2u?-1.f:1.f);
                const float distance=nominal+offset;
                if (distance<left || distance>right) continue;
                auto bent=fit(distance,tributary);
                if (!bent) continue;
                const float radius=(bent->columnWidth*.5f+HighwaySupport::footingOverhang)*1.414214f;
                for (unsigned n=0;n<bent->footCount;++n) {
                    const auto p=bent->feet[n].ground;
                    foundations[{cell(p.x),cell(p.z)}].push_back({p,radius});
                }
                result.supports.push_back(*bent);
                return distance;
            }
            return {};
        };
        const auto span=[&](float first,float last) {
            const float length=last-first;
            if (length<5.f) return;
            const float depth=std::clamp(length/18.f-deckThickness,.18f,3.8f);
            float clear=depth;
            float overhead=100.f;
            const auto closedEdges=[&](float distance) {
                const auto at=road.atRouteDistance(distance);
                return hasBarrier(index,at.distance,-1.f) && hasBarrier(index,at.distance,1.f);
            };
            float trussStart=first,trussEnd=last;
            // End steel members before a merge shoulder peels away. The intervening
            // short diaphragm transfers their load into the joined deck.
            constexpr float minimumTrussFraction=.80f,maxTransferLength=15.f;
            const float allowedTrim=std::min(maxTransferLength,length*(1.f-minimumTrussFraction));
            while (trussStart-first<allowedTrim && !closedEdges(trussStart)) trussStart+=.50f;
            while (last-trussEnd<allowedTrim && !closedEdges(trussEnd)) trussEnd-=.50f;
            bool trussClear=length>spacing*1.68f && trussEnd-trussStart>length*minimumTrussFraction &&
                closedEdges(trussStart) && closedEdges(trussEnd);
            for (float distance=first;distance<last+1.25f;distance+=1.25f) {
                const auto at=road.atRouteDistance(std::min(distance,last));
                const auto roomBelow=[&](float lateral) {
                    const auto sample=at.at(lateral);
                    const float bottom=sample.y-deckThickness;
                    const auto paving=city.paving(sample.x,sample.z);
                    const bool trafficked=paving.verge<.20f || paving.driveway;
                    clear=std::min(clear,bottom-paving.elevation-(trafficked?streetClearance:.25f));
                    if (city.waterAt(sample.x,sample.z))
                        clear=std::min(clear,bottom-CityLayout::waterLevel-waterClearance);
                    const auto low=contact({sample.x,bottom-.05f,sample.z},0.f);
                    if (low && low->section!=index) clear=std::min(clear,bottom-low->height-streetClearance);
                };
                for (float side:{-1.f,1.f}) for (float edge:{-1.f,0.f,1.f}) {
                    const float flange=road.mainline()?.69f:.44f;
                    roomBelow(side*road.halfWidth*(road.mainline()?.62f:.44f)+edge*flange);
                    if (road.mainline()) roomBelow(side*road.halfWidth*.245f+edge*flange);
                }
                if (!trussClear || distance<trussStart || distance>trussEnd) continue;
                trussClear=closedEdges(distance);
                for (const float part:{-.99f,-.70f,-.34f,0.f,.34f,.70f,.99f}) {
                    const auto sample=at.at(part*std::abs(road.edge(at,part<0.f?-1.f:1.f)));
                    // A through truss cannot extend into a flyover above the span.
                    for (const auto other:nearby(sample,sample)) {
                        if (other.road==index) continue;
                        const auto& crossing=sections_[other.road];
                        const auto& a=crossing.stations[other.from];
                        const auto& b=crossing.stations[other.from+1u];
                        if (std::min(a.center.y,b.center.y)<sample.y+deckThickness+.20f) continue;
                        if (!jsd::footprintInterval(sample,sample+V3{.001f,0,0},footprint(crossing,other.from))) continue;
                        overhead=std::min(overhead,std::min(a.center.y,b.center.y)-sample.y-deckThickness-.18f);
                    }
                }
            }
            float truss=0.f;
            if (trussClear && clear<depth*.65f) {
                const float through=std::clamp(length/12.f,6.35f,16.5f);
                if (overhead>through+.15f) truss=through;
                else if (length<=112.f) {
                    // A lower deck can carry a pony truss along its barriers
                    // without raising cross-bracing into the overpass above.
                    const float pony=std::min({overhead-.23f,length/16.f,5.92f});
                    if (pony>=std::max(2.85f,length/22.f)) truss=pony;
                }
            }
            result.spans.push_back({index,first,last,std::max(0.f,clear),truss,trussStart,trussEnd});
        };
        const auto run=[&](float start,float end) {
            const float length=end-start;
            if (length<5.f) return;
            const unsigned intervals=std::max(1u,unsigned(std::ceil(length/spacing)));
            const float bay=length/float(intervals);
            std::vector<float> positions{start};
            for (unsigned i=1;i<intervals;++i) {
                const float nominal=start+float(i)*bay;
                if (const auto placed=place(positions.back()+11.f,std::min(end-9.f,nominal+bay*.43f),nominal,bay))
                    positions.push_back(*placed);
            }
            positions.push_back(end);
            // Recover usable off-grid pier sites in runs broken by intersections or services.
            for (std::size_t n=1;n<positions.size();++n) {
                const float left=positions[n-1u],right=positions[n];
                if (right-left<spacing*1.53f) continue;
                for (const float part:{.50f,.34f,.66f,.22f,.78f}) {
                    if (const auto placed=place(left+13.f,right-13.f,rf::mix(left,right,part),
                            std::min(spacing*1.35f,(right-left)*.60f))) {
                        positions.insert(positions.begin()+std::ptrdiff_t(n),*placed);
                        --n;
                        break;
                    }
                }
            }
            for (std::size_t n=1;n<positions.size();++n) span(positions[n-1u],positions[n]);
        };
        float first=0.f;
        if (road.ring()) {
            for (float distance=0.f;distance<road.length();distance+=5.f) {
                if (!elevated(distance)) { first=distance; break; }
            }
        }
        const float last=first+road.length();
        float begin=-1.f;
        for (float distance=first;distance<last;distance+=3.f) {
            const float middle=(distance+std::min(distance+3.f,last))*.5f;
            if (elevated(middle)) {
                if (begin<0.f) begin=distance;
            } else if (begin>=0.f) {
                run(begin,distance);
                begin=-1.f;
            }
        }
        if (begin>=0.f) run(begin,last);
    }
    std::ranges::sort(result.supports,{},[](const HighwaySupport& support) {
        return std::pair{support.section,support.distance};
    });
    return result;
}

} // namespace relay
