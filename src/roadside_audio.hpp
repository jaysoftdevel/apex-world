#pragma once

#include <jsd/pcm_audio.hpp>
#include <array>

namespace relay {
inline constexpr unsigned roadsideSoundKinds=6u;
// Release and subsequent contact samples, in RoadsideKind order.
using RoadsideSounds=std::array<std::array<jsd::audio::PcmBuffer,2>,roadsideSoundKinds>;
RoadsideSounds makeRoadsideSounds();
}
