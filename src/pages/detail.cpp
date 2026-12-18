#include "detail.hpp"

#include "contact-manager.hpp"
#include "terminal.hpp"
#include "common/logger.hpp"

#include "utils/constants.hpp"
#include "utils/dialogs.hpp"
#include "utils/text.hpp"

#include <ranges>

namespace DetailText{
    inline constexpr std::string_view Title = "Contact Detail.\n";
    inline constexpr std::string_view FieldReadOnly = "    {:<15} · {}";

    inline constexpr std::string_view EditSelected = "\033[32m> Edit\033[0m";
    inline constexpr std::string_view EditUnselected = "· Edit";
    inline constexpr std::string_view DeleteSelected = "\033[31m> Delete\033[0m";
    inline constexpr std::string_view DeleteUnselected = "· Delete";
    inline constexpr std::string_view BackSelected = "\033[32m> Back\033[0m";
    inline constexpr std::string_view BackUnselected = "· Back";
    inline constexpr std::string_view ActionBar = "\n  {}      {}      {}";

    inline constexpr std::array<const char*, 7> Fields = {"ID", "Name", "Phone", "Group", "[Email]", "[Address]", "[Note]"};
    inline constexpr std::array FieldAccessors = {&Contact::name, &Contact::phone, &Contact::group, &Contact::email, &Contact::address, &Contact::note};

    inline constexpr std::string_view NotFoundAlert = "Contact not found.";
}

namespace Pages {
    DetailPage::DetailPage(const int id) : id_(id) {}

    void DetailPage::render(const ContactManager& contactManager, Terminal& terminal) {
        using namespace Constants::ANSIEscapes;
        using namespace DetailText;

        terminal.println("{}", Title);

        if (const auto target = contactManager.getContactVerbose(id_)) {
            const Contact& contact = target->contact;
            for (const auto& [idx, field] : Fields | std::views::enumerate) {
                std::string val;
                if (idx == 0) {
                    val = std::format("{}{:04}{}", ColorBlue, target->id, Reset);
                }
                else {
                    const auto& text = contact.*FieldAccessors[idx - 1];
                    val = std::format(
                        DialogTemplate::CommonAlertTemplate,
                        text.empty() ? ColorLightGray : Reset,
                        text.empty() ? "<empty>" : text,
                        Reset
                    );
                }
                terminal.println(FieldReadOnly, field, val);
            }
        }
        else {
            terminal.println("{}{}{}", ColorRed, NotFoundAlert, Reset);
        }

        terminal.println(ActionBar,
            pointerPos_ == 0 ? EditSelected : EditUnselected,
            pointerPos_ == 1 ? DeleteSelected : DeleteUnselected,
            pointerPos_ == 2 ? BackSelected : BackUnselected
        );

        if (!message_.empty()) {
            terminal.println("\n{}\n", message_);
        }
    }

    void DetailPage::onEnter(const std::string_view message, const std::string_view color) {
        if (message.empty()) {
            message_.clear();
            return;
        }
        message_ = std::format(
            DialogTemplate::CommonAlertTemplate,
            color,
            message,
            Constants::ANSIEscapes::Reset
        );
    }

    std::optional<NavRequest> DetailPage::handleInput(const Key& keyPress, ContactManager& contactManager, Terminal& terminal) {
        using namespace Constants::ANSIEscapes;

        switch (keyPress) {
        case Key::Left: {
            pointerPos_ = (pointerPos_ + 2) % 3;
            break;
        }
        case Key::Right: {
            pointerPos_ = (pointerPos_ + 1) % 3;
            break;
        }
        case Key::Enter: {
            if (pointerPos_ == 0) {
                if (!contactManager.getContactVerbose(id_)) {
                    message_ = std::format(
                        DialogTemplate::CommonAlertTemplate, ColorRed, DetailText::NotFoundAlert, Reset
                    );
                    terminal.bell();
                    break;
                }
                return NavRequest{Constants::Menu::Edit, "", "", id_};
            }
            if (pointerPos_ == 1) {
                const auto target = contactManager.getContactVerbose(id_);
                if (!target) {
                    message_ = std::format(
                        DialogTemplate::CommonAlertTemplate, ColorRed, DetailText::NotFoundAlert, Reset
                    );
                    terminal.bell();
                    break;
                }
                if (!promptDelete(terminal, target->contact.name, id_)) {
                    break;
                }
                if (const auto result = contactManager.deleteContact(id_); !result) {
                    message_ = std::format(
                        DialogTemplate::CommonAlertTemplate, ColorRed, DetailText::NotFoundAlert, Reset
                    );
                    terminal.bell();
                    break;
                }
                Logger::instance().log(LogLevel::INFO, "Contact deleted.");
                return NavRequest{Constants::Menu::List, "Contact deleted.", ColorGreen};
            }
            return NavRequest{Constants::Menu::List};
        }
        case Key::Escape: {
            return NavRequest{Constants::Menu::List};
        }
        default:
            terminal.bell();
            break;
        }
        return std::nullopt;
    }

    bool DetailPage::promptDelete(Terminal& terminal, const std::string_view name, const int id) {
        using namespace Constants::ANSIEscapes;

        constexpr auto warningLine = "Delete this contact?";
        const auto warningStyled = std::format("{}{}{}", ColorYellow, warningLine, Reset);
        const auto targetLine = std::format("{} (ID {:04})", Text::truncateTo(name, 48), id);
        constexpr auto questionLine = "This action cannot be undone.";

        bool confirm = false;  //  Default to the safe choice.
        while (true) {
            constexpr auto hintLine = "[ < / > ] Choose    [Enter] Confirm    [Esc] Cancel";
            const auto deletePlain = confirm ? "[ Delete ]" : "  Delete  ";
            const auto cancelPlain = confirm ? "  Cancel  " : "[ Cancel ]";
            const auto optionsPlain = std::format("{}      {}", deletePlain, cancelPlain);
            const auto optionsStyled = std::format("{}{}{}      {}{}{}",
                confirm ? ColorRed : "", deletePlain, confirm ? Reset : "",
                confirm ? "" : ColorGreen, cancelPlain, confirm ? "" : Reset
            );

            terminal.clearAll();
            terminal.println("{}", DialogTemplate::boxTop());
            terminal.println("{}", DialogTemplate::boxLine(warningLine, warningStyled));
            terminal.println("{}", DialogTemplate::boxLine(targetLine, targetLine));
            terminal.println("{}", DialogTemplate::boxLine("", ""));
            terminal.println("{}", DialogTemplate::boxLine(questionLine, questionLine));
            terminal.println("{}", DialogTemplate::boxLine("", ""));
            terminal.println("{}", DialogTemplate::boxLine(optionsPlain, optionsStyled));
            terminal.println("{}", DialogTemplate::boxLine("", ""));
            terminal.println("{}", DialogTemplate::boxLine(hintLine, hintLine));
            terminal.println("{}", DialogTemplate::boxBottom());

            Terminal::waitForKey();

            switch (Terminal::readKey()) {
            case Key::Left:
            case Key::Right:
                confirm = !confirm;
                break;
            case Key::Enter:
                return confirm;
            case Key::Escape:
                return false;
            default:
                break;
            }
        }
    }
}
