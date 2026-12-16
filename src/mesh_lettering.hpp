#pragma once

#include "sign_glyph_data.hpp"

#include <string_view>

namespace relay::art {

inline constexpr float signFontY=7.f/1493.f,signFontX=signFontY*.90f;
inline constexpr float signTracking=.24f;

inline const sign_font::Glyph& signGlyph(unsigned char ch) {
    return sign_font::glyphs[ch>=32 && ch<=126?ch-32u:0u];
}

inline float signWidth(std::string_view text) {
    float width=0.f;
    for (const unsigned char ch:text) {
        if ((ch&0xc0u)==0x80u) continue;
        width+=float(signGlyph(ch).advance)*signFontX+signTracking;
    }
    return text.empty()?0.f:width-signTracking;
}

template<class Draw>
void signSpans(std::string_view text,Draw draw) {
    float x=-signWidth(text)*.5f;
    for (const unsigned char ch:text) {
        if ((ch&0xc0u)==0x80u) continue;
        const auto glyph=signGlyph(ch);
        for (unsigned index=glyph.first;index<unsigned(glyph.first)+glyph.count;++index) {
            const auto span=sign_font::shapes[index];
            draw(x+float(span.bottomLeft)*signFontX,x+float(span.bottomRight)*signFontX,
                 x+float(span.topLeft)*signFontX,x+float(span.topRight)*signFontX,
                 float(span.bottom)*signFontY-3.5f,float(span.top)*signFontY-3.5f);
        }
        x+=float(glyph.advance)*signFontX+signTracking;
    }
}
}
