#pragma once
#include <array>
#include <string_view>

namespace relay::art {
inline constexpr std::array<std::array<unsigned char,7>,37> stencil{{
    {{14,17,17,31,17,17,17}},{{30,17,17,30,17,17,30}},{{15,16,16,16,16,16,15}},{{30,17,17,17,17,17,30}},
    {{31,16,16,30,16,16,31}},{{31,16,16,30,16,16,16}},{{15,16,16,23,17,17,15}},{{17,17,17,31,17,17,17}},
    {{14,4,4,4,4,4,14}},{{7,2,2,2,18,18,12}},{{17,18,20,24,20,18,17}},{{16,16,16,16,16,16,31}},
    {{17,27,21,21,17,17,17}},{{17,25,25,21,19,19,17}},{{14,17,17,17,17,17,14}},{{30,17,17,30,16,16,16}},
    {{14,17,17,17,21,18,13}},{{30,17,17,30,20,18,17}},{{15,16,16,14,1,1,30}},{{31,4,4,4,4,4,4}},
    {{17,17,17,17,17,17,14}},{{17,17,17,17,17,10,4}},{{17,17,17,21,21,27,17}},{{17,17,10,4,10,17,17}},
    {{17,17,10,4,4,4,4}},{{31,1,2,4,8,16,31}},
    {{14,17,17,17,17,17,14}},{{4,12,4,4,4,4,14}},{{14,17,1,2,4,8,31}},{{30,1,1,14,1,1,30}},
    {{2,6,10,18,31,2,2}},{{31,16,16,30,1,1,30}},{{14,16,16,30,17,17,14}},{{31,1,2,4,8,8,8}},
    {{14,17,17,14,17,17,14}},{{14,17,17,15,1,1,14}},{{1,1,2,4,8,16,16}}
}};

// Processing runs keeps each row of a glyph a small number of quads.
template<class Draw>
void stencilRuns(std::string_view text,Draw draw) {
    const float center=(float(text.size())*6.f-1.f)*.5f;
    for (std::size_t index=0;index<text.size();++index) {
        const char raw=text[index];
        const char ch=raw>='a' && raw<='z'?char(raw-'a'+'A'):raw;
        const bool digit=ch>='0' && ch<='9';
        if (!(ch>='A' && ch<='Z') && !digit && ch!='/') continue;
        const auto glyph=std::size_t(ch=='/'?36:digit?ch-'0'+26:ch-'A');
        for (int row=0;row<7;++row) {
            const auto bits=stencil[glyph][std::size_t(row)];
            for (int x=0;x<5;) {
                if (!(bits&(16>>x))) { ++x; continue; }
                const int first=x;
                do { ++x; } while (x<5 && (bits&(16>>x)));
                const float x0=float(index)*6.f+float(first)-center,y=3.5f-float(row);
                draw(x0,x0+float(x-first)-.065f,y,y-.93f);
            }
        }
    }
}
}
