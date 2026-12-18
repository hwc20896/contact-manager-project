/**
 *  @file functions.hpp
 *  @brief Contains various utility functions used in the program.
 */

#pragma once

#include <string>
#include <regex>
#include <algorithm>
#include "constants.hpp"

/**
 * @brief Trims leading and trailing blanks from a string view.
 * @param text The string view to trim.
 * @return A string view without leading and trailing blanks.
 */
inline std::string_view trim(const std::string_view text) {
    constexpr std::string_view blanks = " \t\r";
    const auto first = text.find_first_not_of(blanks);
    if (first == std::string_view::npos) return {};
    const auto last = text.find_last_not_of(blanks);
    return text.substr(first, last - first + 1);
}

/**
 * @brief Splits a record into fields.
 * @param line The record to split.
 * @return A vector of fields.
 */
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

/**
 * @brief Checks if an email is valid.
 * @param email The email to check.
 * @return true if the email is valid, false otherwise.
 */
inline bool isValidEmail(const std::string& email) {
    return std::regex_match(email, Constants::Regex::ValidEmail);
}

/**
 * @brief Checks if a phone number is valid.
 * @details A valid phone number must be 11 digits long, start with 1, and contain only digits.
 * @param phone The phone number to check.
 * @return true if the phone number is valid, false otherwise.
 */
inline bool isValidPhone(const std::string_view phone) {
    if (phone.length() != 11) return false;
    if (phone[0] != '1') return false;
    if (phone[1] < '3' || phone[1] > '9') return false;
    return std::ranges::all_of(phone, [](const char c) -> bool { return std::isdigit(c); });
};

/**
 * @brief Creates a button with the given text.
 * @param text The text of the button.
 * @param isFocused Whether the button is focused.
 * @param isActive Whether the button is active.
 * @return The button as a string.
 */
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
