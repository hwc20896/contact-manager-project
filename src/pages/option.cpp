#include "option.hpp"
#include "terminal.hpp"

#include <ranges>

#include "contact-manager.hpp"
#include "utils/dialogs.hpp"
#include "utils/macros.hpp"

BEGIN_NAMESPACE()

GLOBAL_STRING Title = "Welcome to Contact Manager System.\nSelect from the options below.\n";
GLOBAL_STRING DisplayEmptyListAlert = "No contacts to display.";
GLOBAL_STRING InsertFullListAlert = "Sorry, but you have reached the maximum number of contacts.";
GLOBAL_STRING PatchEmptyListAlert = "No contacts stored. Consider insert them first.";
GLOBAL_STRING DeleteEmptyListAlert = "Sorry, but there are no contacts for you to delete.";

GLOBAL_ARRAY Options = {"View Contacts", "Insert", "Update", "Delete\n", "Quit"};
GLOBAL_VAR OptionSize = static_cast<int>(Options.size());

END_NAMESPACE

BEGIN_NAMESPACE(Pages)

void OptionPage::render(Terminal& terminal) {
    terminal.println(Title.data());

    for (const auto& [idx, option] : Options | std::views::enumerate) {
        if (idx == pointerPos_) {
            std::println("  {}> {}{}", Constants::ANSIEscapes::ColorGreen, option, Constants::ANSIEscapes::Reset);
        }
        else {
            std::println("  · {}", option);
        }
    }

    if (!message_.empty()) {
        std::print("\n{}", message_);
    }
}

void OptionPage::onEnter(std::string_view message, std::string_view color) {
    message_ = std::format("{}{}{}", color, message, Constants::ANSIEscapes::Reset);
}

std::optional<NavRequest> OptionPage::handleInput(const Key& key, ContactManager& contactManager, Terminal&) {
    switch (key) {
        case Key::Up: {
            pointerPos_--;
            if (pointerPos_ < 0) {
                pointerPos_ = OptionSize - 1;
            }
            break;
        }
        case Key::Down: {
            pointerPos_++;
            if (pointerPos_ >= OptionSize) {
                pointerPos_ = 0;
            }
            break;
        }
        case Key::Enter: {
            return handleSelection(contactManager);
        }
        case Key::Escape: {
            return NavRequest(std::nullopt);
        }
        default:
            break;
    }
    return std::nullopt;
}

std::optional<NavRequest> OptionPage::handleSelection(const ContactManager& contactManager) {
    switch (pointerPos_) {
        case 0: {
            if (contactManager.emptyContactList()) {
                message_ = std::format(
                    DialogTemplate::CommonAlertTemplate,
                    Constants::ANSIEscapes::ColorRed,
                    DisplayEmptyListAlert,
                    Constants::ANSIEscapes::Reset
                );
            }
            else {
                message_ = "";
                //  return NavRequest(Constants::Menu::Display);
            }
            break;
        }
        case 1: {
            if (contactManager.isContactListFull()) {
                message_ = std::format(
                    DialogTemplate::CommonAlertTemplate,
                    Constants::ANSIEscapes::ColorRed,
                    InsertFullListAlert,
                    Constants::ANSIEscapes::Reset
                );
            }
            else {
                return NavRequest(Constants::Menu::Insert);
            }
            break;
        }
        case 2: {
            if (contactManager.emptyContactList()) {
                message_ = std::format(
                    DialogTemplate::CommonAlertTemplate,
                    Constants::ANSIEscapes::ColorRed,
                    PatchEmptyListAlert,
                    Constants::ANSIEscapes::Reset
                );
            }
            else {
                message_ = "";
                //  return NavRequest(Constants::Menu::Update);
            }
            break;
        }
        case 3: {
            //  Delete contact
            if (contactManager.emptyContactList()) {
                message_ = std::format(
                    DialogTemplate::CommonAlertTemplate,
                    Constants::ANSIEscapes::ColorRed,
                    DeleteEmptyListAlert,
                    Constants::ANSIEscapes::Reset
                );
            }
            else {
                message_ = "";
                //  return NavRequest(Constants::Menu::Delete);
            }
            break;
        }
        case 4: {
            //  Quit
            message_ = std::format(DialogTemplate::Global::QuitMessage);
            return NavRequest(std::nullopt);
        }
        default: break;
    }
    return std::nullopt;
}

END_NAMESPACE
