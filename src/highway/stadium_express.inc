// Two independent carriageways. Every station is in the direction of travel.
// Match the host tangent at each gore and keep the district crossing straight.
HighwaySection stadiumExpress(const std::vector<HighwaySection>& roads,unsigned m5,bool north) {
    HighwaySection road{north?"M45 Stadium Express North":"M45 Stadium Express South",
        {},Highway::connectorHalfWidth,north?2940.f:13220.f,north?-1.f:1.f,0u,0.f,true};
    road.interchange=north?70u:71u;
    road.sourceHighway=north?0u:m5;
    road.sourceMergeDistance=north?13500.f:1550.f;
    road.sourceMergeSide=-1.f;
    road.mergeHighway=north?m5:0u;
    const auto start=roads[road.sourceHighway].at(road.sourceMergeDistance);
    const auto end=roads[road.mergeHighway].at(road.mergeDistance);
    const auto x=north?-2048.f:-1994.f;
    const V3 heading{0,0,north?1.f:-1.f};
    V3 p=start.at(-Highway::connectorLaneCenter),v=tangent(start);
    const auto arc=[&](V3 q,V3 w,float in,float out) {
        p.y=q.y=0.f;
        const unsigned n=unsigned(std::ceil((rf::flatDistance(p,q)+in+out)/3.f));
        appendQuintic(road,p,p+v*in,p+v*(2.f*in),q-w*(2.f*out),q-w*out,q,n,road.stations.empty());
        p=q;
        v=w;
    };
    if (north) {
        arc({x,0,1330},heading,52,80);
        arc({x,0,2580},heading,250,250);
    } else {
        arc({x,0,2580},heading,170,175);
        arc({x,0,1120},heading,292,292);
        arc({-1950,0,975},heading,34,32);
        arc({-2065,0,819},rf::normalized(V3{-1,0,-.38f}),49,51);
    }
    arc(end.at(road.mergeSide*Highway::connectorLaneCenter),tangent(end,-road.mergeSide),north?160:30,north?163:30);
    return road;
}

// Retain the host's grade across the whole shared pavement. Use eased
// transitions into the level central crossing, independent of surface relief.
void gradeStadium(const std::vector<HighwaySection>& roads,HighwaySection& road,const CityLayout& city) {
    const float floor=road.interchange==70u?16.15f:15.65f;
    auto& nodes=road.stations;
    const auto hostLevel=[](const HighwaySection& host,V3 p,float near) {
        const auto a=host.at(near);
        auto b=host.at(near+rf::dot(p-a.center,tangent(a)));
        for (int n=0;n<3;++n) b=host.at(b.distance+rf::dot(p-b.center,tangent(b)));
        return b.at(rf::dot(p-b.center,b.right)).y;
    };
    const auto first=road.sourceLevelEnd,last=road.levelStart;
    const auto level=[&](unsigned i,bool source,float offset=0.f) {
        if (source && !road.connector()) {
            const auto p=nodes.front().center;
            return city.elevation(p.x,p.z)+.012f;
        }
        const float side=source?road.sourceMergeSide:road.mergeSide;
        const float along=source?nodes[i].distance:(nodes[i].distance-road.length())*(road.entrance?1.f:-1.f);
        return hostLevel(roads[source?road.sourceHighway:road.mergeHighway],nodes[i].center+nodes[i].right*offset,
            (source?road.sourceMergeDistance:road.mergeDistance)-side*along);
    };
    const auto descent=[floor](float h,float d,float run,float slope) {
        const float t=rf::clamp(d/run);
        constexpr float ease=.19f;
        const float b=std::min(t,1.f-t);
        const float u=(b<ease?b*b/(2.f*ease):b-.5f*ease)/(1.f-ease);
        const float lead=std::min(t,ease);
        return rf::mix(h,floor,t<.5f?u:1.f-u)+slope*run*lead*(1.f-lead/ease)*(1.f-lead/ease);
    };
    const float start=nodes[first].distance,finish=nodes[last].distance;
    const float source=level(first,true),target=level(last,false);
    const float slopeIn=first?(source-level(first-1,true))/(start-nodes[first-1].distance):0.f;
    const float slopeOut=(target-level(last+1,false))/(nodes[last+1].distance-finish);
    const bool north=road.interchange==70u;
    const float runIn=road.connector()?(north?265.f:464.f):std::min(finish-start,road.entrance?(north?281.f:372.f):(north?367.f:312.f));
    const float runOut=road.connector()?(north?436.f:248.f):0.f;
    for (unsigned i=0;i<nodes.size();++i) {
        auto& a=nodes[i];
        if (i<=first) a.center.y=level(i,true);
        else if (i>=last) a.center.y=level(i,false);
        else if (a.distance<start+runIn) a.center.y=descent(source,a.distance-start,runIn,slopeIn);
        else if (a.distance>finish-runOut) a.center.y=descent(target,finish-a.distance,runOut,slopeOut);
        else a.center.y=floor;
        if (road.connector() && (i<=first || i>=last)) {
            const bool incoming=i<=first;
            const float edge=road.halfWidth;
            a.crossfall=(level(i,incoming,edge)-level(i,incoming,-edge))/(2.f*edge);
        }
    }
    for (unsigned i=0;i<nodes.size();++i) {
        const auto delta=nodes[std::min(i+1u,unsigned(nodes.size()-1))].center-nodes[i?i-1:0].center;
        if (road.connector() && i>first && i<last)
            nodes[i].crossfall=nodes[first].crossfall*(1.f-smoothUnit((nodes[i].distance-start)/21.f))+
                nodes[last].crossfall*(1.f-smoothUnit((finish-nodes[i].distance)/21.f));
        nodes[i].normal=rf::normalized(rf::cross(delta,nodes[i].right+V3{0,nodes[i].crossfall,0}));
    }
    const auto snap=[&](float d) {
        auto it=std::ranges::lower_bound(nodes,d,{},&HighwayStation::distance);
        return it==nodes.end()?road.length():it->distance;
    };
    road.portalStart=snap(road.connector()?(north?238.f:448.f):(north?(road.entrance?152.f:153.f):(road.entrance?230.f:142.f)));
    road.portalEnd=road.connector()?snap(road.length()-(north?491.f:302.f)):road.length();
}
