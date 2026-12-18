/**
 *  @file ipage.hpp
 *  @brief Contains the interface for a page in the application.
 */

#pragma once

#include "navigation.hpp"
#include "utils/keypress.hpp"

class ContactManager;
class Terminal;

namespace Pages {
    /**
     *  @class IPage
     *  @brief Interface for a page in the application.
     */
    class IPage {
        public:
            virtual ~IPage() = default;

            /**
             * @brief Renders the page.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             */
            virtual void render(
                const ContactManager& contactManager,
                Terminal& terminal
            ) = 0;

            /**
             * @brief Handles user input on the page.
             * @param keyPress The key press.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             * @return The navigation request.
             */
            virtual std::optional<NavRequest> handleInput(
                const Key& keyPress,
                ContactManager& contactManager,
                Terminal& terminal
            ) = 0;

            /**
             * @brief Handles the enter event on the page.
             * @param message The message to display.
             * @param color The color of the message.
             */
            virtual void onEnter(std::string_view message, std::string_view color) = 0;
    };
}
