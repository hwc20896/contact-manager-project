#include "detail.hpp"

#include "contact-manager.hpp"
#include "terminal.hpp"
#include "common/logger.hpp"

#include "utils/constants.hpp"
#include "utils/dialogs.hpp"
#include "utils/text.hpp"

#include <ranges>

namespace DetailText {
    inline constexpr std::string_view Title = "<1>Contact Detail.</>\n";
    inline constexpr std::string_view Top =    "╭─────────────┬───────────────────────────────────────────────────────────────────────────────────────────────────────╮";
    inline constexpr std::string_view Middle = "├─────────────┴───────────────────────────────────────────────────────────────────────────────────────────────────────┤";
    inline constexpr std::string_view FieldReadOnly = "│  {} ·  {} │";
    inline constexpr std::string_view Bottom = "╰─────────────────────────────────────────────────────────────────────────────────────────────────────────────────────╯";

    inline constexpr std::string_view EditSelected = "[<32>Edit</>]";
    inline constexpr std::string_view EditUnselected = " Edit ";
    inline constexpr std::string_view DeleteSelected = "[<31>Delete</>]";
    inline constexpr std::string_view DeleteUnselected = " Delete ";
    inline constexpr std::string_view BackSelected = "[<32>Back</>]";
    inline constexpr std::string_view BackUnselected = " Back ";
    inline constexpr std::string_view ActionBar = "\n  {}      {}      {}";

    inline constexpr std::string_view Instructions = "\n  [ < / > ] Switch Field   [Enter] Select   [Esc] Back\n";

    inline constexpr std::array<std::string_view, 7> Fields = {"ID", "Name <95>*</>", "Phone <95>*</>", "Group <95>*</>", "<33>[</>Email<33>]</>", "<33>[</>Address<33>]</>", "<33>[</>Note<33>]</>"};

    inline constexpr std::string_view NotFoundAlert = "Contact not found.";
    inline constexpr std::string_view SaveFailedAlert = "Unable to save changes. Check disk permissions or free space.";
}

namespace Pages {
    DetailPage::DetailPage(const int id) : id_(id) {}

    void DetailPage::render(const ContactManager& contactManager, Terminal& terminal) {
        using namespace Constants::ANSIEscapes;
        using namespace DetailText;

        terminal.println(Title.data());
        terminal.println(Top.data());
        terminal.println("│  Field      │  Value {:<94} │", "");
        terminal.println(Middle.data());
        if (const auto target = contactManager.getContactVerbose(id_)) {
            const Contact& contact = target->contact;
            for (const auto& [idx, field] : Fields | std::views::enumerate) {
                std::string val;
                if (idx == 0) {
                    val = std::format("<96>{:04}</>", target->id);
                }
                else {
                    const auto shown = Text::sanitizeForDisplay(Text::truncateTo(contact[idx - 1], 100));
                    val = std::format(
                        DialogTemplate::CommonStylingTemplate,
                        shown.empty() ? "<90>" : "<0>",
                        shown.empty() ? "(empty)" : shown,
                        "</>"
                    );
                }
                terminal.println(FieldReadOnly, Text::padRightStyled(field, 10), Text::padRightStyled(val, 100));
            }
        }
        else {
            terminal.println("<31>{}</>", NotFoundAlert);
        }
        terminal.println(Bottom.data());

        terminal.println(ActionBar,
            pointerPos_ == 0 ? EditSelected : EditUnselected,
            pointerPos_ == 1 ? DeleteSelected : DeleteUnselected,
            pointerPos_ == 2 ? BackSelected : BackUnselected
        );

        terminal.println(Instructions);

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
            DialogTemplate::CommonStylingTemplate,
            color,
            message,
            Constants::ANSIEscapes::Reset
        );
    }

    std::optional<NavRequest> DetailPage::handleInput(const Key keyPress, ContactManager& contactManager, Terminal& terminal) {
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
                            DialogTemplate::CommonAlertTemplate, DetailText::NotFoundAlert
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
                            DialogTemplate::CommonAlertTemplate, DetailText::NotFoundAlert
                        );
                        terminal.bell();
                        break;
                    }
                    if (!promptDelete(terminal, target->contact.name, id_)) {
                        break;
                    }
                    if (const auto result = contactManager.deleteContact(id_); !result) {
                        const auto alert = result.error() == ContactError::PersistenceFailed
                            ? DetailText::SaveFailedAlert
                            : DetailText::NotFoundAlert;
                        message_ = std::format(
                            DialogTemplate::CommonAlertTemplate, alert
                        );
                        terminal.bell();
                        break;
                    }
                    Logger::instance().log(LogLevel::Info, "Contact deleted.");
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
        const auto warningStyled = std::format("<33>{}</>", warningLine);
        const auto targetPlain = std::format("{} (ID {:04})", Text::stripControl(Text::truncateTo(name, 48)), id);
        const auto targetStyled = Text::escapeMarkup(targetPlain);
        constexpr auto questionLine = "This action cannot be undone.";

        bool confirm = false;  //  Default to the safe choice.
        while (true) {
            constexpr auto hintLine = "[ < / > ] Choose    [Enter] Confirm    [Esc] Cancel";
            const auto deletePlain = confirm ? " [Delete] " : "  Delete  ";
            const auto cancelPlain = confirm ? "  Cancel  " : " [Cancel] ";
            const auto optionsPlain = std::format("{}      {}", deletePlain, cancelPlain);
            const auto optionsStyled = std::format("{}      {}",
                confirm ? " [<31>Delete</>] " : "  Delete  ",
                confirm ? "  Cancel  " : " [<32>Cancel</>] "
            );

            terminal.clearAll();

            using DialogTemplate::boxTop, DialogTemplate::boxLine, DialogTemplate::boxBottom;
            terminal.println(boxTop());
            terminal.println(boxLine(warningLine, warningStyled));
            terminal.println(boxLine(targetPlain, targetStyled));
            terminal.println(boxLine("", ""));
            terminal.println(boxLine(questionLine, questionLine));
            terminal.println(boxLine("", ""));
            terminal.println(boxLine(optionsPlain, optionsStyled));
            terminal.println(boxLine("", ""));
            terminal.println(boxLine(hintLine, hintLine));
            terminal.println(boxBottom());

            switch (Terminal::waitForKey()) {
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
