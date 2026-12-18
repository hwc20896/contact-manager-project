/**
 * @file keypress.hpp
 * @brief Key press utilities
 */
#pragma once

/**
 * @enum Key
 * @brief Represents a logical key press read from the terminal.
 */
enum class Key {
    Up,        ///< Up arrow key
    Down,      ///< Down arrow key
    Left,      ///< Left arrow key
    Right,     ///< Right arrow key
    Enter,     ///< Enter/Return key
    Escape,    ///< Escape key
    PageUp,    ///< Page Up key
    PageDown,  ///< Page Down key
    Home,      ///< Home key
    End,       ///< End key
    Plus,      ///< '+' key
    Unknown    ///< Unrecognized or unsupported key
};
