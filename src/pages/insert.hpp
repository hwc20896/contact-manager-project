/**
 * @file insert.hpp
 * @brief Insert Page
 */

#pragma once

#include "ipage.hpp"
#include "common/contact.hpp"

#include <tuple>
#include <vector>

namespace Pages {
    /**
     * @class InsertPage
     * @brief The Insert Page
     */
    class InsertPage final : public IPage {
        public:
            ~InsertPage() override = default;

            /**
             * @brief Begin editing an existing contact.
             * @param id The ID of the contact to edit.
             * @param contact The contact data.
             */
            void beginEdit(int id, const Contact& contact);

            /**
             * @brief Render the page.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             */
            void render(const ContactManager& contactManager, Terminal& terminal) override;

            /**
             * @brief Handle user input.
             * @param key The key pressed by the user.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             * @return `std::optional<NavRequest>` The navigation request.
             */
            std::optional<NavRequest> handleInput(Key key, ContactManager& contactManager, Terminal& terminal) override;

            /**
             * @brief Handle page enter event.
             * @param message The message to display.
             * @param color The color of the message.
             */
            void onEnter(std::string_view message, std::string_view color) override;

        private:
            std::optional<NavRequest> handleSelection(ContactManager& contactManager, Terminal& terminal);
            static std::tuple<std::string_view, std::string_view> getErrorMessage(ContactError error);

            enum class FieldState {
                Default,
                Selected,
                Error,
                SelectedError
            };

            static void displayRow(Terminal& terminal, std::string_view label, const std::string& value, FieldState state = FieldState::Default);
            [[nodiscard]] bool rowHasError(std::size_t row) const;
            void clearErrors();

            NavRequest cancel();
            void editField(Terminal& terminal);

            int pointerPos_ = 0;
            int selectedRow_ = 0;
            std::string message_;

            int editingId_ = 0;  ///<  0 = insert mode; otherwise the id of the contact being edited.
            Contact draftContact_;
            std::vector<ContactError> errors_;
    };
}
