#include "insert.hpp"

#include <cstdint>
#include <ranges>

#include "contact-manager.hpp"
#include "terminal.hpp"

#include "common/logger.hpp"
#include "utils/dialogs.hpp"
#include "utils/text.hpp"

namespace {
    inline constexpr std::string_view InsertTitle = "  <1>Insert a contact.</>\n  Required fields are marked with <95>*</>.\n  <33>[</>Brackets<33>]</> indicate optional fields.\n";
    inline constexpr std::string_view EditTitle = "  <1>Edit a contact.</>\n  Required fields are marked with <95>*</>.\n  <33>[</>Brackets<33>]</> indicate optional fields.\n";
    inline constexpr std::string_view FieldSelected = "│ <32>{} ></> {}";
    inline constexpr std::string_view FieldUnselected = "│ {} · {}";
    inline constexpr std::string_view FieldErrorSelected = "│ <31>{} ></> {}";
    inline constexpr std::string_view FieldErrorUnselected = "│ <31>{} !</> {}";

    inline constexpr std::string_view ConfirmBar = "\n    {}      {}";
    inline constexpr std::string_view InsertSelected = "[<32>Insert</>]";
    inline constexpr std::string_view InsertUnselected = " Insert ";
    inline constexpr std::string_view SaveSelected = "[<32>Save</>]";
    inline constexpr std::string_view SaveUnselected = " Save ";
    inline constexpr std::string_view CancelSelected = "[<31>Cancel</>]";
    inline constexpr std::string_view CancelUnselected = " Cancel ";

    inline constexpr std::string_view Instructions = "\n  [↑/↓] Navigate   [Enter] Edit/Confirm   [Esc] Back\n";

    inline constexpr std::array<std::string_view, 7> Fields = {"ID", "Name <95>*</>", "Phone <95>*</>", "Group <95>*</>", "<33>[</>Email<33>]</>", "<33>[</>Address<33>]</>", "<33>[</>Note<33>]</>"};
    inline constexpr std::array<std::string_view, 7> FieldNames = {"ID", "Name", "Phone", "Group", "Email", "Address", "Note"};
    inline constexpr int64_t FieldSize = std::ssize(Fields);

    inline constexpr std::string_view MalformedRecordAlert = "Malformed record. Please ensure that there is no comma in any fields.";
    inline constexpr std::string_view IDRepeatedAlert = "ID already exists. Please use a different ID.";
    inline constexpr std::string_view RepeatedNameAlert = "Name already exists. Please use a different name.";
    inline constexpr std::string_view EmptyNameAlert = "Name cannot be empty.";
    inline constexpr std::string_view EmptyPhoneNumberAlert = "Phone number cannot be empty.";
    inline constexpr std::string_view EmptyGroupAlert = "Group cannot be empty.";
    inline constexpr std::string_view InvalidEmailAlert = "Invalid email address.";
    inline constexpr std::string_view InvalidPhoneNumberAlert = "Invalid phone number. Currently we only accept phone numbers from Mainland China.";

    inline constexpr std::string_view FullListAlert = "Sorry, but you have reached the maximum number of contacts.";
    inline constexpr std::string_view SaveFailedAlert = "Unable to save changes. Check disk permissions or free space.";
    inline constexpr std::string_view ContactNotFoundAlert = "Contact not found.";

    std::string describeErrorFields(const ContactError error, const Contact& contact) {
        switch (error) {
            case ContactError::NameEmpty:
            case ContactError::NameRepeated:
                return "Name";
            case ContactError::PhoneNumberEmpty:
            case ContactError::PhoneNumberInvalid:
                return "Phone";
            case ContactError::GroupEmpty:
                return "Group";
            case ContactError::EmailInvalid:
                return "Email";
            case ContactError::RecordMalformed: {
                std::string labels;
                for (std::size_t idx = 1; idx < Fields.size(); idx++) {
                    if (contact[idx - 1].contains(Contact::Delimiter)) {
                        if (!labels.empty()) labels += ", ";
                        labels += FieldNames[idx];
                    }
                }
                return labels;
            }
            default:
                return {};
        }
    }
}

namespace Pages {
    void InsertPage::beginEdit(const int id, const Contact& contact) {
        editingId_ = id;
        draftContact_ = contact;
        pointerPos_ = 1;  //  Start on the first editable field.
    }

    void InsertPage::render(const ContactManager&, Terminal& terminal) {
        const bool editing = editingId_ != 0;
        editing? terminal.println(EditTitle) : terminal.println(InsertTitle);

        terminal.println("╭────────────┬───────────────────────────────────");
        terminal.println("│ Field      │ Value");
        terminal.println("├────────────┴───────────────────────────────────");
        for (const auto [idx, field] : Fields | std::views::enumerate) {
            const bool selected = idx == pointerPos_;
            if (selected) selectedRow_ = terminal.row();
            if (idx == 0) {
                const std::string val = editing
                    ? std::format("<34>{:04}</>", editingId_)
                    : (selected ? "<96>(auto-generated)</>" : "(auto-generated)");
                const std::string paddedField = Text::padRightStyled(field, 10);

                if (selected) {
                    terminal.println(FieldSelected, paddedField, val);
                }
                else {
                    terminal.println(FieldUnselected, paddedField, val);
                }
                continue;
            }

            const auto& text = draftContact_[idx-1];
            const bool erroneous = rowHasError(static_cast<std::size_t>(idx));
            const FieldState state = selected && erroneous ? FieldState::SelectedError :
                selected ? FieldState::Selected :
                erroneous ? FieldState::Error : FieldState::Default;
            displayRow(terminal, field, text, state);
        }
        terminal.println("╰────────────────────────────────────────────────");

        terminal.println(ConfirmBar,
            pointerPos_ == 7
                ? (editing ? SaveSelected : InsertSelected)
                : (editing ? SaveUnselected : InsertUnselected),
            pointerPos_ == 8 ? CancelSelected : CancelUnselected
        );

        terminal.println(Instructions);

        if (!message_.empty()) {
            terminal.println("\n{}", message_);
        }
    }

    void InsertPage::onEnter(std::string_view message, std::string_view color) {
        errors_.clear();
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

    std::optional<NavRequest> InsertPage::handleInput(const Key key, ContactManager& contactManager, Terminal& terminal) {
        switch (key) {
            case Key::Up: {
                if (pointerPos_ == 7 || pointerPos_ == 8) {
                    pointerPos_ = 6;
                }
                else {
                    pointerPos_--;
                    if (pointerPos_ < 0) {
                        pointerPos_ = FieldSize - 1;
                    }
                }
                break;
            }
            case Key::Down: {
                if (pointerPos_ == 7 || pointerPos_ == 8) {
                    terminal.bell();
                }
                else {
                    pointerPos_++;
                }
                break;
            }
            case Key::Left:
            case Key::Right: {
                if (pointerPos_ == 7) {
                    pointerPos_ = 8;
                }
                else if (pointerPos_ == 8) {
                    pointerPos_ = 7;
                }
                else {
                    terminal.bell();
                }
                break;
            }
            case Key::Enter: {
                return handleSelection(contactManager, terminal);
            }
            case Key::Escape: {
                return cancel();
            }
            default:
                break;
        }
        return std::nullopt;
    }

    std::optional<NavRequest> InsertPage::handleSelection(ContactManager& contactManager, Terminal& terminal) {
        if (pointerPos_ == 0) {
            terminal.bell();
        }
        else if (pointerPos_ == 7) {
            //  Commit insertion or edit.
            const auto result = editingId_ != 0
                ? contactManager.updateContact(editingId_, draftContact_)
                : contactManager.addContact(draftContact_);

            if (result) {
                clearErrors();
                const int editedId = editingId_;
                draftContact_ = Contact{};
                editingId_ = 0;
                if (editedId != 0) {
                    Logger::instance().log(LogLevel::Info, "Edit successful.");
                    return NavRequest{Constants::Menu::Detail, "Contact updated.", Constants::ANSIEscapes::ColorGreen, editedId};
                }
                Logger::instance().log(LogLevel::Info, "Insert successful.");
                return NavRequest{Constants::Menu::List, "Insert successful.", Constants::ANSIEscapes::ColorGreen};
            }

            const auto& errors = result.error();
            errors_ = errors;
            std::string displayLines, logLines;
            for (const auto error : errors) {
                const auto [displayMessage, errorMessage] = getErrorMessage(error);
                const auto fieldLabels = describeErrorFields(error, draftContact_);
                if (!displayLines.empty()) displayLines += '\n';
                if (fieldLabels.empty()) {
                    displayLines += std::format("  • {}", displayMessage);
                }
                else {
                    displayLines += std::format("  • {}: {}", fieldLabels, displayMessage);
                }

                if (!logLines.empty()) logLines += "; ";
                if (fieldLabels.empty()) {
                    logLines += errorMessage;
                }
                else {
                    logLines += std::format("[{}] {}", fieldLabels, errorMessage);
                }
            }
            message_ = std::format(
                DialogTemplate::CommonAlertTemplate,
                displayLines
            );
            Logger::instance().log(LogLevel::Error, "{} failed. Reason: {}", editingId_ != 0 ? "Edit" : "Insert", logLines);
        }
        else if (pointerPos_ == 8) {
            return cancel();
        }
        else {
            editField(terminal);
        }
        return std::nullopt;
    }

    NavRequest InsertPage::cancel() {
        draftContact_ = Contact{};
        clearErrors();
        const int editedId = editingId_;
        editingId_ = 0;
        if (editedId != 0) {
            Logger::instance().log(LogLevel::Info, "Edit cancelled.");
            return NavRequest{Constants::Menu::Detail, "Edit cancelled.", Constants::ANSIEscapes::ColorYellow, editedId};
        }
        Logger::instance().log(LogLevel::Info, "Insertion cancelled.");
        return NavRequest{Constants::Menu::List, "Insert cancelled.", Constants::ANSIEscapes::ColorYellow};
    }

    std::tuple<std::string_view, std::string_view> InsertPage::getErrorMessage(const ContactError error) {
        switch (error) {
            case ContactError::IDRepeated: return {IDRepeatedAlert, "ID repeated"};
            case ContactError::NameEmpty: return {EmptyNameAlert, "Empty name"};
            case ContactError::NameRepeated: return {RepeatedNameAlert, "Name repeated"};
            case ContactError::PhoneNumberEmpty: return {EmptyPhoneNumberAlert, "Empty phone number"};
            case ContactError::GroupEmpty: return {EmptyGroupAlert, "Empty group"};
            case ContactError::EmailInvalid: return {InvalidEmailAlert, "Invalid email"};
            case ContactError::PhoneNumberInvalid: return {InvalidPhoneNumberAlert, "Invalid phone number"};
            case ContactError::ContactFull: return {FullListAlert, "Contact list full"};
            case ContactError::ContactNotFound: return {ContactNotFoundAlert, "Contact not found"};
            case ContactError::PersistenceFailed: return {SaveFailedAlert, "Failed to write recovery snapshot"};
            case ContactError::RecordMalformed: return {MalformedRecordAlert, "Malformed record"};
            default: return {"Unknown error", "Unknown error"};
        }
    }

    void InsertPage::clearErrors() {
        errors_.clear();
        message_.clear();
    }

    void InsertPage::editField(Terminal& terminal) {
        std::string& field = draftContact_[pointerPos_-1];

        if (const auto updated = terminal.readLine(selectedRow_, Fields[pointerPos_], field)) {
            if (!updated->empty()) {
                field = *updated;
            }
            else if (pointerPos_ == 4 || pointerPos_ == 5 || pointerPos_ == 6) {
                field = "";
            }
            clearErrors();
        }
        //  Canceled (Esc / Ctrl+C): leave the field untouched.

        if (pointerPos_ < 6) {
            pointerPos_++;
        }
    }

    void InsertPage::displayRow(Terminal& terminal, const std::string_view label, const std::string& value, const FieldState state) {
        const bool selected = state == FieldState::Selected || state == FieldState::SelectedError;
        const bool erroneous = state == FieldState::Error || state == FieldState::SelectedError;
        const std::string paddedLabel = Text::padRightStyled(label, 10);

        std::string displayedValue;
        if (value.empty()) {
            displayedValue = std::format("{}(empty)</>", erroneous ? "<31>" : "<90>");
        }
        else {
            const std::string_view color = erroneous ? "<31>" : selected ? "<33>" : "<0>";
            displayedValue = std::format("{}{}</>", color, Text::sanitizeForDisplay(value));
        }

        if (erroneous) {
            if (selected) {
                terminal.println(FieldErrorSelected, paddedLabel, displayedValue);
            }
            else {
                terminal.println(FieldErrorUnselected, paddedLabel, displayedValue);
            }
        }
        else if (selected) {
            terminal.println(FieldSelected, paddedLabel, displayedValue);
        }
        else {
            terminal.println(FieldUnselected, paddedLabel, displayedValue);
        }
    }

    bool InsertPage::rowHasError(const std::size_t row) const {
        if (row == 0) return false;
        const bool hasDelimiter = draftContact_[row - 1].contains(Contact::Delimiter);

        for (const auto error : errors_) {
            switch (error) {
                case ContactError::NameEmpty:
                case ContactError::NameRepeated:
                    if (row == 1) return true;
                    break;
                case ContactError::PhoneNumberEmpty:
                case ContactError::PhoneNumberInvalid:
                    if (row == 2) return true;
                    break;
                case ContactError::GroupEmpty:
                    if (row == 3) return true;
                    break;
                case ContactError::EmailInvalid:
                    if (row == 4) return true;
                    break;
                case ContactError::RecordMalformed:
                    if (hasDelimiter) return true;
                    break;
                default:
                    break;
            }
        }
        return false;
    }
}
