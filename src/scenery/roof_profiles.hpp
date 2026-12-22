#pragma once

#include <array>
#include <utility>

namespace relay::scenery {

// Section from left eave to right eave. Both roof halves drain outward.
constexpr auto raisedRidge(float half,float peak) {
    return std::array{std::pair{-half,0.f},std::pair{-half*.38f,peak*.46f},
        std::pair{0.f,peak},std::pair{half*.38f,peak*.46f},std::pair{half,0.f}};
}

} // namespace relay::scenery
