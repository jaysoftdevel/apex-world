#pragma once

#include <functional>
#include <string_view>

namespace relay {

using LoadingProgress=std::function<void(std::string_view,float)>;

} // namespace relay
