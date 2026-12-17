#pragma once

#include "navigation.hpp"
#include "utils/keypress.hpp"
#include "utils/macros.hpp"

class ContactManager;
class Terminal;

BEGIN_NAMESPACE(Pages)

///  @brief Interface for a page in the application.
class IPage {
    public:
        virtual ~IPage() = default;
        virtual void render(
            const ContactManager& contactManager,
            Terminal& terminal
        ) = 0;
        virtual std::optional<NavRequest> handleInput(
            const Key& keyPress,
            ContactManager& contactManager,
            Terminal& terminal
        ) = 0;

        virtual void onEnter(std::string_view message, std::string_view color) = 0;
};

END_NAMESPACE
