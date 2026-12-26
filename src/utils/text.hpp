/**
 * @file text.hpp
 * @brief Text utilities.
 */
#pragma once

#include <string>
#include <string_view>
#include <cstdint>

namespace Text {
    /**
     * @brief Decodes a single Unicode code point from a UTF-8 string.
     * @param s The string to decode.
     * @param offset The offset in the string to start decoding from.
     * @return The decoded code point, or 0xFFFD on error.
     */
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

    /**
     * @brief Calculates the display width of a Unicode code point.
     * @param cp The code point to measure.
     * @return int The width in columns.
     */
    constexpr int charWidth(const char32_t cp) {
        if (cp < 0x20) return 0;                                   //  Control characters
        if (cp >= 0x0300 && cp <= 0x036F) return 0;                //  Combining Diacritical Marks
        if (cp == 0x200B || cp == 0x200D) return 0;                //  Zero-Width Space / Zero-Width Joiner
        if (cp >= 0xFE00 && cp <= 0xFE0F) return 0;                //  Variation Selectors

        if (cp >= 0x1100  && cp <= 0x115F)  return 2;              //  Hangul Jamo
        if (cp >= 0x2E80  && cp <= 0x303E)  return 2;              //  CJK Radicals, Chinese Punctuation
        if (cp >= 0x3041  && cp <= 0x33FF)  return 2;              //  Hiragana, Katakana, CJK Compatibility
        if (cp >= 0x3400  && cp <= 0x4DBF)  return 2;              //  CJK Extended A
        if (cp >= 0x4E00  && cp <= 0x9FFF)  return 2;              //  CJK Basic
        if (cp >= 0xA000  && cp <= 0xA4CF)  return 2;              //  Yi
        if (cp >= 0xAC00  && cp <= 0xD7A3)  return 2;              //  Hangul Syllables
        if (cp >= 0xF900  && cp <= 0xFAFF)  return 2;              //  CJK Compatibility Ideographs
        if (cp >= 0xFE10  && cp <= 0xFE19)  return 2;
        if (cp >= 0xFE30  && cp <= 0xFE6F)  return 2;
        if (cp >= 0xFF00  && cp <= 0xFF60)  return 2;              //  Fullwidth ASCII
        if (cp >= 0xFFE0  && cp <= 0xFFE6)  return 2;
        if (cp >= 0x1F300 && cp <= 0x1F64F) return 2;              //  Emojis
        if (cp >= 0x1F900 && cp <= 0x1F9FF) return 2;
        if (cp >= 0x20000 && cp <= 0x3FFFD) return 2;              //  CJK Extended B and above

        return 1;
    }

    /**
     * @brief Calculates the display width of a string.
     * @param s The string to measure.
     * @return int The width in columns.
     */
    inline int displayWidth(const std::string_view s) {
        int total = 0;
        for (std::size_t i = 0; i < s.size();) {
            total += charWidth(decodeUtf8(s, i));
        }
        return total;
    }

    /**
     * @brief Truncates a string to a given number of columns.
     * @param s The string to truncate.
     * @param columns The maximum number of columns.
     * @return std::string The truncated string.
     */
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

    /**
     * @brief Pads a string to a given number of columns.
     * @param s The string to pad.
     * @param columns The total number of columns.
     * @return std::string The padded string.
     */
    inline std::string padRight(const std::string_view s, const int columns) {
        std::string out = truncateTo(s, columns);
        if (const int spill = columns - displayWidth(out); spill > 0) {
            out.append(static_cast<std::size_t>(spill), ' ');
        }
        return out;
    }

    /**
     * @brief Removes C0 and DEL control characters from a string.
     * @param s The string to sanitize.
     * @return std::string The string without control characters.
     */
    inline std::string stripControl(const std::string_view s) {
        std::string out;
        out.reserve(s.size());
        for (const char ch : s) {
            const auto byte = static_cast<unsigned char>(ch);
            if (byte >= 0x20 && byte != 0x7F) out.push_back(ch);
        }
        return out;
    }

    /**
     * @brief Escapes SGR markup so a literal string cannot open or close styles.
     * @details Doubles every '<'; the terminal renderer converts each doubled '<'
     * back into a single literal '<'.
     * @param s The string to escape.
     * @return std::string The escaped string.
     */
    inline std::string escapeMarkup(const std::string_view s) {
        std::string out;
        out.reserve(s.size());
        for (const char ch : s) {
            if (ch == '<') out.push_back('<');
            out.push_back(ch);
        }
        return out;
    }

    /**
     * @brief Prepares untrusted text for terminal display.
     * @param s The untrusted text.
     * @return std::string The text with control characters removed and SGR markup escaped.
     */
    inline std::string sanitizeForDisplay(const std::string_view s) {
        return escapeMarkup(stripControl(s));
    }

    /**
     * @brief Calculates the visible display width of a string containing SGR styles.
     * @details Skips ANSI SGR CSI sequences and SGR markup tags when measuring.
     * @param s The string to measure.
     * @return int The visible width in columns.
     */
    inline int styledDisplayWidth(const std::string_view s) {
        int total = 0;
        for (std::size_t i = 0; i < s.size();) {
            if (s[i] == '\x1b' && i + 1 < s.size() && s[i + 1] == '[') {
                std::size_t j = i + 2;
                while (j < s.size()) {
                    const auto ch = static_cast<unsigned char>(s[j]);
                    if (ch >= 0x40 && ch <= 0x7E) break;
                    ++j;
                }
                if (j < s.size()) {
                    i = j + 1;
                    continue;
                }
            }

            if (s[i] == '<' && i + 1 < s.size() && s[i + 1] == '<') {
                total += charWidth('<');
                i += 2;
                continue;
            }

            if (s[i] == '<') {
                const std::size_t close = s.find('>', i + 1);
                if (close != std::string_view::npos) {
                    const std::string_view tag = s.substr(i + 1, close - i - 1);
                    bool isTag = tag == "/";
                    if (!isTag && !tag.empty()) {
                        isTag = true;
                        bool hasDigit = false;
                        for (const char ch : tag) {
                            if (ch >= '0' && ch <= '9') {
                                hasDigit = true;
                            }
                            else if (ch == ';') {
                                if (!hasDigit) {
                                    isTag = false;
                                    break;
                                }
                                hasDigit = false;
                            }
                            else {
                                isTag = false;
                                break;
                            }
                        }
                        if (!hasDigit) isTag = false;
                    }
                    if (isTag) {
                        i = close + 1;
                        continue;
                    }
                }
            }

            total += charWidth(decodeUtf8(s, i));
        }
        return total;
    }

    /**
     * @brief Pads a possibly styled string to a given number of visible columns.
     * @param s The string to pad.
     * @param columns The total number of visible columns.
     * @return std::string The padded string.
     */
    inline std::string padRightStyled(const std::string_view s, const int columns) {
        std::string out(s);
        if (const int spill = columns - styledDisplayWidth(out); spill > 0) {
            out.append(static_cast<std::size_t>(spill), ' ');
        }
        return out;
    }
}
