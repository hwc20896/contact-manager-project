#pragma once

#include "ipage.hpp"
#include "utils/macros.hpp"

BEGIN_NAMESPACE(Pages)

class OptionPage final : public IPage {
    public:
        ~OptionPage() override = default;

        void render(Terminal& terminal) override;
        std::optional<NavRequest> handleInput(const Key& key, ContactManager& contactManager, Terminal& terminal) override;
        void onEnter(std::string_view message, std::string_view color) override;

    private:
        std::optional<NavRequest> handleSelection(const ContactManager& contactManager);

        int pointerPos_ = 0;
        std::string message_;
};

END_NAMESPACE
