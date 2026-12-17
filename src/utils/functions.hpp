#pragma once

#include <string>
#include <regex>
#include <algorithm>
#include "constants.hpp"

//   不写inline的后果：
//   multiple definition of `trim(std::basic_string_view<char, std::char_traits<char> >)`
inline std::string_view trim(const std::string_view text) {
    constexpr std::string_view blanks = " \t\r";
    const auto first = text.find_first_not_of(blanks);
    if (first == std::string_view::npos) return {};
    const auto last = text.find_last_not_of(blanks);
    return text.substr(first, last - first + 1);
}

inline std::vector<std::string> splitRecord(const std::string_view line) {
    std::vector<std::string> fields;
    std::size_t begin = 0;
    while (true) {
        const auto comma = line.find(',', begin);
        fields.emplace_back(trim(line.substr(begin, comma - begin)));
        if (comma == std::string_view::npos) return fields;
        begin = comma + 1;
    }
}

inline bool isValidEmail(const std::string& email) {
    return std::regex_match(email, Constants::Regex::ValidEmail);
}

inline bool isValidPhone(const std::string_view phone) {
    if (phone.length() != 11) return false;
    if (phone[0] != '1') return false;
    if (phone[1] < '3' || phone[1] > '9') return false;
    return std::ranges::all_of(phone, [](const char c) -> bool { return std::isdigit(c); });
};

inline std::string makeButton(const std::string_view text, const bool isFocused, const bool isActive = true) {
    using namespace Constants::ANSIEscapes;

    std::string_view color = Reset;
    if (!isActive) {
        color = ColorLightGray;
    }
    else if (isFocused) {
        color = ColorGreen;
    }
    return std::format("{}{}{}", color, text, Reset);
}
