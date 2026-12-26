/**
 * @file list.hpp
 * @brief List Page
 */

#pragma once

#include "ipage.hpp"

struct DisplayContact;

namespace Pages {
    /**
     * @class ListPage
     * @brief List Page
     */
    class ListPage final : public IPage {
        public:
            ~ListPage() override = default;

            /**
             * @brief Render the page.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             */
            void render(const ContactManager& contactManager, Terminal& terminal) override;

            /**
             * @brief Handle the input.
             * @param keyPress The key press.
             * @param contactManager The contact manager.
             * @param terminal The terminal.
             * @return The navigation request.
             */
            std::optional<NavRequest> handleInput(Key keyPress, ContactManager& contactManager, Terminal& terminal) override;

            /**
             * @brief Handle the enter key press.
             * @param message The message to display.
             * @param color The color of the message.
             */
            void onEnter(std::string_view message, std::string_view color) override;

        private:
            enum class SearchField { Index, Name, Phone };

            std::string filter_;
            SearchField searchBy_ = SearchField::Name;
            int pointerPos_ = 0;
            int currentPage_ = 0;  ///<  0-based index of the displayed page.
            int searchRow_ = 0;  ///<  Screen row of the search line, recorded during render().
            std::string message_;

            void editFilter(Terminal& terminal);
            [[nodiscard]] std::vector<DisplayContact> filteredRows(const ContactManager& contactManager) const;
    };
}
