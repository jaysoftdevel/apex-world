#pragma once

#include "scenery/fixture_clearance.hpp"

#include <memory>
#include <stdexcept>

namespace relay::scenery::test {
inline void fixtureClearance() {
    FixtureClearance index;
    auto world=std::make_unique<WorldArt>();
    const auto require=[](bool pass) {
        if (!pass) throw std::runtime_error("Street fixture clearance regression");
    };
    // Two crossing slabs in the same negative grid cells. A post below
    // both decks is viable, but an arm can clip a deck between safe tips.
    index.slab({-23,6,-3},{-21,6,-3},{-21,8,3},{-23,8,3},1.f);
    index.slab({-28,14,-4},{-15,14,-4},{-15,14,4},{-28,14,4},1.2f);
    const auto arm=[&](V3 a,V3 b,float radius=.18f) {
        return index.fits(*world,a,b,radius,-1.e6f,false);
    };
    require(!arm({-26,6.6f,0},{-17,6.6f,0}));
    require(arm({-26,5.6f,0},{-17,5.6f,0}));
    require(!arm({-26,6.f,-2},{-17,6.f,-2}));
    require(arm({-26,6.f,2},{-17,6.f,2}));
    require(!arm({-26,6.3f,0},{-23.1f,6.3f,0}));
    require(index.fits(*world,{-22,7,0},{-22,11,0},.2f,7.25f,true));
    require(!index.fits(*world,{-22,7,0},{-22,13,0},.2f,7.25f,true));
    index.reserve({-22,7,0},{-22,11,0},.2f,true,7.25f);
    require(!arm({-29,9,0},{-15,9,0}));
    require(arm({-29,11.8f,0},{-15,11.8f,0}));
    world->obstacles.push_back({{12,2,0},{1,2,2},rf::pi*.25f});
    require(!arm({6,3,-2},{16,3,2}));
    require(arm({6,5,-2},{16,5,2}));
    // A ground-level signal can stand clear of the viaduct and still
    // hang its entire head just above the asphalt. Test the volume over
    // the banked deck, including the flared auxiliary lane at the far end.
    index.slab({26,6,-5},{32,6,-5},{35,7,5},{26,7,5},Highway::deckThickness,Highway::streetClearance);
    require(!arm({23,7.4f,0},{38,7.4f,0}));
    require(!index.fits(*world,{29,6.6f,0},{29,7.66f,0},.37f,{},true));
    require(!arm({34,7.8f,4},{36,7.8f,4}));
    require(!arm({23,11.50f,0},{38,11.50f,0}));
    require(arm({23,11.80f,0},{38,11.80f,0}));
    require(arm({23,5.1f,0},{38,5.1f,0}));
    // A proxy crossbar must remain clear even when the detailed lamp
    // points away from the deck and the mast itself is outside it.
    require(arm({24,8,0},{21,8,0}));
    require(!index.proxyFits({21,8,0},{27,8,0},.18f));
    require(index.proxyFits({21,12,0},{27,12,0},.18f));
    // Only the local highway support can waive contact at the mounting
    // plane. An ordinary bridge or another ramp cannot hide a conflict.
    const V3 foot{26,6.5f,0},top{26,12,0};
    require(!index.fits(*world,foot,top,.16f,6.75f,true));
    require(!index.fits(*world,{26,8,0},top,.16f,FixtureMount::barrier(8.f),true));
    const auto mount=FixtureMount::barrier(foot.y);
    require(index.fits(*world,foot,top,.16f,mount,true));
    index.reserve(foot,top,.16f,true,mount);
    index.finish(*world);
    require(world->fixtureAudit.checked==2u && !world->fixtureAudit.conflicts);
}
} // namespace relay::scenery::test
