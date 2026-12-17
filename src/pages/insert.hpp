#pragma once

#include "ipage.hpp"
#include "common/contact.hpp"

#include <tuple>

BEGIN_NAMESPACE(Pages)

class InsertPage final : public IPage {
    public:
        ~InsertPage() override = default;

        void render(const ContactManager& contactManager, Terminal& terminal) override;
        std::optional<NavRequest> handleInput(const Key& key, ContactManager& contactManager, Terminal& terminal) override;
        void onEnter(std::string_view message, std::string_view color) override;

    private:
        std::optional<NavRequest> handleSelection(ContactManager& contactManager, Terminal& terminal);
        static std::tuple<std::string_view, std::string_view> getErrorMessage(ContactError error);

        void editField(Terminal& terminal);

        int pointerPos_ = 0;
        int selectedRow_ = 0;
        std::string message_;

        Contact draftContact_;
};

END_NAMESPACE
