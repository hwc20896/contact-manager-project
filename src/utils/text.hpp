///  @file text.hpp
#pragma once

#include <string>
#include <string_view>
#include <cstdint>

#include "utils/macros.hpp"

BEGIN_NAMESPACE(Text)

inline char32_t decodeUtf8(const std::string_view s, std::size_t& offset) {
    const auto lead = static_cast<uint8_t>(s[offset]);
    int len;
    char32_t cp;

    if (lead < 0x80)                { len = 1; cp = lead; }
    else if ((lead & 0xE0) == 0xC0) { len = 2; cp = lead & 0x1Fu; }
    else if ((lead & 0xF0) == 0xE0) { len = 3; cp = lead & 0x0Fu; }
    else if ((lead & 0xF8) == 0xF0) { len = 4; cp = lead & 0x07u; }
    else                            { ++offset; return 0xFFFD; }

    if (offset + len > s.size()) { offset = s.size(); return 0xFFFD; }

    for (int i = 1; i < len; ++i) {
        const auto cont = static_cast<uint8_t>(s[offset + i]);
        if ((cont & 0xC0) != 0x80) { ++offset; return 0xFFFD; }
        cp = (cp << 6) | (cont & 0x3Fu);
    }
    offset += len;
    return cp;
}

constexpr int charWidth(const char32_t cp) {
    if (cp < 0x20) return 0;                                   //  控制字符
    if (cp >= 0x0300 && cp <= 0x036F) return 0;                //  组合附加符号
    if (cp == 0x200B || cp == 0x200D) return 0;                //  ZWSP / ZWJ
    if (cp >= 0xFE00 && cp <= 0xFE0F) return 0;                //  变体选择符

    if (cp >= 0x1100  && cp <= 0x115F)  return 2;              //  Hangul Jamo
    if (cp >= 0x2E80  && cp <= 0x303E)  return 2;              //  CJK 部首、中文标点
    if (cp >= 0x3041  && cp <= 0x33FF)  return 2;              //  假名、注音、CJK 兼容
    if (cp >= 0x3400  && cp <= 0x4DBF)  return 2;              //  CJK 扩展 A
    if (cp >= 0x4E00  && cp <= 0x9FFF)  return 2;              //  CJK 基本区
    if (cp >= 0xA000  && cp <= 0xA4CF)  return 2;              //  彝文
    if (cp >= 0xAC00  && cp <= 0xD7A3)  return 2;              //  Hangul 音节
    if (cp >= 0xF900  && cp <= 0xFAFF)  return 2;              //  CJK 兼容表意
    if (cp >= 0xFE10  && cp <= 0xFE19)  return 2;
    if (cp >= 0xFE30  && cp <= 0xFE6F)  return 2;
    if (cp >= 0xFF00  && cp <= 0xFF60)  return 2;              //  全角 ASCII
    if (cp >= 0xFFE0  && cp <= 0xFFE6)  return 2;
    if (cp >= 0x1F300 && cp <= 0x1F64F) return 2;              //  emoji
    if (cp >= 0x1F900 && cp <= 0x1F9FF) return 2;
    if (cp >= 0x20000 && cp <= 0x3FFFD) return 2;              //  CJK 扩展 B 及以上

    return 1;
}

inline int displayWidth(const std::string_view s) {
    int total = 0;
    for (std::size_t i = 0; i < s.size();) {
        total += charWidth(decodeUtf8(s, i));
    }
    return total;
}

inline std::string truncateTo(const std::string_view s, const int columns) {
    std::string out;
    int used = 0;
    for (std::size_t i = 0; i < s.size();) {
        const std::size_t start = i;
        const int width = charWidth(decodeUtf8(s, i));
        if (used + width > columns) break;
        out.append(s.substr(start, i - start));
        used += width;
    }
    return out;
}

inline std::string padRight(const std::string_view s, const int columns) {
    std::string out = truncateTo(s, columns);
    if (const int spill = columns - displayWidth(out); spill > 0) {
        out.append(static_cast<std::size_t>(spill), ' ');
    }
    return out;
}

END_NAMESPACE
