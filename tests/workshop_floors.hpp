#pragma once

#include "scenery/workshop_plan.hpp"

#include <algorithm>
#include <stdexcept>

namespace relay::scenery::test {

inline void workshopFloors() {
    std::array<bool,unsigned(WorkshopBranch::Count)> tested{};
    std::vector<WorkshopFloorPlan> layouts;
    for (const auto& site:cityLayout().garages()) {
        const auto branch=site.workshopBranch();
        if (branch==WorkshopBranch::Count) continue;
        if (tested[unsigned(branch)])
            throw std::runtime_error("Two occupied workshop sites have the same architecture");
        tested[unsigned(branch)]=true;
        const auto floor=workshopFloor(site);
        const auto& plan=workshopFloorPlan(branch);
        const auto layout=placeWorkshopBays(floor,plan);
        for (unsigned i=0;i<layout.count;++i) {
            const auto& bay=layout.bays[i];
            const auto half=bay.halfExtent();
            const bool clearLane=std::abs(bay.center.x)-half.x>=workshopDriveHalfWidth-.001f ||
                bay.center.z+half.z<-3.70f;
            if (!clearLane ||
                std::abs(bay.center.x)+half.x>floor.halfWidth-.10f ||
                bay.center.z-half.z<floor.rear+.19f || bay.center.z+half.z>floor.front-.19f)
                throw std::runtime_error(std::string(site.label())+" has equipment in its driving lane or wall");
            for (unsigned j=0;j<i;++j) {
                const auto delta=bay.center-layout.bays[j].center;
                const auto reach=half+layout.bays[j].halfExtent();
                if (std::abs(delta.x)<reach.x+.12f && std::abs(delta.z)<reach.z+.12f)
                    throw std::runtime_error(std::string(site.label())+" has overlapping service bays");
            }
        }
        for (const auto& existing:layouts)
            if (std::ranges::is_permutation(plan,existing))
                throw std::runtime_error("Workshop floor plans repeat the same equipment arrangement");
        layouts.push_back(plan);
    }
    if (!std::ranges::all_of(tested,[](bool present) { return present; }))
        throw std::runtime_error("A workshop floor plan has no corresponding city location");
}

} // namespace relay::scenery::test
