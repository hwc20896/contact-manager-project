/**
 *  @file detail.hpp
 *  @brief Contains the implementation of the detail page.
 */

#pragma once

#include "ipage.hpp"
#include <string>

namespace Pages {
    /**
     *  @class DetailPage
     *  @brief Represents the detail page of a contact.
     */
    class DetailPage final : public IPage {
        public:
            /**
             * @brief Constructs a new detail page.
             * @param id The ID of the contact to be displayed.
             */
            explicit DetailPage(int id);

            /**
             * @brief Renders the detail page.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             */
            void render(const ContactManager& contactManager, Terminal& terminal) override;

            /**
             * @brief Handles user input on the detail page.
             * @param keyPress The key press.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             * @return The navigation request.
             */
            std::optional<NavRequest> handleInput(const Key& keyPress, ContactManager& contactManager, Terminal& terminal) override;

            /**
             * @brief Handles the enter event on the detail page.
             * @param message The message to display.
             * @param color The color of the message.
             */
            void onEnter(std::string_view message, std::string_view color) override;

        private:
            ///  Shows the delete confirmation dialog; returns true when confirmed.
            static bool promptDelete(Terminal& terminal, std::string_view name, int id);

            int id_ = 0;
            int pointerPos_ = 2;  ///<  Focused button: 0 = Edit, 1 = Delete, 2 = Back.
            std::string message_;
    };
}
