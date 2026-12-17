#pragma once

#include "art.hpp"

namespace relay::scenery {

struct StudioPanel {
    V3 position;
    float halfWidth,halfLength;
    float kelvin,lumens,radiance;
    Finish diffuser;
    uint64_t shadowId{};
    float yaw{};
    bool round{};
};

void installStudioFixtures(Art&,std::span<const StudioPanel>);
void installStudioLights(Art&,std::span<const StudioPanel>,V3 reflectionOrigin,Color roomBounce);

}
