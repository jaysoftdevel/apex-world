#pragma once

#include "city_layout.hpp"

#include <algorithm>
#include <cmath>

namespace relay {

template<class Add>
void CityLayout::index(V3 a,V3 b,float padding,Add add) {
    const int left=std::max(0,int(std::floor((std::min(a.x,b.x)-bounds_.lo.x-padding)/cellSize)));
    const int right=std::min(columns-1,int((std::max(a.x,b.x)-bounds_.lo.x+padding)/cellSize));
    const int bottom=std::max(0,int(std::floor((std::min(a.z,b.z)-bounds_.lo.z-padding)/cellSize)));
    const int top=std::min(rows-1,int((std::max(a.z,b.z)-bounds_.lo.z+padding)/cellSize));
    for (int z=bottom;z<=top;++z)
        for (int x=left;x<=right;++x)
            add(cells_[std::size_t(z*columns+x)]);
}

} // namespace relay
